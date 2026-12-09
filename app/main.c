// Xbox 360 Recorder, шаг 1: меню по LB+RB+BACK, тестовый файл на флешке и диагностика плагина.
// Это обычная программа из Aurora. Видео она НЕ записывает.
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"

enum { ITEM_WRITE, ITEM_INFO, ITEM_LOAD, ITEM_CLOSE, ITEM_EXIT, ITEM_COUNT };

enum { LOAD_IMAGE_ORDINAL = 0x199, LOAD_SYSTEM_DLL = 8, KERNEL_BUILD_OK = 17559, PCR_CURRENT_THREAD = 0x100, KTHREAD_PROCESS_TYPE = 0x73, PROCESS_TYPE_SYSTEM = 2 };

typedef NTSTATUS (*XexLoadImageCall)(const char *path, uint32_t type, uint32_t version, HANDLE *module);

static const char *const items[ITEM_COUNT] = {
	"Создать тестовый файл на USB",
	"Диагностика: версия ядра и плагин",
	"Загрузить плагин (рядом с этим файлом)",
	"Закрыть меню",
	"Выход",
};

static char message[400] = "";

static void write_test_file(void)
{
	FILE *file = fopen("usb:/recorder_test.txt", "w");
	bool ok = file != NULL;
	if (ok) {
		ok = fputs("Xbox360Recorder: OK\n", file) >= 0;
		ok = fclose(file) == 0 && ok;
	}
	if (ok)
		snprintf(message, sizeof message, "Готово: usb:/recorder_test.txt");
	else
		snprintf(message, sizeof message, "Ошибка записи на USB, код %d", errno);
	xsdk_log_write("recorder: %s", message);
}

static bool plugin_is_loaded(void)
{
	HANDLE module;
	return XexGetModuleHandle("recorder_plugin.xex", &module) == 0;
}

static void show_info(void)
{
	snprintf(message, sizeof message, "Ядро: %u.%u.%u.%u\nПлагин уже загружен (DashLaunch): %s",
		(unsigned)XboxKrnlVersion->major, (unsigned)XboxKrnlVersion->minor, (unsigned)XboxKrnlVersion->build,
		(unsigned)XboxKrnlVersion->qfe, plugin_is_loaded() ? "ДА" : "НЕТ");
	xsdk_log_write("recorder: %s", message);
}

// Загружает recorder_plugin.xex из той же папки, откуда запущена эта программа, как системную DLL.
// Работает только на ядре 17559: место типа процесса в объекте потока известно только для него.
static void load_plugin(void)
{
	if (XboxKrnlVersion->build != KERNEL_BUILD_OK) {
		snprintf(message, sizeof message, "Не загружаю: ядро %u, а проверено только %u", (unsigned)XboxKrnlVersion->build,
			KERNEL_BUILD_OK);
		xsdk_log_write("recorder: %s", message);
		return;
	}
	if (plugin_is_loaded()) {
		snprintf(message, sizeof message, "Плагин уже загружен, повторно не загружаю");
		xsdk_log_write("recorder: %s", message);
		return;
	}
	char path[256];
	const char *const self = ExLoadedImageName ? ExLoadedImageName : "";
	const char *const slash = strrchr(self, '\\');
	if (!slash || snprintf(path, sizeof path, "%.*s\\recorder_plugin.xex", (int)(slash - self), self) >= (int)sizeof path) {
		snprintf(message, sizeof message, "Не нашёл папку программы: %s", self);
		xsdk_log_write("recorder: %s", message);
		return;
	}
	HANDLE kernel;
	void *address = NULL;
	if (XexGetModuleHandle("xboxkrnl.exe", &kernel) != 0 ||
		!NT_SUCCESS(XexGetProcedureAddress(kernel, LOAD_IMAGE_ORDINAL, &address)) || !address) {
		snprintf(message, sizeof message, "Не нашёл XexLoadImage");
		xsdk_log_write("recorder: %s", message);
		return;
	}
	uint32_t region;
	__asm__ volatile("mr %0, 13" : "=r"(region));
	const uint32_t thread = *(volatile uint32_t *)(uintptr_t)(region + PCR_CURRENT_THREAD);
	volatile uint8_t *const type = (volatile uint8_t *)(uintptr_t)(thread + KTHREAD_PROCESS_TYPE);
	const uint8_t old_type = *type;
	HANDLE module = 0;
	*type = PROCESS_TYPE_SYSTEM;
	const NTSTATUS status = ((XexLoadImageCall)address)(path, LOAD_SYSTEM_DLL, 0, &module);
	*type = old_type;
	snprintf(message, sizeof message, "XexLoadImage: 0x%08X\nпуть: %s", (unsigned)status, path);
	xsdk_log_write("recorder: %s, handle 0x%08X", message, (unsigned)module);
}

