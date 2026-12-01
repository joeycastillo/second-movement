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

#include <stdio.h>
#include <string.h>
#include "currency_face_logic.h"

void currency_settings_set_defaults(currency_settings_t *settings) {
    memset(settings, 0, sizeof(currency_settings_t));
    settings->factor = CURRENCY_FACTOR_DEFAULT;
    memcpy(settings->source, "CUR", 3);
    memcpy(settings->destination, "DST", 3);
}

static bool _code_is_valid(const char *code) {
    for (uint8_t i = 0; i < 3; i++) {
        if (code[i] < 'A' || code[i] > 'Z') return false;
    }
    return true;
}

bool currency_settings_are_valid(const currency_settings_t *settings) {
    return settings->factor >= 1 && settings->factor <= CURRENCY_FACTOR_MAX &&
           _code_is_valid(settings->source) && _code_is_valid(settings->destination);
}

bool currency_settings_equal(const currency_settings_t *a, const currency_settings_t *b) {
    // compare field by field; struct padding may differ
    return a->factor == b->factor &&
           memcmp(a->source, b->source, 3) == 0 &&
           memcmp(a->destination, b->destination, 3) == 0;
}

static char _next_letter(char letter) {
    return (letter >= 'A' && letter < 'Z') ? letter + 1 : 'A';
}

void currency_settings_increment_slot(currency_settings_t *settings, uint8_t slot) {
    uint32_t whole = settings->factor / 10000;
    uint32_t fraction = settings->factor % 10000;

    if (slot < 3) {
        settings->source[slot] = _next_letter(settings->source[slot]);
    } else if (slot < 6) {
        settings->destination[slot - 3] = _next_letter(settings->destination[slot - 3]);
    } else if (slot == 6) {
        // the leading 1 and the tens digit are a single field, 0-19
        whole = ((whole / 10 + 1) % 20) * 10 + whole % 10;
    } else if (slot == 7) {
        whole = (whole / 10) * 10 + (whole % 10 + 1) % 10;
    } else if (slot < CURRENCY_SETTINGS_SLOTS) {
        static const uint16_t places[4] = {1000, 100, 10, 1};
        uint32_t place = places[slot - 8];
        uint32_t digit = (fraction / place) % 10;
        fraction = fraction - digit * place + ((digit + 1) % 10) * place;
    }

    settings->factor = whole * 10000 + fraction;
}

bool currency_convert(uint32_t amount, uint32_t factor, uint32_t *hundredths) {
    // amount * factor is in ten-thousandths; divide by 100 for hundredths, rounding half up.
    uint64_t result = ((uint64_t)amount * factor + 50) / 100;

    if (result > CURRENCY_RESULT_MAX) return false;
    *hundredths = (uint32_t)result;
    return true;
}

void currency_format_result(uint32_t hundredths, char *buf) {
    // the display can't show more; clamping also proves to the compiler that the output fits in 8 bytes
    if (hundredths > CURRENCY_RESULT_MAX) hundredths = CURRENCY_RESULT_MAX;

    unsigned long whole = hundredths / 100;
    unsigned long cents = hundredths % 100;

    if (whole >= 10000) {
        // a 7 character string starting with 1 lights the leading 1 segment for the ten-thousands place
        snprintf(buf, 8, "1%04lu%02lu", whole - 10000, cents);
    } else {
        snprintf(buf, 8, "%4lu%02lu", whole, cents);
    }
}

void currency_format_factor(uint32_t factor, char *buf) {
    // the display can't show more; clamping also proves to the compiler that the output fits in 8 bytes
    if (factor > CURRENCY_FACTOR_MAX) factor = CURRENCY_FACTOR_MAX;

    unsigned long whole = factor / 10000;
    unsigned long fraction = factor % 10000;

    if (whole >= 100) {
        snprintf(buf, 8, "1%02lu%04lu", whole - 100, fraction);
    } else {
        snprintf(buf, 8, "%02lu%04lu", whole, fraction);
    }
}

