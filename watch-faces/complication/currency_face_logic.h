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

#ifndef CURRENCY_FACE_LOGIC_H_
#define CURRENCY_FACE_LOGIC_H_

/*
 * Hardware-independent logic for the currency face: settings, conversion math,
 * display formatting and the tap/flick entry state machine. This file includes
 * nothing from watch or movement, so it can be compiled and tested on a host.
 */

#include <stdint.h>
#include <stdbool.h>

// Times are in RTC counter ticks; see watch_rtc_get_counter().
#define CURRENCY_TICKS_PER_SECOND 128
#define CURRENCY_DIGIT_GAP_TICKS (CURRENCY_TICKS_PER_SECOND)             // a ~1 s pause commits the digit being tapped in
#define CURRENCY_CONVERT_GAP_TICKS (CURRENCY_TICKS_PER_SECOND * 5 / 2)   // a ~2.5 s pause converts
#define CURRENCY_IDLE_TICKS (CURRENCY_TICKS_PER_SECOND * 10)             // ~10 s with nothing entered stops listening
#define CURRENCY_TAP_UNDO_TICKS (CURRENCY_TICKS_PER_SECOND / 4)          // a tap this close before a flick came from the flick

#define CURRENCY_MAX_DIGITS 6
#define CURRENCY_FACTOR_ONE 10000                  // factors are stored x 10000, so this is 1.0000
#define CURRENCY_FACTOR_DEFAULT CURRENCY_FACTOR_ONE
#define CURRENCY_FACTOR_MAX 1999999                // 199.9999
#define CURRENCY_RESULT_MAX 1999999                // 19999.99, in hundredths

// Settings fields, in the order Light steps through them:
// 0-2 source letters, 3-5 destination letters, 6 leading 1 + tens digit (0-19), 7 ones digit, 8-11 decimals.
#define CURRENCY_SETTINGS_SLOTS 12

typedef struct {
    uint32_t factor;        // conversion factor x 10000; 1 source unit = factor / 10000 destination units
    char source[3];         // 'A'..'Z', not null-terminated
    char destination[3];    // 'A'..'Z', not null-terminated
} currency_settings_t;

void currency_settings_set_defaults(currency_settings_t *settings);
bool currency_settings_are_valid(const currency_settings_t *settings);
bool currency_settings_equal(const currency_settings_t *a, const currency_settings_t *b);
void currency_settings_increment_slot(currency_settings_t *settings, uint8_t slot);

/** @brief Converts a whole-unit amount using a factor stored x 10000.
  * @param hundredths receives the result in hundredths (cents), rounded half up.
  * @return false if the result is larger than CURRENCY_RESULT_MAX.
  */
bool currency_convert(uint32_t amount, uint32_t factor, uint32_t *hundredths);

/** @brief Formats a result for the main line: whole units in the large digits, cents in the seconds digits.
  * @param buf at least 8 bytes. Receives 6 characters, or 7 starting with '1' to light the leading 1 segment.
  */
void currency_format_result(uint32_t hundredths, char *buf);

/** @brief Formats a factor for the main line, zero-padded, for display with the decimal point lit.
  * @param buf at least 8 bytes. Receives 6 characters, or 7 starting with '1' to light the leading 1 segment.
  */
void currency_format_factor(uint32_t factor, char *buf);

typedef enum {
    CURRENCY_ENTRY_NONE = 0,    // nothing changed
    CURRENCY_ENTRY_CHANGED,     // the number changed; redraw it
    CURRENCY_ENTRY_CONVERT,     // entry is finished; convert now
    CURRENCY_ENTRY_IDLE,        // nothing entered for too long; stop listening
} currency_entry_result_t;

typedef struct {
    uint8_t digits[CURRENCY_MAX_DIGITS];
    uint8_t count;          // number of committed digits
    uint8_t pending;        // value of the digit being tapped in; 0 means no digit in progress
    bool flick_armed;       // true once the watch has been face-up since the last flick
    uint32_t started;       // when entry began, for the idle timeout
    uint32_t last_input;    // time of the last tap or flick
    uint32_t last_tap;      // time of the last tap
} currency_entry_t;

/** @brief Starts a new entry.
  * @param face_up whether the watch is face-up right now. If it isn't, the first flick only counts
  *        after the watch has been face-up once, so starting out tilted doesn't enter a zero.
  */
void currency_entry_reset(currency_entry_t *entry, uint32_t now, bool face_up);
currency_entry_result_t currency_entry_tap(currency_entry_t *entry, uint32_t now);
currency_entry_result_t currency_entry_orientation(currency_entry_t *entry, bool face_up, uint32_t now);
currency_entry_result_t currency_entry_poll(currency_entry_t *entry, uint32_t now);
void currency_entry_finish(currency_entry_t *entry);   // commits the digit in progress without waiting for the pause
bool currency_entry_is_empty(const currency_entry_t *entry);
uint32_t currency_entry_amount(const currency_entry_t *entry);

/** @brief Formats the number being entered for the main line: digits, then the digit in progress or _.
  * @param buf at least 8 bytes. Receives exactly 6 characters.
  */
void currency_entry_format(const currency_entry_t *entry, char *buf);

#endif // CURRENCY_FACE_LOGIC_H_
