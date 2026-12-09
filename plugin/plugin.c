// Xbox 360 Recorder, плагин, шаг 1: только проверяет, что плагин грузится и живёт во время игры.
// Каждые 5 секунд пишет строку в Hdd1:\XSDK\recorder_plugin.log (папка XSDK должна уже существовать).
#include <stdint.h>

#include "xsdk/kernel.h"
#include "xsdk/plugin.h"

static const char LOG_PATH[] = "\\Device\\Harddisk0\\Partition1\\XSDK\\recorder_plugin.log";

void plugin_main(HANDLE module)
{
	(void)module;
	xsdk_plugin_log_open(LOG_PATH);
	xsdk_plugin_log("recorder plugin: loaded");
	for (uint32_t tick = 1; tick <= 120; tick++) {
		const int64_t five_seconds = -50000000; // 100 нс, минус значит "относительно"
		KeDelayExecutionThread(0, 0, &five_seconds);
		xsdk_plugin_log("recorder plugin: alive %u", (unsigned)tick);
	}
	xsdk_plugin_log("recorder plugin: finished after 10 minutes");
}