void currency_entry_reset(currency_entry_t *entry, uint32_t now, bool face_up) {
    memset(entry, 0, sizeof(currency_entry_t));
    entry->flick_armed = face_up;
    entry->started = now;
    entry->last_input = now;
}

static void _commit_pending(currency_entry_t *entry) {
    if (entry->pending && entry->count < CURRENCY_MAX_DIGITS) {
        entry->digits[entry->count++] = entry->pending;
    }
    entry->pending = 0;
}

currency_entry_result_t currency_entry_tap(currency_entry_t *entry, uint32_t now) {
    if (entry->count >= CURRENCY_MAX_DIGITS) return CURRENCY_ENTRY_NONE;

    entry->last_input = now;
    // a digit can't go past 9; ignore the tap, but it still counts as activity
    if (entry->pending >= 9) return CURRENCY_ENTRY_NONE;

    entry->pending++;
    entry->last_tap = now;
    return CURRENCY_ENTRY_CHANGED;
}

currency_entry_result_t currency_entry_orientation(currency_entry_t *entry, bool face_up, uint32_t now) {
    if (face_up) {
        entry->flick_armed = true;
        return CURRENCY_ENTRY_NONE;
    }
    if (!entry->flick_armed) return CURRENCY_ENTRY_NONE;

    // turned away from face-up: this is a flick, and it enters a zero.
    entry->flick_armed = false;
    if (entry->count >= CURRENCY_MAX_DIGITS) return CURRENCY_ENTRY_NONE;

    // A sharp flick can also trip the tap detector just before the orientation change. If the only tap on the
    // digit in progress landed that recently, it came from the flick: drop it. Committed digits are never touched.
    if (entry->pending == 1 && (uint32_t)(now - entry->last_tap) <= CURRENCY_TAP_UNDO_TICKS) {
        entry->pending = 0;
    }
    _commit_pending(entry);
    if (entry->count < CURRENCY_MAX_DIGITS) entry->digits[entry->count++] = 0;
    entry->last_input = now;

    return CURRENCY_ENTRY_CHANGED;
}

currency_entry_result_t currency_entry_poll(currency_entry_t *entry, uint32_t now) {
    if (currency_entry_is_empty(entry)) {
        if ((uint32_t)(now - entry->started) >= CURRENCY_IDLE_TICKS) return CURRENCY_ENTRY_IDLE;
        return CURRENCY_ENTRY_NONE;
    }

    uint32_t quiet = now - entry->last_input;
    if (quiet >= CURRENCY_CONVERT_GAP_TICKS) {
        _commit_pending(entry);
        return CURRENCY_ENTRY_CONVERT;
    }
    if (entry->pending && quiet >= CURRENCY_DIGIT_GAP_TICKS) {
        _commit_pending(entry);
        return CURRENCY_ENTRY_CHANGED;
    }

    return CURRENCY_ENTRY_NONE;
}

void currency_entry_finish(currency_entry_t *entry) {
    _commit_pending(entry);
}

bool currency_entry_is_empty(const currency_entry_t *entry) {
    return entry->count == 0 && entry->pending == 0;
}

uint32_t currency_entry_amount(const currency_entry_t *entry) {
    uint32_t amount = 0;

    for (uint8_t i = 0; i < entry->count; i++) amount = amount * 10 + entry->digits[i];

    return amount;
}

void currency_entry_format(const currency_entry_t *entry, char *buf) {
    uint8_t i;

    for (i = 0; i < entry->count; i++) buf[i] = '0' + entry->digits[i];
    if (i < CURRENCY_MAX_DIGITS) {
        buf[i] = entry->pending ? '0' + entry->pending : '_';
        i++;
    }
    for (; i < CURRENCY_MAX_DIGITS; i++) buf[i] = ' ';
    buf[CURRENCY_MAX_DIGITS] = '\0';
}
