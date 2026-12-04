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

#pragma once

#include "movement.h"

/*
 * Meridien by Norulab. ALARM switches between local time (LO) and a fixed
 * travel zone (UT for UTC, TZ for an offset). The upper right is its date.
 * Hold ALARM to edit. ALARM adds 15 minutes; LIGHT subtracts 15 minutes.
 * Hold ALARM again to save. E and W mean east and west of UTC.
 */

void meridien_face_setup(uint8_t index, void **context);
void meridien_face_activate(void *context);
bool meridien_face_loop(movement_event_t event, void *context);
void meridien_face_resign(void *context);

#define meridien_face ((const watch_face_t){meridien_face_setup, meridien_face_activate, meridien_face_loop, meridien_face_resign, NULL})
