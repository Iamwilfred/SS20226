/*
 * Copyright (c) 2025 Hochschule Darmstadt
 *
 * This software is provided exclusively for the practical part of the
 * course 'Embedded Systems' at 'Darmstadt University of Applied Sciences
 * (Hochschule Darmstadt, h_da)'.
 *
 * Any use, distribution, or modification outside this context is prohibited
 * without explicit permission.
 *
 * AUTHORS: David Heiß, Manfred Pester, Jens-Peter Akelbein
 * FILE: led.c
 * CONTENTS: Source for Due Onboard LED control
 */

#include <led.h>

#include <sam.h>
#include <state.h>
#include <stdbool.h>

// BUILTIN-LED on Arduino Due Board on PIO Port B Bit 27
#define DUE_LED_BUILTIN 0x08000000

#define t1 (1 << 0)
#define t2 (1 << 1)
#define t3 (1 << 2)
#define t  (t1 | t2 | t3)
// return state of LED
static bool led_get(void)
{
    // TODO
    return (PIOB_ODSR & DUE_LED_BUILTIN) != 0;  //PIOB_ODSR aktuell zustand von Port b 
}

// turn on/off LED
static void led_set(bool led_on)
{
    // TODO
    if (led_on == true)
    {
        PIOB_SODR = DUE_LED_BUILTIN;
    }
    else
    {
        PIOB_CODR = DUE_LED_BUILTIN;
    }
}

// toogle LED
static void led_toggle(void)
{
    led_set(!led_get());
}

// LED is toggling after a number of calls
static void led_blinking(void)
{
    static unsigned int last_update = 0;
    if (value.clock.time - last_update >= 500)
    {
        led_toggle();
        last_update = value.clock.time;
    }
}

// initial config for using LED
void led_init(void)
{
    // TODO  test something
    PMC_PCER0 = (1 << 12); // PIOB aktivieren
    PIOB_PER = DUE_LED_BUILTIN;
    PIOB_OER = DUE_LED_BUILTIN;
    PIOB_SODR = DUE_LED_BUILTIN;

    // exercice 2
    PMC_PCER0 = (1 << 14); // clock für PIOD einschalten , Peripheral Clock Enable Register 0
    PIOD_PER = t;     // damit PIOD die t kontrolliert
    PIOD_ODR = t;     //  Input modus aktivieren 
}

// loop for LED control - blinking when EDA code is running
void led_loop(void)
{

    uint32_t temp = PIOD_PDSR;

    if (( temp & t1) == 0)
    {
        state.led = LED_STATE_ON;
    }
    else if ( (temp & t2) == 0)
    {
        state.led = LED_STATE_OFF;
    }
    else if ( (temp & t3) == 0)
    {
        state.led = LED_STATE_BLINKING;
    }
    switch (state.led)
    {
    case LED_STATE_OFF:
        led_set(false);
        break;
    case LED_STATE_ON:
        led_set(true);
        break;
    case LED_STATE_BLINKING:
        led_blinking();
        break;
    case LED_STATE_INVALID:
        __builtin_unreachable();
    }
    value.led = led_get();
}
   