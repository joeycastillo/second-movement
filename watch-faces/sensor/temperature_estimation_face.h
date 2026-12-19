/*
 * MIT License
 *
 * Copyright (c) 2026 Mitch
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
 * Temperature estimation face
 *
 * This face estimates the ambient temperature while the sensor is still in cooldown or heatup phase.
 * It's using Newtons Law of Cooling to calculate the end value of a falling/rising temperature curve.
 * The coefficient that the law requires is a property of the watch hardware, and can be determined by the program.
 *
 * MODES:
 * - TE: Raw sensor temperature
 * - ET: Estimated ambient temperature
 * - CO: Heat transfer coefficient calculation
 * 
 * Temperature: 
 * In this mode the raw sensor temperature is displayed, similar to the temperature_display_face.
 * 
 * Estimated Temperature:
 * In this mode the estimated ambient temperature is displayed.
 * The top right shows the estimate error. If it's <= 3, the estimate is considered stable.
 * If a stable estimation is maintained for one minute, LAP is shown.
 * 
 * Coefficient Calculation:
 * In this mode the watch calculates the heat transfer coefficient required for the estimation. Default is 0.002 
 * For the calculation you need to put the watch in a stable environment which has a different temperature than the watch.
 * For example, you can take it off your wrist at ~30°C and place it in a room at ~20°C.
 * Then start the coefficient calculation, and don't move the watch until it finishes (30-45 minutes, timeout is 120 minutes)
 * The watch will record the cooldown curve until the temperature stabilizes, 
 * and then show the calculated heat transfer coefficient.
 * 
 * BUTTONS
 *
 *   ALARM press       Toggle TM/ET. 
 *   ALARM long press  Restart logging and clear the buffer.             
 *   LIGHT press       Turn on the LED.
 *   LIGHT long press  Enter/leave settings.
 *
 * SETTINGS
 *
 *   BUF  Buffer size: more gives more accurate estimates but slower response to changes (default 60)
 *   AVG  Moving average period: more gives smoother estimates but slower response to changes (default 45)
 *   UNI  Celsius or Fahrenheit. Applies to the whole watch.
 *   COE  Heat transfer coefficient (0.00000 to 9.99999) (default 0.00200)
 *   CALC Start coefficient calculation (y/n).
 */

typedef enum {
    temperature_estimation_waiting,
    temperature_estimation_running,
    temperature_estimation_setting,
    temperature_estimation_coefficient
} temperature_estimation_mode_t;

typedef struct {
    float *data;             // the data points
    int length;              // current number of valid entries in the buffer
    int head_index;          // index of the most recent entry (-1 when empty)
    int max;                 // maximum capacity of the buffer
} temperature_estimation_rolling_buffer_t; //rolling buffer

typedef struct {
    temperature_estimation_rolling_buffer_t buffer; // rolling buffer holding recent raw temperature samples
    float ema;                          // exponential moving average of the calculated ambient temperatures
    float ema_error;                    // exponential moving average of the deviation of ema and the calculated ambient temperature
    int8_t stable_seconds;              // seconds of stable error; -1 before the first stable reading
    temperature_estimation_mode_t mode; // current mode (waiting, running, setting, coefficient calculation, ...)
    uint8_t settings_state;             // selected setting when in settings mode
    bool show_real_temperature;         // if true: show the raw temperature, not the estimated one 
    bool quick_ticks_running;           // if true: the user is holding down button to quickly advance through settings
    
    // settings
    float coefficient;                  // heat transfer coefficient
    int buffer_size;                    // how many raw datapoints shall be used for the estimation
    int average_count;                  // time periods for ema
    bool start_coefficient_calculation; // to start the coefficient calculation process
} temperature_estimation_state_t;

void temperature_estimation_face_setup(uint8_t watch_face_index, void ** context_ptr);
void temperature_estimation_face_activate(void *context);
bool temperature_estimation_face_loop(movement_event_t event, void *context);
void temperature_estimation_face_resign(void *context);

#define temperature_estimation_face ((const watch_face_t){ \
    temperature_estimation_face_setup, \
    temperature_estimation_face_activate, \
    temperature_estimation_face_loop, \
    temperature_estimation_face_resign, \
    NULL, \
})
