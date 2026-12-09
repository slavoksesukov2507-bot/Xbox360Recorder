// Xbox 360 Recorder, шаг 1: меню по LB+RB+BACK и тестовый файл на флешке.
// Это обычная программа из Aurora. Видео она НЕ записывает.
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"

enum { ITEM_WRITE, ITEM_CLOSE, ITEM_EXIT, ITEM_COUNT };

static const char *const items[ITEM_COUNT] = {
	"Создать тестовый файл на USB",
	"Закрыть меню",
	"Выход",
};

static char message[128] = "";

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
				xsdk_text_draw(100, 200 + i * 60, 2, i == selected ? 0xFFFFE000 : 0xFFFFFFFF, items[i]);
		} else {
			xsdk_text_draw(100, 200, 2, 0xFFFFFFFF, "Нажми LB + RB + BACK");
		}
		xsdk_text_draw(100, 600, 2, 0xFF80FF80, message);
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
