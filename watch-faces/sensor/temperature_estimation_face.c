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

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "temperature_estimation_face.h"

// Default initial values
#define TEMPERATURE_ESTIMATION_DEFAULT_COEFFICIENT 0.002F //default coefficient
#define TEMPERATURE_ESTIMATION_DEFAULT_BUFFER_SIZE 60 //default buffer size for temperature values
#define TEMPERATURE_ESTIMATION_DEFAULT_AVERAGE_COUNT 45 //default sample count for averaging

// Constants for showing the estimated temperature
#define TEMPERATURE_ESTIMATION_BUFFER_SIZE_MAX 120 //max buffer size for temperature values
#define TEMPERATURE_ESTIMATION_AVERAGING_MAX 120 //max sample count for averaging
#define TEMPERATURE_ESTIMATION_START_DELTA 0.2f //temperature change in Celsius before starting estimation
#define TEMPERATURE_ESTIMATION_STABLE_SECONDS 60 //required stable seconds before showing LAP

// Constants for coefficient calculation
#define TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES 5 //defines how long the temperature shall be constant to determine that equilibrium has been reached.
#define TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_TRESHOLD 0.1 //defines the maximum allowed temperature deviation to determine that equilibrium has been reached.
#define TEMPERATURE_ESTIMATION_CALCULATION_IGNORE_START_MINUTES 5 //if you start coefficient calculation, the watch is waiting for IGNORE_START_MINUTES minutes to ensure that the temperature flow is stable
#define TEMPERATURE_ESTIMATION_CALCULATION_AMBIENT_TEMP_DELTA 2.0 //ignore everything below (temp_ambient - AMBIENT_TEMP_DELTA), as the temperature is too close to the ambient temperature, making the temperature flow become unstable

// int debug_index = 0;
// float debug_data[] = { 29.2, 29.2, 29.2, 29.2, 29.2, 29.2, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.1, 29.0, 29.0, 29.0, 29.0, 29.0, 29.0, 29.0, 29.0, 29.0, 29.0, 28.9, 28.9, 28.9, 28.9, 28.9, 28.9, 28.9, 28.9, 28.9, 28.9, 28.8, 28.8, 28.8, 28.8, 28.8, 28.8, 28.8, 28.8, 28.8, 28.8, 28.7, 28.7, 28.7, 28.7, 28.7, 28.7, 28.7, 28.7, 28.7, 28.7, 28.6, 28.6, 28.6, 28.6, 28.6, 28.6, 28.6, 28.6, 28.6, 28.6, 28.5, 28.5, 28.5, 28.5, 28.5, 28.5, 28.5, 28.5, 28.5, 28.5, 28.4, 28.4, 28.4, 28.4, 28.4, 28.4, 28.3, 28.3, 28.3, 28.3, 28.3, 28.3, 28.3, 28.3, 28.2, 28.2, 28.2, 28.2, 28.2, 28.2, 28.2, 28.2, 28.2, 28.2, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.1, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 28.0, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.9, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.8, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.7, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.6, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.5, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.4, 27.3, 27.3, 27.3, 27.3, 27.3, 27.3, 27.3, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.2, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.1, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 27.0, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.9, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.8, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.7, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.6, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.5, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.4, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.3, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.2, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.1, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 26.0, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.9, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.8, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.7, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.6, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.5, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.4, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.3, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.2, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.1, 25.0, 25.1, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 25.0, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.9, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.8, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.7, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.6, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.5, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.4, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.3, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.2, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.1, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 24.0, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.9, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.8, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.7, 23.6, 23.7, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.6, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.5, 23.4, 23.5, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.4, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.3, 23.2, 23.3, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.2, 23.1, 23.2, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.1, 23.0, 23.1, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 23.0, 22.9, 23.0, 23.0, 23.0, 22.9, 22.9, 22.9, 22.9, 23.0, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.9, 22.8, 22.9, 22.9, 22.9, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.7, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.8, 22.7, 22.7, 22.7, 22.8, 22.8, 22.7, 22.7, 22.7, 22.8, 22.7 };

// float movement_get_temperature(void) {
//     float ret= debug_data[debug_index];
//     debug_index = (debug_index + 1) % 2168;
//     return ret;
// }

// ---------------------------
// Rolling buffer
// ---------------------------

