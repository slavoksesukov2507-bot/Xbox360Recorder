#include "../src/recorder_core.h."
#include <cassert>
#include <cstdint>
#include <iostream>

using namespace x360rec;

int main() {
    RecorderCore core;

    const std::uint16_t combo =
        BACK | LEFT_SHOULDER | RIGHT_SHOULDER;

    // Изначально меню закрыто.
    assert(!core.state().menu_open);

    // Нажимаем LB + RB + BACK.
    assert(core.update({combo}));
    assert(core.state().menu_open);

    // Удерживаем комбинацию — повторного переключения нет.
    assert(!core.update({combo}));
    assert(core.state().menu_open);

    // Отпускаем кнопки.
    assert(!core.update({0}));

    // Нажимаем снова — меню закрывается.
    assert(core.update({combo}));
    assert(!core.state().menu_open);

    // При закрытом меню выбор не меняется.
    const auto selected = core.state().selected;
    core.move_selection(1);
    assert(core.state().selected == selected);

    std::cout << "RecorderCore tests: OK\n";

    return 0;
}
