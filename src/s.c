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
 * FILE: sonic.h
 * CONTENTS: declaration of sonic driver using ultrasonic sensor HC-SR04
 */

#include <sonic.h>

#include <constants.h>
#include <sam.h>
#include <state.h>

// Measurements restarted with this frequency of trigger pulse
#define TRIGGER_FREQUENCY 10

// Sonic speed is about 343 m/s at 20 degrees Celsius
#define SONIC_SPEED 343

static inline void trigger_enable(void)
{
    PIOC_PDR = PIOC_PDR_P29;
}

static inline void trigger_disable(void)
{
    PIOC_PER = PIOC_PER_P29;
}

static void trigger_init(void)
{
    // 1. Strom/Takt für den Timer einschalten
    // Laut Datenblatt hat TC7 die Peripherie-ID 34. Diese liegt im PMC_PCER1.
    PMC_PCER1 = PMC_PCER1_PID34;

    // 2. Den Pin PC29 mit dem internen Timer verbinden (Multiplexing)
    PIOC_PDR = PIOC_PDR_P29;       // GPIO-Funktion (PIO) abschalten...
    PIOC_ABSR |= PIOC_ABSR_P29;    // ...und auf Peripheral B umschalten

    // 3. Timer im Waveform Mode konfigurieren
    // - TCCLKS_TIMER_CLOCK1 = Takt von 42 MHz (MCK / 2)
    // - WAVE = Waveform Mode aktivieren
    // - WAVSEL_UP_RC = Zähle hoch bis zum Wert in Register RC, dann Reset
    // - BCPC_SET = Setze den TIOB-Pin auf HIGH, wenn RC erreicht wird (Neustart)
    // - BCPB_CLEAR = Setze den TIOB-Pin auf LOW, wenn RB erreicht wird
    TC2_CMR1 = TC2_CMR1_TCCLKS_TIMER_CLOCK1 | 
               TC2_CMR1_WAVE | 
               TC2_CMR1_WAVSEL_UP_RC | 
               TC2_CMR1_BCPC_SET | 
               TC2_CMR1_BCPB_CLEAR;

    // 4. Zeiten berechnen und in die Register schreiben
    // Takt ist 42 MHz (42.000.000 Ticks pro Sekunde).
    // Wir wollen 10 Messungen pro Sekunde (TRIGGER_FREQUENCY = 10).
    // 42.000.000 / 10 = 4.200.000 Ticks
    TC2_RC1 = 42000000 / TRIGGER_FREQUENCY; 
    
    // Der Puls muss genau 10 Mikrosekunden (10us) lang sein.
    // 10us * 42 MHz = 420 Ticks.
    TC2_RB1 = 420;

    // 5. Timer aktivieren (Clock Enable) und starten (Software Trigger)
    TC2_CCR1 = TC2_CCR1_CLKEN | TC2_CCR1_SWTRG;
}

static void echo_init(void)
{
    // 1. Strom/Takt für den Timer einschalten
    // TC8 hat die Peripherie-ID 35. Liegt ebenfalls im PMC_PCER1.
    PMC_PCER1 = PMC_PCER1_PID35;

    // 2. Den Pin PD7 mit dem internen Timer verbinden (Multiplexing)
    PIOD_PDR = PIOD_PDR_P7;        // GPIO-Funktion (PIO) abschalten...
    PIOD_ABSR |= PIOD_ABSR_P7;     // ...und auf Peripheral B umschalten

    // 3. Timer im Capture Mode konfigurieren
    // - TCCLKS_TIMER_CLOCK1 = Takt von 42 MHz (MCK / 2)
    // - Das WAVE-Bit wird NICHT gesetzt, dadurch sind wir automatisch im Capture Mode!
    // - LDRA_RISING = Wenn das Echo ankommt (Wechsel von LOW auf HIGH), speichere Zeit in Register A
    // - LDRB_FALLING = Wenn das Echo endet (Wechsel von HIGH auf LOW), speichere Zeit in Register B
    TC2_CMR2 = TC2_CMR2_TCCLKS_TIMER_CLOCK1 | 
               TC2_CMR2_ABETRG |       // JAI AJOUTER
               TC2_CMR2_LDRA_RISING | 
               TC2_CMR2_LDRB_FALLING;

    // 4. Timer aktivieren (Clock Enable) 
    // Wir machen hier noch KEINEN Software Trigger (SWTRG), das machen wir erst in der echo_loop!
    TC2_CCR2 = TC2_CCR2_CLKEN;
}

void sonic_init(void)
{
    trigger_init();
    echo_init();
}

static void trigger_loop(void)
{
    if (state.sonic == SONIC_STATE_OFF)
        trigger_disable();
    else
        trigger_enable();
}

static void echo_loop(void)
{
     if (state.sonic == SONIC_STATE_OFF) return;
    // 1. Messung manuell starten!
    // Wir sagen dem Timer 7 (Trigger) und Timer 8 (Echo): "Zähler auf 0 setzen und los!"
    TC2_CCR1 = TC2_CCR1_SWTRG; // Löst den Trigger-Puls (10us) aus
    TC2_CCR2 = TC2_CCR2_SWTRG; // Setzt den Echo-Zähler auf 0

    // 2. Busy-Waiting (Polling)
    // Wir blockieren die CPU in dieser leeren Schleife, bis das Echo zurück ist.
    // Das Bit TC2_SR2_LDRBS wird von der Hardware auf 1 gesetzt, 
    // sobald das Echo-Signal wieder abfällt (fallende Flanke).
    unsigned int timeout = 0;
    while (!(TC2_SR2 & TC2_SR2_LDRBS)) {    // ra charger automatiquement  par le hw lors de l'initialisation
        timeout++;
    if (timeout > 100000) return;
        // CPU wartet hier (macht nichts anderes)
    }

    // 3. Zählerstände auslesen
    // RA beinhaltet den Zählerstand beim Start des Echos (steigende Flanke)
    // RB beinhaltet den Zählerstand beim Ende des Echos (fallende Flanke)
    unsigned int ra = TC2_RA2;
    unsigned int rb = TC2_RB2;
    
    // Die Dauer in "Ticks" (Takten) ist einfach die Differenz
    unsigned int ticks = rb - ra;

    // 4. Distanz berechnen (Integer-Mathematik)
    unsigned int distance_cm = (ticks * SONIC_SPEED) / 840000;  // diviser par 2 *mck2 *100 pour avoir en cm

    // 5. Wert speichern
    value.sonic.distance = distance_cm;
}

void sonic_loop(void)
{
    trigger_loop();
    echo_loop();
}