/// @brief reset a rolling buffer
/// @param usable_length maximum number of entries the buffer can hold
static void temperature_estimation_face_init_rolling_buffer(temperature_estimation_rolling_buffer_t *buffer, int usable_length) {
    buffer->head_index = -1;
    buffer->length = 0;
    buffer->max = usable_length;
}

/// @brief add a value to a rolling buffer
static void temperature_estimation_face_add_to_rolling_buffer(temperature_estimation_rolling_buffer_t *buffer, float value) {
    buffer->head_index = (buffer->head_index + 1) % buffer->max;
    buffer->length = buffer->length + 1 < buffer->max ? buffer->length + 1 : buffer->max;
    buffer->data[buffer->head_index] = value;
}

// ---------------------------
// Calculation of ambient temperature
// ---------------------------

/// @brief calculate ambient temperature with a closed-form least squares solution of Newton's law of cooling, 
//         performing a linear regression on the linearized exponential temperature curve
static float temperature_estimation_face_calculate_ambient_temperature(temperature_estimation_rolling_buffer_t *buffer, float coefficient) {
    const float alpha = expf(-coefficient); // dt = 1s
    float numerator = 0.0f;
    float denominator = 0.0f;
    float e = 1.0f;
    uint16_t index = (buffer->head_index + 1) % buffer->length;
    const float t0 = buffer->data[index];
    
    for (uint16_t i = 0; i < buffer->length; i++) {
        const float w = 1.0f - e;
        numerator   += w * (buffer->data[index] - e * t0);
        denominator += w * w;
        e *= alpha;
        index = (index + 1) % buffer->length;
    }

    return denominator <= 0.0f ? t0 : (numerator / denominator);
}

/// @brief calculate the exponential moving average of the ambient temperature, and the error of the ambient temperature
static void temperature_estimation_face_calculate_ema(temperature_estimation_state_t *state) {
    temperature_estimation_rolling_buffer_t *buffer = &state->buffer;
    int oldest_index = buffer->length == buffer->max ? (buffer->head_index + 1) % buffer->max : 0;
    if (buffer->length > 0 && (state->ema != -999 || buffer->length == buffer->max || fabsf(buffer->data[buffer->head_index] - buffer->data[oldest_index]) >= TEMPERATURE_ESTIMATION_START_DELTA)) {
        // start determining ambient temperature when we collected enough samples for a first estimation
        float ambient_temperature = temperature_estimation_face_calculate_ambient_temperature(&state->buffer, state->coefficient);
        float alpha = 2.0f / (state->average_count + 1); // Alpha = 2 / (N + 1), where N is the number of periods
        state->ema = state->ema == -999 ? ambient_temperature : ((ambient_temperature * alpha) + (state->ema * (1 - alpha))); //EMA = (Value * Alpha) + (EMA_Before * (1 - Alpha))        
        // calculate ema of error
        float error = fabs(state->ema - ambient_temperature);
        alpha = 2.0f / (30 + 1); // Alpha = 2 / (N + 1), where N is the number of periods (TODO: currently fixed at 30)
        state->ema_error = state->ema_error == -999 ? error : ((error * alpha) + (state->ema_error * (1 - alpha))); //EMA = (Value * Alpha) + (EMA_Before * (1 - Alpha))       
    }
}

// ---------------------------
// Calculation of coefficient
// ---------------------------

/// @brief calculate heat transfer coefficient of Newtons law of cooling, using all points and performing a linear regression of the transformed logarithmic curve
/// @param buffer the rolling buffer containing temperature readings
/// @param ambient_temp_cnt for how many minutes was the temperature stable when the coefficient calculation was finished
/// @param ignore_start_cnt number of initial readings to ignore (the first minutes are considered unstable)
/// @param ignore_delta_temp temperature difference to stop considering further points (the samples near the ambient temperature are unstable)
/// @return the coefficient, or 0 if the data does not allow a valid one (e.g. too few usable points)
static float temperature_estimation_face_calculate_coefficient_with_linear_regression(temperature_estimation_rolling_buffer_t *buffer, int ambient_temp_cnt, int ignore_start_cnt, float ignore_delta_temp) {
    //the last n readings are used for telling the ambient temperature
    float temp_ambient = 0;
    for (int i = buffer->length - ambient_temp_cnt; i < buffer->length; i++) {
        temp_ambient += buffer->data[i];
    }
    temp_ambient /= ambient_temp_cnt;

    //calculate values for linear regression, formula is: -m=(nΣxy-ΣxΣy)/(mΣx²-(Σx)²)
    float sum_x = 0;
    float sum_y = 0;
    float sum_xx = 0;
    float sum_xy = 0;
    int n = 0; 
    for (int i = ignore_start_cnt; i < buffer->length; i++) {
        if (fabsf(buffer->data[i] - temp_ambient) <= ignore_delta_temp) {
            break; //temperature is near ambient temperature, becoming unstable
        } else {
            float x = (i - ignore_start_cnt) * 60.0; //x = delta time in seconds
            float y = logf(fabsf(buffer->data[i] - temp_ambient)); //y = ln(|T - Tambient|), also valid when heating up
            sum_x += x;
            sum_y += y;
            sum_xx += x * x;
            sum_xy += x * y;
            n++;
        }
    }

    //calculate the slope of the linear regression line, which corresponds to the negative of the heat transfer coefficient
    float denominator = n * sum_xx - sum_x * sum_x; // 0 if n < 2
    if (denominator == 0) return 0;
    float result = -((n * sum_xy - sum_x * sum_y) / denominator);
    return result > 0 ? result : 0; // also rejects NaN
}

