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

#ifndef CURRENCY_FACE_H_
#define CURRENCY_FACE_H_

/*
 * CURRENCY CONVERSION face
 *
 * Converts an amount in a source currency to a destination currency using a
 * stored conversion factor. Requires the custom LCD and an accelerometer.
 *
 * Entering an amount: tap the watch to count up the current digit; the next
 * digit shows as _ until you tap it. Pause about a second to move on to the
 * next digit. Flick your wrist (turn it away and back) to enter a zero. Pause
 * about two and a half seconds to convert. For example, 2503 is:
 *   tap tap, pause, tap x5, pause, flick, pause, tap tap tap, long pause.
 * Or press Alarm to convert right away without waiting.
 *
 * The result shows whole units in the large digits and cents in the small
 * seconds digits, up to 19999.99. Press Alarm to start a new conversion.
 *
 * Settings: long press Alarm. Light moves to the next field; Alarm changes it.
 *   - Source currency code (three letters), shown with a fixed 01.0000
 *   - Destination currency code (three letters), shown with the factor
 *   - The factor, 00.0001 to 199.9999. The first field sets the leading 1
 *     and the tens digit together (0-19), then the ones digit and four
 *     decimal places.
 * Together the two screens read like an exchange rate: CNY 01.0000 = USD 00.1494.
 * Light after the last field, or a long press of Alarm, saves and exits.
 */

#include "movement.h"
#include "currency_face_logic.h"

typedef enum {
    CURRENCY_MODE_ENTRY = 0,
    CURRENCY_MODE_RESULT,
    CURRENCY_MODE_SETTINGS,
    CURRENCY_MODE_NO_LCD,
    CURRENCY_MODE_NO_ACCELEROMETER,
} currency_mode_t;

typedef struct {
    currency_settings_t settings;   // saved settings in use
    currency_settings_t editing;    // working copy while in settings mode
    currency_entry_t entry;
    currency_mode_t mode;
    uint8_t setting_slot;           // 0 to CURRENCY_SETTINGS_SLOTS - 1 while in settings mode
    bool listening;                 // tap and orientation detection are on
    bool result_overflow;
    uint32_t result;                // in hundredths
} currency_state_t;

void currency_face_setup(uint8_t watch_face_index, void ** context_ptr);
void currency_face_activate(void *context);
bool currency_face_loop(movement_event_t event, void *context);
void currency_face_resign(void *context);

#define currency_face ((const watch_face_t){ \
    currency_face_setup, \
    currency_face_activate, \
    currency_face_loop, \
    currency_face_resign, \
    NULL, \
})

#endif // CURRENCY_FACE_H_
