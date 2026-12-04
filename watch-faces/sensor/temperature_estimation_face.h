/*
 * MIT License
 *
 * Copyright (c) 2025 Mitch42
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
 * TEMPERATURE ESTIMATION
 *
 * A watch worn on the wrist is warmed by the body, so its temperature sensor
 * reads too high. This face compensates for that: it records the sensor
 * readings and uses Newton's law of cooling to estimate the ambient
 * temperature the watch is converging to, long before the sensor itself
 * has reached it.
 *
 * ESTIMATION
 *
 *   1. While running, the face takes one sensor reading per second and keeps
 *      the most recent BUF readings in a rolling buffer. Estimation starts
 *      when the first and latest readings differ by more than 0.2 C, or
 *      when the buffer fills. Until then, EST shows the raw temperature.
 *
 *   2. Every second, the ambient temperature is calculated from the buffer with a
 *      least-squares fit of Newton's law of cooling, using the stored heat
 *      transfer coefficient.
 *
 *   3. The calculated ambient temperatures are smoothed with an exponential
 *      moving average over AVG periods. This is the estimated ambient
 *      temperature that is displayed. The moving average of its deviation from
 *      the calculated ambient temperatures is shown as the error.
 *
 * DISPLAY
 *
 *   TEM  Top left. Showing the raw sensor temperature.
 *   EST  Top left. Showing the estimated ambient temperature. The top right
 *        shows the error in tenths of a degree (99 max). A large number
 *        means that the estimation is not yet stable.
 *   COE  Top left. Coefficient calculation is running or being edited.
 *
 *   The SIGNAL indicator blinks while measuring. LAP indicates an estimate
 *   with error below 0.35 C continuously for more than a minute.
 *   Temperatures are shown in Celsius or Fahrenheit, depending on the UNI
 *   setting.
 *
 * COEFFICIENT CALCULATION
 *
 *   The heat transfer coefficient depends on the watch and how it is worn, so
 *   it can be measured. Take the watch off the wrist, warm it up, and start
 *   the calculation.
 *
 *   1. One reading per minute is stored (up to 120 minutes). The top right
 *      shows the number of stored readings.
 *
 *   2. After at least 5 minutes, the watch checks whether the temperature has
 *      been constant (max-min <= 0.1 degrees) for the last 5 minutes. If so,
 *      the watch has reached the ambient temperature.
 *
 *   3. The coefficient is then calculated by a linear regression of the
 *      logarithmic cooling curve. The first 5 minutes and all readings
 *      within 2 degrees of the ambient temperature are ignored, because the
 *      heat flow is unstable there. The result is stored and shown with
 *      5 decimal places, limited to 0 .. 9.99999.
 *
 *   If the buffer fills up before equilibrium is reached, FULL is shown
 *   and the old coefficient is kept. If the readings do not allow a valid
 *   coefficient (for example the watch already was at ambient temperature,
 *   so too few readings remain), FAIL is shown and the old coefficient is
 *   kept.
 *
 * BUTTONS
 *
 *   ALARM press       Toggle between raw (TEM) and estimated (EST) temperature.
 *                     When stopped (FULL / finished coefficient calculation),
 *                     restart temperature logging.
 *   ALARM long press  Restart logging and clear the buffer. During coefficient
 *                     calculation: abort it and start logging.
 *   LIGHT press       Turn on the LED.
 *   LIGHT long press  Open settings. In settings: leave them and start
 *                     logging, or the coefficient calculation if selected.
 *
 * SETTINGS
 *
 *   LIGHT press steps through the settings, ALARM press changes the value,
 *   ALARM long press changes it quickly. The selected value blinks.
 *   After the last setting, logging is started.
 *
 *   BU  Buffer size, more readings give a more stable estimation, but reacts more slowly.
 *   AV  Average count, periods of the moving average.
 *   UN  Unit, Celsius or Fahrenheit. Applies to the whole watch.
 *   CO  Heat transfer coefficient, one digit at a time (6 digits, 0.00000
 *       .. 9.99999).
 *   CO  CALC, y/n. Start the coefficient calculation when leaving settings.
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
