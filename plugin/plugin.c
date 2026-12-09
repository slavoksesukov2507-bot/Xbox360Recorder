// Xbox 360 Recorder, плагин, шаг 3б: проверяет, видит ли плагин кнопки геймпада во время игры.
// Опрашивает геймпады 20 раз в секунду. Когда LB + B удерживают 2 секунды, пишет строку в
// Hdd1:\XSDK\recorder_plugin.log вместе с путём запущенной программы. Раз в минуту пишет "alive".
// Ничего не рисует и не записывает. Работает 30 минут, потом сам выгружается.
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
};

static const char *running(void)
{
	return ExLoadedImageName ? ExLoadedImageName : "?";
}

void plugin_main(HANDLE module)
{
	(void)module;
	xsdk_plugin_log_open(LOG_PATH);
	xsdk_plugin_log("recorder plugin v3b: loaded, running: %s", running());
	const int64_t fifty_ms = -500000; // 100 нс, минус значит "относительно"
	uint32_t held = 0;
	uint32_t presses = 0;
	uint32_t read_failures = 0;
	for (uint32_t poll = 1; poll <= POLL_COUNT; poll++) {
		KeDelayExecutionThread(0, 0, &fifty_ms);
		uint32_t combo_down = 0;
		uint32_t pad_with_combo = 0;
		for (uint32_t pad = 0; pad < PADS; pad++) {
			INPUT_STATE input = { 0 };
			if (XamInputGetState(pad, 0, &input) == ERROR_SUCCESS) {
				if ((input.gamepad.buttons & COMBO) == COMBO) {
					combo_down = 1;
					pad_with_combo = pad;
				}
			} else if (pad == 0) {
				read_failures++;
			}
		}
		if (combo_down) {
			held++;
			if (held == HOLD_POLLS) {
				presses++;
				xsdk_plugin_log("recorder plugin v3b: LB+B held 2s, #%u on pad %u, running: %s", (unsigned)presses,
					(unsigned)pad_with_combo, running());
			}
		} else {
			held = 0;
		}
		if (poll % ALIVE_EVERY == 0)
			xsdk_plugin_log("recorder plugin v3b: alive %u min, presses %u, pad0 read failures %u, running: %s",
				(unsigned)(poll / ALIVE_EVERY), (unsigned)presses, (unsigned)read_failures, running());
	}
	xsdk_plugin_log("recorder plugin v3b: finished after 30 minutes");
}