/// @brief check if max-min of the last n values of buffer is <= TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_TRESHOLD, with n = TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES
static bool temperature_estimation_face_equilibrium_reached(temperature_estimation_rolling_buffer_t *buffer) {
    //we know that buffer->length < buffer->max, and also that the buffer has at least TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES values
    float min = buffer->data[buffer->length - TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES];
    float max = buffer->data[buffer->length - TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES];
    for (int i = buffer->length - TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES + 1; i < buffer->length; i++) {
        if (buffer->data[i] < min) min = buffer->data[i]; // Update minimum
        if (buffer->data[i] > max) max = buffer->data[i]; // Update maximum
    }
    return max - min <= TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_TRESHOLD;
}

// ---------------------------
// Displaying 
// ---------------------------

/// @brief show the coefficient at the bottom line
static void temperature_estimation_face_display_coefficient(float coeff_f) {
    watch_display_text(WATCH_POSITION_BOTTOM, "      ");
    char buf[7];
    int coeff = (int)(coeff_f * 100000 + 0.5); // 0.0013240584 -> 000132
    sprintf(buf, "%06d", coeff); 
    watch_display_text(WATCH_POSITION_BOTTOM, buf);
}

/// @brief display a temperature
/// @param temperature_c temperature in Celsius
/// @param in_fahrenheit true to display in Fahrenheit, false to display Celsius
static void temperature_estimation_face_display_temperature(float temperature_c ) {
    if (movement_use_imperial_units()) watch_display_float_with_best_effort(temperature_c * 1.8 + 32.0, "#F");
    else watch_display_float_with_best_effort(temperature_c, "#C");
}

/// @brief update WATCH_POSITION_TOP_RIGHT and WATCH_POSITION_BOTTOM according to state (running / coefficient calculation)
static void temperature_estimation_face_update_display(temperature_estimation_state_t *state, float temperature) {
    char buf[8];

    if (state->mode == temperature_estimation_coefficient) {         
        //WATCH_POSITION_BOTTOM
        if (state->show_real_temperature) {
            temperature_estimation_face_display_temperature(temperature == -999 ? movement_get_temperature() : temperature);
        } else {
            watch_display_text(WATCH_POSITION_BOTTOM, "COEFF ");    
        }

        //WATCH_POSITION_TOP_RIGHT   
        sprintf(buf, "%2d", state->buffer.length);   
        watch_display_text(WATCH_POSITION_TOP_RIGHT, buf);

    } else if (state->mode == temperature_estimation_running) {
        //WATCH_POSITION_BOTTOM
        if (temperature != -999) {
            temperature_estimation_face_display_temperature(temperature);
        } else if (state->show_real_temperature || state->ema == -999) {
            temperature_estimation_face_display_temperature(movement_get_temperature());
        } else {
            temperature_estimation_face_display_temperature(state->ema);
        }

        //WATCH_POSITION_TOP_RIGHT   
        if (state->show_real_temperature) {
            watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
        } else {   
            float error = state->ema_error == -999 ? 0 : (state->ema_error * 10.0);            
            if (error > 99) {
                sprintf(buf, "99");   
            } else {
                int err = (int)(error + 0.5);
                sprintf(buf, "%2d", err);   
            }
            watch_display_text(WATCH_POSITION_TOP_RIGHT, buf);
        }
    } 
}

