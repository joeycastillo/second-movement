/*
 * MIT License
 *
 * Copyright (c) 2026 Joey Castillo
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdlib.h>
#include <string.h>
#include "currency_face.h"
#include "watch.h"
#include "filesystem.h"

#define CURRENCY_FILENAME "currency.dat"

// Position bits of the accelerometer's 6D source register. The watch is face-up (or face-down) whenever the Z axis
// is the dominant one; checking both Z bits means this doesn't depend on how the sensor is mounted.
#define CURRENCY_6D_FACE_UP_BITS (LIS2DW_6D_SRC_ZH | LIS2DW_6D_SRC_ZL)
#define CURRENCY_6D_POSITION_BITS (CURRENCY_6D_FACE_UP_BITS | LIS2DW_6D_SRC_YH | LIS2DW_6D_SRC_YL | \
                                   LIS2DW_6D_SRC_XH | LIS2DW_6D_SRC_XL)

static void _load_settings(currency_state_t *state) {
    currency_settings_t stored;
    memset(&stored, 0, sizeof(stored));

    if (filesystem_get_file_size(CURRENCY_FILENAME) == (int32_t)sizeof(stored) &&
        filesystem_read_file(CURRENCY_FILENAME, (char *)&stored, sizeof(stored)) &&
        currency_settings_are_valid(&stored)) {
        state->settings = stored;
    } else {
        currency_settings_set_defaults(&state->settings);
    }
}

static void _save_settings(currency_state_t *state) {
    // a factor of 0.0000 isn't allowed; keep the previous one
    if (state->editing.factor == 0) state->editing.factor = state->settings.factor;
    state->settings = state->editing;

    currency_settings_t stored;
    memset(&stored, 0, sizeof(stored));
    if (filesystem_get_file_size(CURRENCY_FILENAME) == (int32_t)sizeof(stored)) {
        filesystem_read_file(CURRENCY_FILENAME, (char *)&stored, sizeof(stored));
    }
    if (!currency_settings_equal(&stored, &state->settings)) {
        filesystem_write_file(CURRENCY_FILENAME, (char *)&state->settings, sizeof(currency_settings_t));
    }
}

static void _stop_listening(currency_state_t *state) {
    if (state->listening) {
        movement_disable_orientation_detection_if_available();
        movement_disable_tap_detection_if_available();
        state->listening = false;
    }
    watch_clear_indicator(WATCH_INDICATOR_SIGNAL);
    movement_request_tick_frequency(1);
}

static void _start_entry(currency_state_t *state) {
    if (!movement_enable_tap_detection_if_available(false)) {
        state->listening = false;
        state->mode = CURRENCY_MODE_NO_ACCELEROMETER;
        movement_request_tick_frequency(1);
        return;
    }
    movement_enable_orientation_detection_if_available();
    state->listening = true;
    watch_set_indicator(WATCH_INDICATOR_SIGNAL);

    // Arm the flick only if the watch starts out face-up, so moving between tilted positions doesn't enter a zero.
    // If the accelerometer hasn't reported any position yet, assume face-up rather than ignore the first flick.
    uint8_t position = lis2dw_get_6d_source() & CURRENCY_6D_POSITION_BITS;
    bool face_up = (position & CURRENCY_6D_FACE_UP_BITS) || position == 0;
    currency_entry_reset(&state->entry, watch_rtc_get_counter(), face_up);
    state->mode = CURRENCY_MODE_ENTRY;
    // 8 Hz is plenty to time the pauses between digits
    movement_request_tick_frequency(8);
}

static void _show_result(currency_state_t *state) {
    _stop_listening(state);
    currency_entry_finish(&state->entry);
    state->result_overflow = !currency_convert(currency_entry_amount(&state->entry), state->settings.factor, &state->result);
    state->mode = CURRENCY_MODE_RESULT;
}

static void _enter_settings(currency_state_t *state) {
    _stop_listening(state);
    state->editing = state->settings;
    state->setting_slot = 0;
    state->mode = CURRENCY_MODE_SETTINGS;
    // 4 Hz for blinking the active field
    movement_request_tick_frequency(4);
}

static void _exit_settings(currency_state_t *state) {
    _save_settings(state);
    _start_entry(state);
}

static void _display_code(const char *code, int8_t blank_index) {
    char buf[4] = { code[0], code[1], code[2], '\0' };

    if (blank_index >= 0) buf[blank_index] = ' ';
    watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, buf, buf);
}

// Blanks one factor field in a string from currency_format_factor(), to blink it. buf must be 8 bytes.
static void _blank_factor_slot(char *buf, uint8_t slot) {
    // digits[0] is position 4, after the leading 1 if there is one
    char *digits = (strlen(buf) == 7) ? buf + 1 : buf;

    if (slot == 6) {
        // the first field is the leading 1 together with position 4: drop the 1 and blank position 4
        if (digits != buf) memmove(buf, digits, 7);
        buf[0] = ' ';
    } else {
        digits[slot - 6] = ' ';
    }
}

static void _draw_settings(currency_state_t *state, uint8_t subsecond) {
    bool blink = subsecond % 2;
    uint8_t slot = state->setting_slot;
    char buf[8];

    if (slot < 3) {
        // source screen: the source side of the rate is always 1
        _display_code(state->editing.source, blink ? (int8_t)slot : -1);
        currency_format_factor(CURRENCY_FACTOR_ONE, buf);
    } else {
        _display_code(state->editing.destination, (blink && slot < 6) ? (int8_t)(slot - 3) : -1);
        currency_format_factor(state->editing.factor, buf);
        if (blink && slot >= 6) _blank_factor_slot(buf, slot);
    }
    watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, buf, buf);
    watch_set_decimal_if_available();
}

static void _draw(currency_state_t *state, uint8_t subsecond) {
    char buf[8];

    switch (state->mode) {
        case CURRENCY_MODE_ENTRY:
            _display_code(state->settings.source, -1);
            currency_entry_format(&state->entry, buf);
            watch_clear_decimal_if_available();
            watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, buf, buf);
            break;
        case CURRENCY_MODE_RESULT:
            _display_code(state->settings.destination, -1);
            if (state->result_overflow) {
                strcpy(buf, "  Err ");
            } else {
                currency_format_result(state->result, buf);
            }
            watch_clear_decimal_if_available();
            watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, buf, buf);
            break;
        case CURRENCY_MODE_SETTINGS:
            _draw_settings(state, subsecond);
            break;
        case CURRENCY_MODE_NO_LCD:
            watch_clear_display();
            // lowercase d: an uppercase D renders like an O in the last digit
            watch_display_text(WATCH_POSITION_BOTTOM, "no LCd");
            break;
        case CURRENCY_MODE_NO_ACCELEROMETER:
            watch_clear_display();
            watch_display_text(WATCH_POSITION_BOTTOM, "no ACC");
            break;
    }
}

void currency_face_setup(uint8_t watch_face_index, void ** context_ptr) {
    (void) watch_face_index;
    if (*context_ptr == NULL) {
        *context_ptr = malloc(sizeof(currency_state_t));
        memset(*context_ptr, 0, sizeof(currency_state_t));
        _load_settings((currency_state_t *)*context_ptr);
    }
}

void currency_face_activate(void *context) {
    currency_state_t *state = (currency_state_t *)context;

    if (watch_get_lcd_type() != WATCH_LCD_TYPE_CUSTOM) {
        state->mode = CURRENCY_MODE_NO_LCD;
        return;
    }
    _start_entry(state);
}

bool currency_face_loop(movement_event_t event, void *context) {
    currency_state_t *state = (currency_state_t *)context;

    switch (event.event_type) {
        case EVENT_ACTIVATE:
            _draw(state, event.subsecond);
            break;
        case EVENT_TICK:
            if (state->mode == CURRENCY_MODE_SETTINGS) {
                _draw(state, event.subsecond);
            } else if (state->mode == CURRENCY_MODE_ENTRY && state->listening) {
                currency_entry_result_t result = currency_entry_poll(&state->entry, watch_rtc_get_counter());
                if (result == CURRENCY_ENTRY_CONVERT) _show_result(state);
                else if (result == CURRENCY_ENTRY_IDLE) _stop_listening(state);
                if (result != CURRENCY_ENTRY_NONE) _draw(state, event.subsecond);
            }
            break;
        case EVENT_SINGLE_TAP:
            if (state->mode == CURRENCY_MODE_ENTRY && state->listening &&
                currency_entry_tap(&state->entry, watch_rtc_get_counter()) != CURRENCY_ENTRY_NONE) {
                _draw(state, event.subsecond);
            }
            break;
        case EVENT_ORIENTATION_CHANGE:
            if (state->mode == CURRENCY_MODE_ENTRY && state->listening) {
                bool face_up = lis2dw_get_6d_source() & CURRENCY_6D_FACE_UP_BITS;
                if (currency_entry_orientation(&state->entry, face_up, watch_rtc_get_counter()) != CURRENCY_ENTRY_NONE) {
                    _draw(state, event.subsecond);
                }
            }
            break;
        case EVENT_ALARM_BUTTON_UP:
            if (state->mode == CURRENCY_MODE_ENTRY && !currency_entry_is_empty(&state->entry)) {
                // convert now instead of waiting for the pause
                _show_result(state);
            } else if (state->mode == CURRENCY_MODE_ENTRY || state->mode == CURRENCY_MODE_RESULT) {
                // nothing entered yet (or listening timed out), or a result on screen: start a new entry
                _start_entry(state);
            } else if (state->mode == CURRENCY_MODE_SETTINGS) {
                currency_settings_increment_slot(&state->editing, state->setting_slot);
            }
            _draw(state, event.subsecond);
            break;
        case EVENT_ALARM_LONG_PRESS:
            if (state->mode == CURRENCY_MODE_SETTINGS) {
                _exit_settings(state);
            } else if (state->mode != CURRENCY_MODE_NO_LCD) {
                _enter_settings(state);
            }
            _draw(state, event.subsecond);
            break;
        case EVENT_LIGHT_BUTTON_DOWN:
            // in settings, Light moves between fields instead of lighting the LED
            if (state->mode != CURRENCY_MODE_SETTINGS) movement_default_loop_handler(event);
            break;
        case EVENT_LIGHT_BUTTON_UP:
            if (state->mode == CURRENCY_MODE_SETTINGS) {
                state->setting_slot++;
                if (state->setting_slot >= CURRENCY_SETTINGS_SLOTS) _exit_settings(state);
                _draw(state, event.subsecond);
            } else {
                movement_default_loop_handler(event);
            }
            break;
        case EVENT_TIMEOUT:
            // movement doesn't return to the clock on its own; resign saves any settings and stops listening.
            movement_move_to_face(0);
            break;
        default:
            movement_default_loop_handler(event);
            break;
    }

    return true;
}

void currency_face_resign(void *context) {
    currency_state_t *state = (currency_state_t *)context;

    if (state->mode == CURRENCY_MODE_SETTINGS) _save_settings(state);
    _stop_listening(state);
}
