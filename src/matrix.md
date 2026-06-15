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
 * FILE: matrix.c
 * CONTENTS: implementation for all functions driving I2C LED matrix
 */

#include "matrix.h"

#include <cm3.h>
#include <sam.h>
#include <state.h>
#include <stdbool.h>

static unsigned char buffer[] = {[0 ... 16] = 0};

// Nummer des Laborrechners auf der Matrix anzeigen
#define MATRIX_LAB_NUMBER 5U //Testbeispiel

static bool matrix_ready()
{
    // Bitweise Abfrage mit & 
    if ((TWI1_SR & TWI1_SR_TXRDY) && (TWI1_SR & TWI1_SR_TXCOMP)) {
        return true;
    }
    return false;
}

static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    if (n == 0) {
        return true;
    }

    // Prüfe, ob Hardware bereit ist
    if (!matrix_ready()) {
        return false;
    }

    // Sende Bytes nacheinander
    for (unsigned int i = 0; i < n; i++) {
        unsigned int status;

        // Warte bis THR leer (TXRDY gesetzt)
        do {
            status = TWI1_SR;
            // Fehlerbehandlung: NACK oder Arbitrationsverlust?
            if (status & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
                TWI1_CR = TWI1_CR_STOP;
                return false;
            }
        } while (!(status & TWI1_SR_TXRDY));

        // Byte schreiben (triggert automatisch START + Adresse beim 1. Byte)
        TWI1_THR = TWI1_THR_TXDATA(buf[i]);
    }

    // Nach letztem Byte: STOP-Bedingung
    TWI1_CR = TWI1_CR_STOP;

    // Warte auf Übertragungsabschluss (TXCOMP)
    do {
        status = TWI1_SR;
        if (status & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
            return false;
        }
    } while (!(status & TWI1_SR_TXCOMP));

    return true;
}

static bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;

    /*
     * Beispiel
     * Nur jeder zweiter Eintrag wird auf der Matrix angezeigt.
     * Der Kontroller ist für zwei Matrizen ausgelegt.
     */
    for (unsigned int i = 0; i < 8; i++)
    {
        buffer[1 + i * 2] |= 1 << i;
    }

    // TODO

    matrix_write(buffer, sizeof(buffer));
    return true;
}

static bool matrix_display_number(unsigned int number)
{   // Buffer mit Nullen füllen für die Initialisierung der Matrix
    for (unsigned int i = 0; i < sizeof(buffer); i++)
    {
        buffer[i] = 0;
    }
   // Binärdarstellung der Zahl auf der Matrix anzeigen
    for (unsigned int row = 0; row < 8; row++)
    {
        if (number & (1U << row))
        {
            buffer[1 + row * 2] = 0xFF;
        }
    }

    return matrix_write(buffer, sizeof(buffer));
}

void matrix_init(void)
{
    // 1. PMC-Takt für TWI1 einschalten (ID = 23)
    PMC_PCER0 = 1 << TWI1_ID;

    // 2. Pins PB12/PB13 von PIO auf TWI1-Funktion umschalten
    PIOB_PDR = (1 << 12 | 1 << 13);           // Pin Disable (von PIO weg)
    PIOB_ABSR &= ~((1 << 12 | 1 << 13));      // Peripheral A wählen (I²C)

    // 3. TWI1 Software-Reset
    TWI1_CR = TWI1_CR_SWRST;

    // 4. Slave deaktivieren, Master aktivieren
    TWI1_CR = TWI1_CR_SVDIS | TWI1_CTWI1_MMR = TWI1_MMR_DADR(0x70) | TWI1_MMR_IADRSZ_NONE;

This means:

Talk to the LED matrix at address 0x70, and do not use an internal address.R_MSEN;

    // 5. Master Mode Register: Slave-Adresse 0x70, keine interne Adresse
    TWI1_MMR = TWI1_MMR_DADR(0x70) | TWI1_MMR_IADRSZ_NONE;

    // 6. Clock Waveform Generator: 100 kHz (MCK=84MHz, CKDIV=1, CHDIV=CLDIV=208)
    TWI1_CWGR = TWI1_CWGR_CKDIV(1) | TWI1_CWGR_CHDIV(208) | TWI1_CWGR_CLDIV(208);

    // 7. HT16K33A Initialisierungssequenz senden
    unsigned char init_sequence[] = {
        0x21, // System Clock Enable
        0xA0, // Row Output Pin Set
        0xE0, // Dimming Set
        0x81, // Blinking Set
    };

    for (unsigned int i = 0; i < sizeof(init_sequence); i++)
        while (!matrix_write(init_sequence + i, 1));

    // 8. Buffer mit Nullen initialisieren und senden
    while (!matrix_write(buffer, sizeof(buffer)));
}