/// @brief update WATCH_POSITION_TOP_LEFT according to state (running+temp / running+calc / coefficient calculation)
static void temperature_estimation_face_update_display_top_left(temperature_estimation_state_t *state) {
    if (state->mode == temperature_estimation_coefficient) {
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "COE", "CO");
    } else if (state->show_real_temperature) {
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "TEM", "TE");
    } else {
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "EST", "ET");
    }
}

// ---------------------------
// Settings 
// ---------------------------

/// @brief display current settings on the watch face
/// @param state face state containing settings values
/// @param subsecond current subsecond value used for blink timing
/// @return false if invalid setting state
static bool temperature_estimation_face_display_settings(temperature_estimation_state_t *state, uint8_t subsecond) {
    watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, "      ", "      ");
    watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");

    if (state->settings_state == 0) { //buffer size
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "BUF", "BU");
        if (subsecond % 2 || state->quick_ticks_running) {
            char buf[7];
            sprintf(buf, "%6d", state->buffer_size);
            watch_display_text(WATCH_POSITION_BOTTOM, buf);
        }
    } else if (state->settings_state == 1) { //average count
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "AVG", "AV");
        if (subsecond % 2 || state->quick_ticks_running) {
            char buf[7];
            sprintf(buf, "%6d", state->average_count);
            watch_display_text(WATCH_POSITION_BOTTOM, buf);
        }
    } else if (state->settings_state == 2) { //units
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "UNI", "UN");
        if (subsecond % 2 || state->quick_ticks_running) {
            watch_display_text(WATCH_POSITION_SECONDS, movement_use_imperial_units() ? "#F" : "#C");
        }
    } else if (state->settings_state >= 3 && state->settings_state <= 8) { //coefficient
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "COE", "CO");
        temperature_estimation_face_display_coefficient(state->coefficient);
        if (subsecond % 2 && !state->quick_ticks_running) {
            watch_display_string(" ", state->settings_state + 1);
        }
    } else if (state->settings_state == 9) { //start coefficient calculation
        watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "COE", "CO");
        watch_display_text(WATCH_POSITION_BOTTOM, "CALC  ");
        if (subsecond % 2 || state->quick_ticks_running) {
            watch_display_text(WATCH_POSITION_SECONDS, state->start_coefficient_calculation ? " y" : " n");
        }
    } else {
        return false; 
    }
    return true;
}

/// @brief increase the active setting value
/// @param state face state containing the selected setting
/// @param forward true to increment, false to decrement
static void temperature_estimation_face_advance_settings(temperature_estimation_state_t *state) {
    if (state->settings_state == 0) { //buffer size
        state->buffer_size = state->buffer_size + 1 > TEMPERATURE_ESTIMATION_BUFFER_SIZE_MAX ? 2 : state->buffer_size + 1;
    } else if (state->settings_state == 1) { //average count
        state->average_count = state->average_count + 1 > TEMPERATURE_ESTIMATION_AVERAGING_MAX ? 1 : state->average_count + 1;
    } else if (state->settings_state == 2) { //units
        movement_set_use_imperial_units(!movement_use_imperial_units());
    } else if (state->settings_state >= 3 && state->settings_state <= 8) { //coefficient
        //set coefficient, increasing or decreasing one digit at a time, with wrap-around
        int coeff = (int)(state->coefficient * 100000 + 0.5); // 0.0013240584 -> 000132
        int step = 1;
        for (int i = 0; i < 8 - state->settings_state; i++) step *= 10;
        coeff += ((coeff / step) % 10 == 9 ? -9 * step : step);
        state->coefficient = ((float)coeff) / 100000;
    } else if (state->settings_state == 9) { //start coefficient calculation
        state->start_coefficient_calculation = !state->start_coefficient_calculation;
    }
}

// ---------------------------
// Basic logic
// ---------------------------

/// @brief (re)start temperature logging or coefficient calculation
static void temperature_estimation_face_start_logging(temperature_estimation_state_t *state, bool coefficient_calculation) {
    watch_clear_indicator(WATCH_INDICATOR_LAP);
    state->stable_seconds = -1;
    if (coefficient_calculation) {
        temperature_estimation_face_init_rolling_buffer(&state->buffer, TEMPERATURE_ESTIMATION_BUFFER_SIZE_MAX);
        state->show_real_temperature = false;
        state->mode = temperature_estimation_coefficient;
    } else {
        temperature_estimation_face_init_rolling_buffer(&state->buffer, state->buffer_size);
        state->ema = -999;
        state->ema_error = -999;
        state->mode = temperature_estimation_running;
    }
    temperature_estimation_face_update_display_top_left(state);
    temperature_estimation_face_update_display(state, -999); 
}

