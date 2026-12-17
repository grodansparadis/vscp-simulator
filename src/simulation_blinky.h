/* ******************************************************************************
 * 	VSCP (Very Simple Control Protocol)
 * 	https://www.vscp.org
 *
 * The MIT License (MIT)
 *
 * Copyright (c) 2000-2026 Ake Hedman, Grodans Paradis AB
 * <info@grodansparadis.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * This file is part of VSCP - Very Simple Control Protocol
 * https://www.vscp.org
 *
 * ******************************************************************************
 */

/*!
  @file simulation_blinky.h
  @defgroup VSCP blinky node simulation

  The VSCP blinky node, the same node as the blinky demos for real hardware
  (for example vscp-demo-can4vscp-stm32f103-blinky): an LED that blinks, a
  button that sends events, a millisecond counter and a four row decision
  matrix. MDF: https://eurosource.se/blinky0.json

  @{
*/

#ifndef __VSCP_SIMULATION_BLINKY_H
#define __VSCP_SIMULATION_BLINKY_H

#include <stdint.h>

// Application registers (page 0)
#define BLINKY_REG_ZONE            0
#define BLINKY_REG_SUBZONE         1
#define BLINKY_REG_STATUS          2
#define BLINKY_REG_CONTROL         3
#define BLINKY_REG_INTERVAL_MSB    4
#define BLINKY_REG_INTERVAL_LSB    5
#define BLINKY_REG_COUNTER_3       6 // MSB
#define BLINKY_REG_COUNTER_0       9 // LSB
#define BLINKY_REG_BUTTON_BYTE0    10
#define BLINKY_REG_BUTTON_ZONE     11
#define BLINKY_REG_BUTTON_SUBZONE  12
#define BLINKY_REG_DM_START        0x60
#define BLINKY_DM_ROWS             4
#define BLINKY_DM_ROW_SIZE         8
#define BLINKY_DM_SIZE             (BLINKY_DM_ROWS * BLINKY_DM_ROW_SIZE)

// Status register bits
#define BLINKY_STATUS_BUTTON       0x01 // The button is pressed
#define BLINKY_STATUS_LED          0x02 // The LED is on

// Control register bits
#define BLINKY_CTRL_ENABLE_LED     0x80 // LED enabled: blinking and LED control work
#define BLINKY_CTRL_BUTTON_EVENTS  0x40 // Button enabled: it sends events
#define BLINKY_CTRL_SEND_TURNON    0x08 // Send TURN-ON on press, TURN-OFF on release
#define BLINKY_CTRL_SEND_START     0x04 // Send START when the button is pressed
#define BLINKY_CTRL_SEND_STOP      0x02 // Send STOP when the button is released
#define BLINKY_CTRL_COUNTER        0x01 // Run the millisecond counter

// Alarm bits (standard register 0x80)
#define BLINKY_ALARM_COUNTER_LIMIT 0x80 // The millisecond counter wrapped

// Defaults
#define BLINKY_DEFAULT_CONTROL     0xCE
#define BLINKY_DEFAULT_INTERVAL    500 // ms
#define BLINKY_DEFAULT_BUTTON_DATA 1

// Decision matrix actions
#define BLINKY_ACTION_NOOP         0
#define BLINKY_ACTION_SET_LED      1 // param 0 = off, 1 = on, 2 = toggle
#define BLINKY_ACTION_LED_ON       2
#define BLINKY_ACTION_LED_OFF      3
#define BLINKY_ACTION_LED_TOGGLE   4
#define BLINKY_ACTION_BLINK_START  5
#define BLINKY_ACTION_BLINK_STOP   6
#define BLINKY_ACTION_CLEAR_COUNT  7

// Stored registers are saved this long after the last change (ms)
#define BLINKY_SAVE_DELAY          1000

typedef struct simulation_blinky {
  // Stored registers
  uint8_t zone;
  uint8_t subzone;
  uint8_t control;
  uint16_t interval;      // Blink interval in ms, 0 = no blinking
  uint8_t button_byte0;   // Data byte 0 of TURN-ON
  uint8_t button_zone;    // Zone of the button events
  uint8_t button_subzone; // Subzone of the button events
  uint8_t dm[BLINKY_DM_SIZE];

  // Volatile state
  bool led;            // LED is on
  bool button;         // Button is pressed
  bool blinking;       // The LED blinks
  uint32_t counter;    // Millisecond counter
  uint32_t last_blink; // Time of the last blink toggle (ms)
  uint32_t last_tick;  // Time of the last tick (ms)
  uint32_t dirty_time; // Time stored registers last changed (ms), 0 = saved
} simulation_blinky_t;

#endif // __VSCP_SIMULATION_BLINKY_H

/** @} */
