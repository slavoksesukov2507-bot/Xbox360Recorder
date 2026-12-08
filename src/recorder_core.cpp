#include "recorder_core.h."

namespace x360rec {

bool RecorderCore::update(const InputState& input) {
    const std::uint16_t combo =
        BACK | LEFT_SHOULDER | RIGHT_SHOULDER;

    const bool combo_down =
        (input.buttons & combo) == combo;

    const bool pressed = combo_down && !combo_was_down_;

    combo_was_down_ = combo_down;

    if (pressed) {
        state_.menu_open = !state_.menu_open;
    }

    return pressed;
}

void RecorderCore::move_selection(int direction) {
    if (direction == 0) {
        return;
    }

    const int count = static_cast<int>(MenuItem::Count);
    int current = static_cast<int>(state_.selected);

    current = (current + direction) % count;

    if (current < 0) {
        current += count;
    }

    state_.selected = static_cast<MenuItem>(current);
}

void RecorderCore::activate_selected() {
    switch (state_.selected) {
        case MenuItem::StartRecording:
            state_.recording = true;
            break;

        case MenuItem::StopRecording:
            state_.recording = false;
            break;

        case MenuItem::SaveToUsb:
        case MenuItem::Settings:
        case MenuItem::Gallery:
        case MenuItem::Count:
            break;
    }
}

}