// ---------------------------
// Standard watch face methods
// ---------------------------

void temperature_estimation_face_setup(uint8_t watch_face_index, void ** context_ptr) {
    (void) watch_face_index;

    if (*context_ptr == NULL) {
        *context_ptr = malloc(sizeof(temperature_estimation_state_t));
        memset(*context_ptr, 0, sizeof(temperature_estimation_state_t));

        temperature_estimation_state_t *state = (temperature_estimation_state_t *)*context_ptr;       
        state->buffer.data = malloc(TEMPERATURE_ESTIMATION_BUFFER_SIZE_MAX * sizeof(float));
        
        state->coefficient = TEMPERATURE_ESTIMATION_DEFAULT_COEFFICIENT;
        state->buffer_size = TEMPERATURE_ESTIMATION_DEFAULT_BUFFER_SIZE;
        state->average_count = TEMPERATURE_ESTIMATION_DEFAULT_AVERAGE_COUNT;
        state->show_real_temperature = true;
    }
}

void temperature_estimation_face_activate(void *context) {
    movement_request_tick_frequency(1);
}

bool temperature_estimation_face_loop(movement_event_t event, void *context) {
    temperature_estimation_state_t *state = (temperature_estimation_state_t *)context;

    switch (event.event_type) {
        case EVENT_ACTIVATE: 
            temperature_estimation_face_start_logging(state, false);
            break;
        case EVENT_TICK:
            switch (state->mode) {
                case temperature_estimation_waiting:
                    break;
                case temperature_estimation_setting: 
                    if (state->quick_ticks_running) {
                        temperature_estimation_face_advance_settings(state);
                    }
                    temperature_estimation_face_display_settings(state, event.subsecond);
                    break;
                case temperature_estimation_running:
                    if(watch_rtc_get_date_time().unit.second % 2) watch_clear_indicator(WATCH_INDICATOR_SIGNAL);
                    else watch_set_indicator(WATCH_INDICATOR_SIGNAL);       

                    temperature_estimation_face_add_to_rolling_buffer(&state->buffer, movement_get_temperature()); 
                    temperature_estimation_face_calculate_ema(state);
                    temperature_estimation_face_update_display(state, state->show_real_temperature || state->ema == -999 ? state->buffer.data[state->buffer.head_index] : state->ema);
                    
                    if (state->ema_error != -999 && state->ema_error < 0.35f) { //stable estimate
                        // show LAP once after the stable interval
                        if (state->stable_seconds <= TEMPERATURE_ESTIMATION_STABLE_SECONDS) state->stable_seconds++;
                        if (state->stable_seconds == TEMPERATURE_ESTIMATION_STABLE_SECONDS) watch_set_indicator(WATCH_INDICATOR_LAP);
                    } else {
                        state->stable_seconds = -1;
                        watch_clear_indicator(WATCH_INDICATOR_LAP);
                    }
                    break;
                case temperature_estimation_coefficient:
                        if(watch_rtc_get_date_time().unit.second % 2) watch_set_indicator(WATCH_INDICATOR_SIGNAL);
                        else watch_clear_indicator(WATCH_INDICATOR_SIGNAL);              
                        float temperature= movement_get_temperature();

                        if (watch_rtc_get_date_time().unit.second == 0) { //once a minute
                            temperature_estimation_face_add_to_rolling_buffer(&state->buffer, temperature);
                            if (state->buffer.length == state->buffer.max) { //buffer full
                                state->mode = temperature_estimation_waiting;
                                watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, "FULL  ", " FULL ");
                                break;
                            } else if (state->buffer.length >= TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES) { //only after n minutes
                                if (temperature_estimation_face_equilibrium_reached(&state->buffer)) { //temperature is stable: stop calculation
                                    state->mode = temperature_estimation_waiting;
                                    float new_coefficient = temperature_estimation_face_calculate_coefficient_with_linear_regression(&state->buffer, TEMPERATURE_ESTIMATION_CALCULATION_EQUILIBRIUM_MINUTES, TEMPERATURE_ESTIMATION_CALCULATION_IGNORE_START_MINUTES, TEMPERATURE_ESTIMATION_CALCULATION_AMBIENT_TEMP_DELTA);
                                    //coefficient shall only have 1 integer place and 5 decimal places, otherwise we can not properly show it
                                    new_coefficient = fminf(roundf(new_coefficient * 100000.0f) / 100000.0f, 9.99999f);
                                    if (new_coefficient > 0) {
                                        state->coefficient = new_coefficient;
                                        temperature_estimation_face_display_coefficient(state->coefficient);
                                    } else { //calculation failed: keep the old coefficient
                                        watch_display_text_with_fallback(WATCH_POSITION_BOTTOM, "FAIL  ", " FAIL ");
                                    }
                                    break;
                                }
                            }
                        }
                        temperature_estimation_face_update_display(state, temperature);
                    break;
            }
            break;
        case EVENT_LIGHT_BUTTON_UP:
            if (state->mode != temperature_estimation_setting) {
                movement_illuminate_led();
            }
            break;
        case EVENT_LIGHT_BUTTON_DOWN:
            if (state->mode == temperature_estimation_setting) { // flip through settings
                state->settings_state++;
                if (!temperature_estimation_face_display_settings(state, event.subsecond)) { //last setting
                    movement_request_tick_frequency(1);
                    temperature_estimation_face_start_logging(state, state->start_coefficient_calculation);
                }
            }
            break;
        case EVENT_LIGHT_LONG_PRESS:
            switch (state->mode) {
                case temperature_estimation_coefficient:    
                    break; //no settings in coefficient, as exiting settings starts temperature_estimation_running
                case temperature_estimation_waiting: //fallthrough
                case temperature_estimation_running: //enter settings
                    state->mode = temperature_estimation_setting;
                    watch_clear_indicator(WATCH_INDICATOR_LAP);
                    state->settings_state = 0;
                    state->start_coefficient_calculation = false;
                    state->quick_ticks_running = false;
                    movement_request_tick_frequency(4); // we need to blink in settings
                    temperature_estimation_face_display_settings(state, event.subsecond);
                    break;
                case temperature_estimation_setting: //exit settings
                    movement_request_tick_frequency(1);
                    temperature_estimation_face_start_logging(state, state->start_coefficient_calculation);
                    break;
            }
            break;
        case EVENT_ALARM_BUTTON_UP: 
            switch (state->mode) {
                case temperature_estimation_waiting: // start logging
                    temperature_estimation_face_start_logging(state, false);
                    break;
                case temperature_estimation_coefficient: //toggle "show real temp" 
                    state->show_real_temperature = !state->show_real_temperature;
                    break;
                case temperature_estimation_running: //toggle "show real temp" 
                    state->show_real_temperature = !state->show_real_temperature;       
                    temperature_estimation_face_update_display_top_left(state);
                    temperature_estimation_face_update_display(state, -999);
                    break;
                case temperature_estimation_setting: 
                    break;
            }
            break;
        case EVENT_ALARM_BUTTON_DOWN: 
            switch (state->mode) {
                case temperature_estimation_setting: // advance settings
                    temperature_estimation_face_advance_settings(state); 
                    temperature_estimation_face_display_settings(state, event.subsecond);
                    break;
                default:
                    break;
            }
            break;
        case EVENT_ALARM_LONG_PRESS:
            switch (state->mode) {
                case temperature_estimation_coefficient: // stop coefficient calculation
                    temperature_estimation_face_start_logging(state, false);
                    break;
                case temperature_estimation_setting: // quick settings
                    state->quick_ticks_running = true;
                    movement_request_tick_frequency(8);
                    break;
                case temperature_estimation_running: // restart logging (clear buffer)
                    temperature_estimation_face_start_logging(state, false);
                    break;
                case temperature_estimation_waiting: 
                    break;
            }
            break;
        case EVENT_ALARM_LONG_UP:
            if (state->mode == temperature_estimation_setting && state->quick_ticks_running ) {
                state->quick_ticks_running = false;
                movement_request_tick_frequency(4); // we need to blink in settings
            }
            break;
        case EVENT_TIMEOUT:
            //no timeout
            break;
        default:
            return movement_default_loop_handler(event);
    }

    return true;
}

void temperature_estimation_face_resign(void *context) {
    (void) context;
}