static void run(uint32_t width, uint32_t height)
{
	const uint32_t combo = INPUT_GAMEPAD_LEFT_SHOULDER | INPUT_GAMEPAD_RIGHT_SHOULDER | INPUT_GAMEPAD_BACK;
	bool menu_open = false;
	bool combo_was_down = false;
	uint32_t previous = 0;
	int selected = 0;

	for (;;) {
		INPUT_STATE input = { 0 };
		uint32_t buttons = 0;
		if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS)
			buttons = input.gamepad.buttons;
		const uint32_t pressed = buttons & ~previous;
		previous = buttons;

		const bool combo_down = (buttons & combo) == combo;
		if (combo_down && !combo_was_down) {
			menu_open = !menu_open;
		} else if (menu_open) {
			if (pressed & INPUT_GAMEPAD_DPAD_UP)
				selected = (selected + ITEM_COUNT - 1) % ITEM_COUNT;
			if (pressed & INPUT_GAMEPAD_DPAD_DOWN)
				selected = (selected + 1) % ITEM_COUNT;
			if (pressed & INPUT_GAMEPAD_B)
				menu_open = false;
			else if (pressed & INPUT_GAMEPAD_A) {
				if (selected == ITEM_WRITE)
					write_test_file();
				else if (selected == ITEM_INFO)
					show_info();
				else if (selected == ITEM_LOAD)
					load_plugin();
				else if (selected == ITEM_CLOSE)
					menu_open = false;
				else
					return;
			}
		}
		combo_was_down = combo_down;

		uint32_t address;
		const NTSTATUS status = xsdk_present_begin(&address, 5000);
		if (!NT_SUCCESS(status)) {
			xsdk_log_write("recorder: xsdk_present_begin failed: 0x%08X", (unsigned)status);
			return;
		}
		xsdk_gpu_set_target(width, height);
		xsdk_text_draw(100, 80, 3, 0xFFFFFFFF, "Xbox 360 Recorder");
		if (menu_open) {
			for (int i = 0; i < ITEM_COUNT; i++)
				xsdk_text_draw(100, 180 + i * 50, 2, i == selected ? 0xFFFFE000 : 0xFFFFFFFF, items[i]);
		} else {
			xsdk_text_draw(100, 200, 2, 0xFFFFFFFF, "Нажми LB + RB + BACK");
		}
		xsdk_text_draw(100, 470, 2, 0xFF80FF80, message);
		xsdk_gpu_resolve(address, width, height, 0xFF183060);
		xsdk_present_end();
	}
}

int main(void)
{
	NTSTATUS status = xsdk_gpu_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("recorder: xsdk_gpu_open failed: 0x%08X", (unsigned)status);
		return 1;
	}
	uint32_t width = 0;
	uint32_t height = 0;
	status = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &width, &height);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("recorder: xsdk_present_open failed: 0x%08X", (unsigned)status);
		return 1;
	}
	status = xsdk_text_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("recorder: xsdk_text_open failed: 0x%08X", (unsigned)status);
		return 1;
	}
	run(width, height);
	xsdk_text_close();
	xsdk_present_close();
	xsdk_gpu_close();
	return 0;
}
