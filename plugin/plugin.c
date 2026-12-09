// Xbox 360 Recorder, плагин, шаг 2: проверяет, что плагин живёт во время игры.
// Каждые 5 секунд пишет в Hdd1:\XSDK\recorder_plugin.log номер и путь запущенной программы.
// Работает 30 минут, потом сам выгружается.
#include <stdint.h>

#include "xsdk/kernel.h"
#include "xsdk/plugin.h"

static const char LOG_PATH[] = "\\Device\\Harddisk0\\Partition1\\XSDK\\recorder_plugin.log";

void plugin_main(HANDLE module)
{
	(void)module;
	xsdk_plugin_log_open(LOG_PATH);
	xsdk_plugin_log("recorder plugin v2: loaded, running: %s", ExLoadedImageName ? ExLoadedImageName : "?");
	for (uint32_t tick = 1; tick <= 360; tick++) {
		const int64_t five_seconds = -50000000; // 100 нс, минус значит "относительно"
		KeDelayExecutionThread(0, 0, &five_seconds);
		xsdk_plugin_log("recorder plugin v2: alive %u, running: %s", (unsigned)tick,
			ExLoadedImageName ? ExLoadedImageName : "?");
	}
	xsdk_plugin_log("recorder plugin v2: finished after 30 minutes");
}
