/*
 * Copyright (c) 2026 Norulab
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

#include "meridien_face.h"
#include "filesystem.h"
#include "watch_common_display.h"
#include "watch_utility.h"

#include <stdio.h>
#include <stdlib.h>

// Units are quarter-hours east of UTC. A local date comes from Movement's
// configured zone; a travel date uses this fixed offset, including at midnight.
enum { MIN_QUARTERS = -48, MAX_QUARTERS = 56 };
typedef struct {
    char filename[16];
    int8_t quarters;
    int8_t draft;
    bool travel;
    bool editing;
    uint32_t last_minute;
    bool drawn;
} meridien_state_t;

static void two_digits(char out[3], unsigned number) {
    out[0] = '0' + (number / 10) % 10;
    out[1] = '0' + number % 10;
    out[2] = 0;
}

static void clear_mode(void) {
    watch_clear_indicator(WATCH_INDICATOR_PM);
    watch_clear_indicator(WATCH_INDICATOR_24H);
    watch_set_colon();
}

static void draw_offset(const meridien_state_t *state) {
    const unsigned minutes = (unsigned)abs(state->draft) * 15;
    char hours[3], mins[3];
    two_digits(hours, minutes / 60);
    two_digits(mins, minutes % 60);
    clear_mode();
    watch_display_text(WATCH_POSITION_TOP_LEFT, state->draft < 0 ? " W" : " E");
    watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
    watch_display_text(WATCH_POSITION_HOURS, hours);
    watch_display_text(WATCH_POSITION_MINUTES, mins);
    watch_display_text(WATCH_POSITION_SECONDS, "  ");
}

static void draw_time(meridien_state_t *state, bool force) {
    watch_date_time_t time = state->travel ? movement_get_utc_date_time() : movement_get_local_date_time();
    uint32_t minute = time.reg >> 6;
    if (!force && state->drawn && state->last_minute == minute) return;
    state->drawn = true;
    state->last_minute = minute;
    if (state->travel) {
        uint32_t utc = watch_utility_date_time_to_unix_time(time, 0);
        time = watch_utility_date_time_from_unix_time(utc, 900 * state->quarters);
    }
    clear_mode();
    watch_display_text(WATCH_POSITION_TOP_LEFT, !state->travel ? "LO" : (state->quarters ? "TZ" : "Ut"));
    // Second Movement returns a zero value when an offset crosses the RTC's
    // supported year range (2020–2083).
    if (!time.reg) {
        watch_display_text(WATCH_POSITION_TOP_RIGHT, "--");
        watch_display_text(WATCH_POSITION_BOTTOM, "----  ");
        return;
    }
    unsigned hour = time.unit.hour;
    movement_clock_mode_t mode = movement_clock_mode_24h();
    if (mode == MOVEMENT_CLOCK_MODE_12H) {
        if (hour >= 12) watch_set_indicator(WATCH_INDICATOR_PM);
        hour %= 12;
        if (!hour) hour = 12;
    } else {
        watch_set_indicator(WATCH_INDICATOR_24H);
    }
    char hours[3], mins[3], day[3];
    two_digits(hours, hour);
    if (mode != MOVEMENT_CLOCK_MODE_024H && hours[0] == '0') hours[0] = ' ';
    two_digits(mins, time.unit.minute);
    two_digits(day, time.unit.day);
    if (day[0] == '0') day[0] = ' '; // The classic LCD has a partial tens digit here.
    watch_display_text(WATCH_POSITION_TOP_RIGHT, day);
    watch_display_text(WATCH_POSITION_HOURS, hours);
    watch_display_text(WATCH_POSITION_MINUTES, mins);
    watch_display_text(WATCH_POSITION_SECONDS, "  ");
}

void meridien_face_setup(uint8_t index, void **context) {
    if (*context) return;
    meridien_state_t *state = calloc(1, sizeof(*state));
    if (!state) return;
    snprintf(state->filename, sizeof(state->filename), "merid%03u.dat", (unsigned)index);
    int8_t value;
    if (filesystem_get_file_size(state->filename) == 1 &&
        filesystem_read_file(state->filename, (char *)&value, 1) &&
        value >= MIN_QUARTERS && value <= MAX_QUARTERS) state->quarters = value;
    *context = state;
}

void meridien_face_activate(void *context) {
    meridien_state_t *state = context;
    if (!state) return;
    state->drawn = false;
    state->editing = false;
}

bool meridien_face_loop(movement_event_t event, void *context) {
    meridien_state_t *state = context;
    if (!state) return movement_default_loop_handler(event);
    switch (event.event_type) {
        case EVENT_ALARM_LONG_PRESS:
            if (state->editing) {
                if (state->draft != state->quarters &&
                    !filesystem_write_file(state->filename, (char *)&state->draft, 1)) return true;
                state->quarters = state->draft;
                state->editing = false;
                state->travel = true;
                draw_time(state, true);
            } else {
                state->editing = true;
                state->draft = state->quarters;
                draw_offset(state);
            }
            break;
        case EVENT_ALARM_BUTTON_UP:
            if (state->editing) {
                state->draft = state->draft == MAX_QUARTERS ? MIN_QUARTERS : state->draft + 1;
                draw_offset(state);
            } else {
                state->travel = !state->travel;
                draw_time(state, true);
            }
            break;
        case EVENT_LIGHT_BUTTON_UP:
            if (state->editing) {
                state->draft = state->draft == MIN_QUARTERS ? MAX_QUARTERS : state->draft - 1;
                draw_offset(state);
            }
            return movement_default_loop_handler(event);
        case EVENT_TIMEOUT:
            state->editing = false;
            draw_time(state, true);
            break;
        case EVENT_ACTIVATE:
        case EVENT_LOW_ENERGY_UPDATE:
        case EVENT_TICK:
            if (!state->editing) draw_time(state, event.event_type == EVENT_ACTIVATE);
            break;
        default:
            return movement_default_loop_handler(event);
    }
    return true;
}

void meridien_face_resign(void *context) {
    meridien_state_t *state = context;
    if (state) state->editing = false;
}