// Aufgabe 4: Anzeige der Entfernung zum Ziel auf der Matrix oder alternativ die Labornummer
void matrix_loop(void)
{
    // wenn SonicState ON, dann Entfernung zum Ziel anzeigen
    if (state.sonic == SONIC_STATE_ON)
    {
        matrix_distance(value.sonic.distance - value.goal);
    }
    else
    {
        matrix_display_number(MATRIX_LAB_NUMBER);  
    }





..................................................................................................................................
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
 * FILE: matrix.c
 * CONTENTS: implementation for all functions driving I2C LED matrix
 */

#include "matrix.h"

#include <cm3.h>
#include <sam.h>
#include <state.h>
#include <stdbool.h>

static unsigned char buffer[] = {[0 ... 16] = 0};

static bool matrix_ready()
{
    return (TWI1_SR & TWI1_SR_TXCOMP);// prüft ob die transmission completed ist
}

static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    if(!(matrix_ready()) || !buf || n==0){
        return false;
    }

    //TWI1_PTCR = TWI1_PTCR_TXTDIS ; //transfert disable
  /*
    for (unsigned int i = 0; i<n; i++){
        while(!(TWI1_SR & TWI1_SR_TXRDY)){} //warten bis bereit für das nächste bit
        TWI1_THR = buf[i];

    }

    TWI1_CR = TWI1_CR_STOP;

   // while(!(TWI1_SR & TWI1_SR_TXCOMP)){}

    return true;
 */

    
    //TWI1_MMR = TWI1_MMR_IADRSZ_NONE | TWI1_MMR_DADR(0x70);
    TWI1_TPR = (uint32_t)buf;
    TWI1_TCR = n;
    TWI1_PTCR = TWI1_PTCR_TXTEN; // transfert enable
    TWI1_CR = TWI1_CR_START | TWI1_CR_STOP ;
    while(!(TWI1_SR & TWI1_SR_TXCOMP)){};
    //TWI1_CR = TWI1_CR_STOP;
    return true;
    
}

static bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;

    for(unsigned int i=0; i<sizeof(buffer); i++){
        buffer[i] = 0x00;
    }
    /*
     * Beispiel
     * Nur jeder zweiter Eintrag wird auf der Matrix angezeigt.
     * Der Kontroller ist für zwei Matrizen ausgelegt.
     */
    for (unsigned int i = 0; i < 8; i++)
    {
        buffer[1 + i * 2] |= 1 << i;
    }

    // TODO

    return matrix_write(buffer, sizeof(buffer));
}

void matrix_init(void)
{
    
    PMC_PCER0 |= PMC_PCER0_PID23; //clock für TW1 aktivieren 
    PIOB_OER = PIOB_OER_P12 | PIOB_OER_P13; //Pin als Ausgang nutzen
    PIOB_SODR = PIOB_OER_P13; //   SCL high
    PIOB_CODR = PIOB_OER_P12; // Sda low
    PIOB_PER = PIOB_OER_P12 | PIOB_OER_P13; //piob übernimmt die kontrolle
    
    TWI1_CR = TWI1_CR_SWRST; //reset// TWI1_MMR_IADRSZ_NONE : Damit nur die Geräteadresse gesetzt wird und keine interne Adresse mitgesendet wird

    //twi takt konfigurieren
    TWI1_CWGR = TWI1_CWGR_CKDIV(5) | TWI1_CWGR_CHDIV(13) | TWI1_CWGR_CLDIV(13);
    

    //reset TM1 and ativate master
    TWI1_MMR = TWI1_MMR_IADRSZ_NONE | TWI1_MMR_DADR(0x70);
    TWI1_CR = TWI1_CR_MSEN | TWI1_CR_SVDIS; //MAster enable und  Slave disable
  

     
    //pins schalten 
    PIOB_ABSR &= ~(PIOB_ABSR_P12 | PIOB_ABSR_P13);
    PIOB_PDR = (PIOB_PDR_P12 | PIOB_PDR_P13);

    unsigned char init_sequence[] = {
        0x21, // internal system clock enable
        0xA0, // row output pin set
        0xE0, // dimming set
        0x81, // blinking set
    };

    for (unsigned int i = 0; i < sizeof(init_sequence); i++)
        while (!matrix_write(init_sequence + i, 1));

    while (!matrix_write(buffer, sizeof(buffer)));
}

void matrix_loop(void)
{
    if(!state.sonic){
        for(unsigned int i=0; i<sizeof(buffer); i++){
            buffer[i] = 0x00;
        }
        //anzeige der Zahl 3
        unsigned char buf[] = {0x00, 0xF0, 0x00, 0x10, 
                                0x00, 0x10, 0x00, 0xF0, 
                                 0x00, 0x10, 0x00, 0x10, 
                                0x00, 0x10, 0x00, 0xF0};

        for(int i = 0; i<sizeof(buf); i++){
            buffer[i] = buf[i];
        }

        matrix_write(buffer, sizeof(buffer));
    }
    else {
        matrix_distance(value.sonic.distance - value.goal);
    }
}