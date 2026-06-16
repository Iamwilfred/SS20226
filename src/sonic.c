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

#define TIOB7 PIOC_PER_P29
#define TIOA8 PIOD_PER_P7       //1 << 7)

// Measurements restarted with this frequency of trigger pulse
#define TRIGGER_FREQUENCY 10
#define MEASUREMENT_CYCLE_MS 60 // 60 milisekunden


// Sonic speed is about 343 m/s at 20 degrees Celsius
#define SONIC_SPEED 343

static inline void trigger_enable(void)
{
    PIOC_PDR = PIOC_PDR_P29; // weil control entw durch gpio oder peripherique timer , twi ...donc lache pour que timer prene
}

static inline void trigger_disable(void)
{
    PIOC_PER = PIOC_PER_P29;
}

static void trigger_init(void)
{
    

    PIOC_PER = TIOB7;   // PIO aktivieren für sonic trigger  oder PIOC_PER = (1 << 29);
    PIOC_OER = TIOB7;   
    PIOC_CODR = TIOB7;  
    PIOC_ABSR |= TIOB7; // AB select   PIOC_ABSR = PIOC_ABSR | (1 << 29); 0 cest A et 1 cest B 

    // timer initialisieren

    PMC_PCER1 = PMC_PCER1_PID34; 

    TC2_CCR1 = TC2_CCR1_CLKDIS;               // disable für definierten zustand
    TC2_CMR1 = TC2_CMR1_TCCLKS_TIMER_CLOCK1 | 
               TC2_CMR1_WAVE |
               TC2_CMR1_WAVSEL_UP_RC | // Signal auf 1 wenn RC erreicht ist füer nächste Mesung nach 60 ms (CPCTRG in doku)
               TC2_CMR1_BSWTRG_SET |   // reagieren auf vergleich mit RB
               TC2_CMR1_EEVT_XC0 |     // als externes Signal schalten (output)
               TC2_CMR1_BCPB_CLEAR |   //(doku S. 885)
               TC2_CMR1_BCPC_SET;

    TC2_RB1 = MCK2 / 1000000 * TRIGGER_FREQUENCY; // 10 Mikrosekunden
    TC2_RC1 = MCK2 / 1000 * MEASUREMENT_CYCLE_MS; // 60 Millisekunden

    TC2_CCR1 = TC2_CCR1_CLKEN | TC2_CCR1_SWTRG; // Timer starten

    // evtl. interrups enablen (NVIC...)

    // dem timer hoheit über portpin geben
    PIOC_PDR = TIOB7;
}

static void echo_init(void)
{
    

    // timer capture
    PIOD_PER = TIOA8;   // PIO aktivieren
    PIOD_ODR = TIOA8;   // als Eingang schalten
    PIOD_ABSR |= TIOA8; // AB select b select

    // timer initialisieren
    PMC_PCER1 = PMC_PCER1_PID35; 

    TC2_CCR2 = TC2_CCR2_CLKDIS; // disable für definierten zustand
    TC2_CMR2 = TC2_CMR2_TCCLKS_TIMER_CLOCK1 |
               TC2_CMR2_ABETRG | // TIOA als extrernen trigger
               TC2_CMR2_LDRA_RISING|
                TC2_CMR2_LDRB_FALLING;  
    TC2_CCR2 = TC2_CCR2_CLKEN | TC2_CCR2_SWTRG;
    // später statusregister in echo loop lesen, noch später als interrupt


    // interrupts enablen 
    
    // NVIC->ISER[1] |= 1 << (TC8_ID % 32) ; // set enable register
    // TC2_IER2 = TC2_IER2_LDRAS; // LDRAS RA Loading Status s. 892

    // // pio interrupt
    // NVIC->ISER[0] |= 1 << PIOD_ID; // interrupt set enable register
    // PIOD_IER = TIOA8;
    // PIOD_LSR = TIOA8;
    // PIOD_FELLSR = TIOA8;

    // dem timer hoheit über portpin geben, nicht weil pio ihn startet
    // PIOD_PDR = TIOA8;

    //pour tester avec interupt faut commenter echo_loop et enlever le rb_rising et le clken dans echo init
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
   
   //lbrbs est ce que le registre b vient d etre charger par le timer 

    if (TC2_SR2 & TC2_SR2_LDRBS)  {    // on pourait aussi ajouter le sonic state off comme dans trigger loop
        unsigned long rb = TC2_RB2;
        unsigned long ra = TC2_RA2;

        unsigned long tics = rb - ra;
        double duration = (double)tics / (double)MCK2;   // c etait 32
        float distance_cm = (duration * (double)SONIC_SPEED / 2.0) * 100.0;
        value.sonic.distance = distance_cm;
        value.sonic.new = true;    //nouveau mesurage de distance mesurer
    }
}
// void TC8_Handler(void){

//     // Status auslesen um register zu clearn
//     volatile unsigned int status =  TC2_SR2;  
//     volatile unsigned int loading_status =  TC2_SR2_LDRAS;

//     // wenn RA loading true, distance berechnen und wert aktualisieren
//      if (status & loading_status)  { //  if (TC2_SR2 & TC2_SR2_LDRAS) 
//         unsigned long ra = TC2_RA2;
//         double duration = (double)ra / (double)MCK2; // sekunden

//         value.sonic.distance = (unsigned int)(duration * SONIC_SPEED * 100 * 100 / 2); // von meter in mm
//         value.sonic.new = true;
        
//         TC2_CCR2 = TC2_CCR2_CLKDIS; 
//         PIOD_PER = TIOA8;
    
//     }
// }

// void PIOD_Handler(void){  // demare le timer en mode interrupt 
// // PIOD_ISR; // quel pin a declencle un interupt

//     if (PIOD_ISR & TIOA8){
//      PIOD_PDR = TIOA8;
//      TC2_CCR2 = TC2_CCR2_CLKEN | TC2_CCR2_SWTRG; // Timer starten tc2_ccr1_swtrg?
//     }
    
// }

void sonic_loop(void)
{
    trigger_loop();
    echo_loop();

    //Aufgabe 4 

    // if (state.sonic == SONIC_STATE_ON && value.sonic.new == true)
    // {
    //     value.sonic.new = false;           // mesure consommée
    //     unsigned int dist = value.sonic.distance; // distance en mm

    //     // afficher sur LED Matrix
    //     // (adapter selon l'API de votre LED Matrix)
    //     led_matrix_show_distance(dist);
    // }
}

// 1 Bug possible : MCK2 vs MCK32 — à vérifier ligne 22 et 42
// 2 Le PIOD_Handler démarre le timer sur front montant du signal echo, mais LDRA_FALLING capture le
//  front descendant → logique correcte, mais le CLKDIS à
//   la fin du Handler puis PIOD_PER = TIOA8 remet le contrôle 
//  au PIO → le timer ne pourra pas capturer le prochain cycle sans redémarrage explicite