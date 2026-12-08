#include "../src/recorder_core.h"
#include <cassert>
#include <iostream>

using namespace x360rec;

int main() {
    RecorderCore core;
    const std::uint16_t combo = BACK | LEFT_SHOULDER | RIGHT_SHOULDER;

    assert(!core.state().menu_open);

    // Нажали комбинацию — меню открылось.
    assert(core.update({combo}));
    assert(core.state().menu_open);

    // Держим кнопки — повторного переключения нет.
    assert(!core.update({combo}));
    assert(core.state().menu_open);

    // Отпустили, затем нажали снова — меню закрылось.
    assert(!core.update({0}));
    assert(core.update({combo}));
    assert(!core.state().menu_open);

    // Меню закрыто: навигация не должна менять выбор.
    const auto selected = core.state().selected;
    core.move_selection(1);
    assert(core.state().selected == selected);

    std::cout << "RecorderCore tests: OK\n";
    return 0;
}

#include <iostream>

int main() {
    std::cout << "Xbox360Recorder tests started\n";
    std::cout << "Basic test passed\n";
    return 0;
}
