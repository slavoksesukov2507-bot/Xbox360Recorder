// Xbox 360 Recorder, плагин, шаг 4: разведка видеоустройства.
// Когда LB + B удерживают 2 секунды, пишет в Hdd1:\XSDK\recorder_plugin.log размер экрана и первые 1024 байта
// структуры видеоустройства (не больше 3 раз за запуск). Ничего не рисует и не записывает.
// Работает 30 минут, потом сам выгружается.
#include <stdint.h>

#include "xsdk/kernel.h"
#include "xsdk/plugin.h"

static const char LOG_PATH[] = "\\Device\\Harddisk0\\Partition1\\XSDK\\recorder_plugin.log";

enum {
	POLL_COUNT = 36000, // 30 минут по 50 мс
	ALIVE_EVERY = 1200, // раз в минуту
	PADS = 4,
	COMBO = INPUT_GAMEPAD_LEFT_SHOULDER | INPUT_GAMEPAD_B,
	HOLD_POLLS = 40, // 2 секунды по 50 мс
	MAX_DUMPS = 3,
	DUMP_DWORDS = 256,
	DWORDS_PER_LINE = 8,
	ADDRESS_LOW = 0x10000000u,
	ADDRESS_HIGH = 0xA0000000u,
};

static const char *running(void)
{
	return ExLoadedImageName ? ExLoadedImageName : "?";
}

static void dump_video(uint32_t number)
{
	DISPLAY_INFO info = { 0 };
	VdGetCurrentDisplayInformation(&info);
	xsdk_plugin_log("recorder plugin v4: dump #%u, running: %s", (unsigned)number, running());
	xsdk_plugin_log("  front buffer %ux%u, color %u, pixel %u; display %ux%u (actual width %u)",
		(unsigned)info.front_buffer_width, (unsigned)info.front_buffer_height, (unsigned)info.front_buffer_color_format,
		(unsigned)info.front_buffer_pixel_format, (unsigned)info.display_width, (unsigned)info.display_height,
		(unsigned)info.actual_display_width);
	const uint32_t *const slot = VdGlobalDevice;
	if (!slot) {
		xsdk_plugin_log("  VdGlobalDevice is null");
		return;
	}
	const uint32_t device = *slot;
	xsdk_plugin_log("  VdGlobalDevice at %08X holds %08X", (unsigned)(uintptr_t)slot, (unsigned)device);
	if (device < ADDRESS_LOW || device >= ADDRESS_HIGH || (device & 3)) {
		xsdk_plugin_log("  device pointer outside the range read here; not dumping");
		return;
	}
	const volatile uint32_t *const words = (const volatile uint32_t *)(uintptr_t)device;
	for (uint32_t i = 0; i < DUMP_DWORDS; i += DWORDS_PER_LINE)
		xsdk_plugin_log("  +%03X: %08X %08X %08X %08X %08X %08X %08X %08X", (unsigned)(i * 4), (unsigned)words[i],
			(unsigned)words[i + 1], (unsigned)words[i + 2], (unsigned)words[i + 3], (unsigned)words[i + 4],
			(unsigned)words[i + 5], (unsigned)words[i + 6], (unsigned)words[i + 7]);
}

void plugin_main(HANDLE module)
{
	(void)module;
	xsdk_plugin_log_open(LOG_PATH);
	xsdk_plugin_log("recorder plugin v4: loaded, running: %s", running());
	const int64_t fifty_ms = -500000; // 100 нс, минус значит "относительно"
	uint32_t held = 0;
	uint32_t presses = 0;
	for (uint32_t poll = 1; poll <= POLL_COUNT; poll++) {
		KeDelayExecutionThread(0, 0, &fifty_ms);
		uint32_t combo_down = 0;
		for (uint32_t pad = 0; pad < PADS; pad++) {
			INPUT_STATE input = { 0 };
			if (XamInputGetState(pad, 0, &input) == ERROR_SUCCESS && (input.gamepad.buttons & COMBO) == COMBO)
				combo_down = 1;
		}
		if (combo_down) {
			held++;
			if (held == HOLD_POLLS) {
				presses++;
				if (presses <= MAX_DUMPS)
					dump_video(presses);
				else
					xsdk_plugin_log("recorder plugin v4: press #%u, dumps are limited to %u", (unsigned)presses, MAX_DUMPS);
			}
		} else {
			held = 0;
		}
		if (poll % ALIVE_EVERY == 0)
			xsdk_plugin_log("recorder plugin v4: alive %u min, presses %u, running: %s", (unsigned)(poll / ALIVE_EVERY),
				(unsigned)presses, running());
	}
	xsdk_plugin_log("recorder plugin v4: finished after 30 minutes");
}
