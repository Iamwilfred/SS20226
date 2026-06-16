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
static volatile bool tx_done = true;
static volatile bool tx_stop_sent = false;

#define MATRIX_ROWS 8
#define MATRIX_COLS 8
#define TWI_TIMEOUT_LIMIT  50000

// Testzahl für spätere Distanz
#define MATRIX_TEST_DISTANCE 10


static void matrix_clear_buffer(void)
{
    for (unsigned int i = 0; i < sizeof(buffer); i++)
        buffer[i] = 0;
}

static void add_to_buffer(unsigned int x, unsigned int y)
{
    if (x >= MATRIX_COLS || y >= MATRIX_ROWS) // led an spalte x zeile y anschalten 
        return;

    buffer[1 + y * 2] |= 1 << x;   

}
static bool matrix_ready()
{
    //TWI1_SR_TXRDY;  // nachfrage ob der Sender sendebereit ist
    //TWI1_SR_TXCOMP; // überprüfen ob vorherige Übertragung beendet ist
    unsigned int status = TWI1_SR;
    if ((status & TWI1_SR_TXRDY) && (status & TWI1_SR_TXCOMP)) {    
        return true;
    }
    
    return false;
}
static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    if (n == 0) {
        return true;
    }

    unsigned int timeout;

    // 1. Attendre que le périphérique soit totalement libre (TXCOMP) et prêt (TXRDY)
    timeout = 0;
    while (!matrix_ready()) {
        timeout++;
        if (timeout > TWI_TIMEOUT_LIMIT) {
            return false;
        }
    }

    // 2. Envoi des octets nacheinander
    for (unsigned int i = 0; i < n; i++) {
        
        // Attendre que le registre de données (THR) soit vide
        timeout = 0;
        while (!(TWI1_SR & TWI1_SR_TXRDY)) {
            if (TWI1_SR & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
                TWI1_CR = TWI1_CR_STOP;
                return false;
            }
            timeout++;
            if (timeout > TWI_TIMEOUT_LIMIT) {
                return false;
            }
        }

        // Écrire le byte. Note: Le 1er octet déclenche automatiquement le START + Adresse Esclave
        TWI1_THR = TWI1_THR_TXDATA(buf[i]);
    }

    // 3. Envoyer la condition de STOP
    // Sur le SAM3X, le STOP doit être programmé *pendant* que le dernier octet est envoyé.
    TWI1_CR = TWI1_CR_STOP;

    // 4. Attendre la fin complète de la transmission sur le bus I2C (TXCOMP)
  unsigned int status;
timeout = 0;

while (1) {
    // 1. On lit le registre de statut UNE SEULE fois par tour
    status = TWI1_SR;

    // 2. On vérifie immédiatement s'il y a une erreur (NACK ou Perte d'arbitrage)
    if (status & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
        return false;
    }

    // 3. On vérifie si la transmission est enfin terminée
    if (status & TWI1_SR_TXCOMP) {
        break; // Succès ! On sort de la boucle
    }

    // 4. Gestion du timeout de sécurité
    timeout++;
    if (timeout > TWI_TIMEOUT_LIMIT) {
        return false; // Erreur de temps dépassé
    }
}
    return true;
}

// static bool matrix_write(const unsigned char *buf, unsigned int n)
// {
//     if (n == 0) {
//         return true;
//     }

// //      
//     for (unsigned int i = 0; i < 100; i++) {
//       if (matrix_ready()) {
//           break;
//       }

//       if (i == 99) {
//           return false;
//       }
//    }

//     // Sende Bytes nacheinander
//     for (unsigned int i = 0; i < n; i++) {
        

//         // Warte bis THR (transmit holding register) leer (TXRDY gesetzt)
//         do {
//             // Fehlerbehandlung: NACK oder Arbitrationsverlust?
//             if (TWI1_SR & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
//                 TWI1_CR = TWI1_CR_STOP;
//                 return false;
//             }
//         } while (!(TWI1_SR & TWI1_SR_TXRDY));

//         // Byte schreiben (triggert automatisch START + Adresse beim 1. Byte)
//         TWI1_THR = TWI1_THR_TXDATA(buf[i]);
//     }

//     // Nach letztem Byte: STOP-Bedingung
//     TWI1_CR = TWI1_CR_STOP;

//     // // Warte auf Übertragungsabschluss (TXCOMP)                                                //  il ya un endlose schleife ici
//     // do {
//     //     if (TWI1_SR & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
//     //         return false;
//     //     }
//     // } while (!(TWI1_SR & TWI1_SR_TXCOMP));

//     unsigned int timeout = 0;

// // Warte auf Übertragungsabschluss (TXCOMP) avec protection Timeout
// do {
//     // 1. Gestion des erreurs matérielles directes
//     if (TWI1_SR & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
//         return false;
//     }
    
//     // 2. Gestion du Timeout (anti-boucle infinie)
//     timeout++;
//     if (timeout > TWI_TIMEOUT_LIMIT) {
//         // Optionnel : Réinitialiser le périphérique TWI si nécessaire ici
//         return false; // On quitte la boucle pour éviter le freeze
//     }
    
// } while (!(TWI1_SR & TWI1_SR_TXCOMP));

//     return true;
// }

// static bool matrix_write_dma(const unsigned char *buf, unsigned int n)
// {
//     if (n == 0) {   
//         return true;
//     }

//     if (!matrix_ready()){   
//         return false;
//     }
    
   
//     TWI1_TPR = (unsigned int)buf;  //addresse vom buffer, also den daten die gesendet werdne sollen
//     TWI1_TCR = n;   // größe vom buffer, also wie viel gesendet werden soll

//     TWI1_CR = TWI1_CR_STOP;  // sendet stop sobald übertragung fertig ist


//     return true;    
// }



static bool matrix_distance(int dist_in_mm)
{
    if (!matrix_ready())    
        return false;

    int dist = dist_in_mm /10; // umrechnung in cm  OU BIEN DIVISER PAR 100


    if (dist > 64){ // wenn zu groß

        buffer[0] = 0x83; // blinking sequenz vom matrix.pdf seite 23
        matrix_write(buffer, 1); // write damit garantiert gesendet 
        matrix_clear_buffer();

        for (unsigned int i = 0; i < 8; i++) // X zeichnen 
         {
           buffer[1 + i * 2] |= 1 << i;
           buffer[1 + i * 2] |= 0x80 >> i;
        } 

        matrix_write(buffer, sizeof(buffer));
        return true;
    }

    if (dist < 0){ // wenn außerhalb vom Wertebereich 

        buffer[0] = 0x83; // blinking sequenz vom matrix.pdf seite 23 avec cli
        matrix_write(buffer, 1); // write damit garantiert gesendet 
        matrix_clear_buffer();

        dist = -dist;

        for (unsigned int index = 0; index < dist; index++)
        {
        unsigned int x = index % MATRIX_COLS;
        unsigned int y = index / MATRIX_COLS;
        add_to_buffer(x, y); 
    }


    matrix_write(buffer, sizeof(buffer));
        return true;
    }

    matrix_clear_buffer();

    buffer[0] = 0x81; // blinking sequenz vom matrix.pdf seite 23 sans cli
        matrix_write(buffer, 1); // write damit garantiert gesendet 
        matrix_clear_buffer();

    for (unsigned int index = 0; index < dist; index++)
    {
        unsigned int x = index % MATRIX_COLS;
        unsigned int y = index / MATRIX_COLS;
        add_to_buffer(x, y); 
    }


    matrix_write(buffer, sizeof(buffer));  // or mit dma
    return true;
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
    TWI1_CR = TWI1_CR_SVDIS | TWI1_CR_MSEN;

    // 5. Master Mode Register: Slave-Adresse 0x70, keine interne Adresse
    TWI1_MMR = TWI1_MMR_DADR(0x70) | TWI1_MMR_IADRSZ_NONE;

    // 6. Clock Waveform Generator: 100 kHz (MCK=84MHz, CKDIV=1, CHDIV=CLDIV=208)
    TWI1_CWGR = TWI1_CWGR_CKDIV(1) | TWI1_CWGR_CHDIV(208) | TWI1_CWGR_CLDIV(208);

    // // 6.1 für DMA

    // // DMA/PDC Vorbereiten
    // // PDC: helfer für DMA
    // // DMA/PDC für RX und TX deaktivieren, damit wir die Register sicher beschreiben können
    // TWI1_PTCR = TWI1_PTCR_RXTDIS | TWI1_PTCR_TXTDIS;   

    // // adresse und größe einmal auf 0 setzten
    // TWI1_TPR = 0;  
    // TWI1_TCR = 0;   

    // // Enable PDC transmit
    // TWI1_PTCR = TWI1_PTCR_TXTEN;


    // 7. HT16K33A Initialisierungssequenz senden
    unsigned char init_sequence[] = {
        0x21, // System Clock Enable
        0xA0, // Row Output Pin Set
        0xEF, // Dimming Set
        0x81, // Blinking Set
    };

    for (unsigned int i = 0; i < sizeof(init_sequence); i++)
        while (!matrix_write(init_sequence + i, 1));

    // 8. Buffer mit Nullen initialisieren und senden
    while (!matrix_write(buffer, sizeof(buffer)));
}

void matrix_loop(void)
{

    
    // matrix_display_number(MATRIX_LAB_NUMBER);
      //  matrix_distance(MATRIX_TEST_DISTANCE);

     if(!state.sonic){ // SONIC_STATE_OFF

        buffer[0] = 0x81;
        matrix_write(buffer, 1);

        matrix_clear_buffer();

        for(unsigned int i=0; i<sizeof(buffer); i++){
            buffer[i] = 0x00;
        }
        //anzeige der Zahl 1
        unsigned char buf[] = {0x00, 0x0F,    // toute la premiere ligne est eteinte  // 1er octet a ff rien ne s allume 
                               0x00, 0xFF, 
                               0x00,  0xFF, 
                               0x00,  0xFF, 
                               0x00,  0xFF, 
                               0x00,  0xFF, 
                               0x00,  0xFF, 
                               0x00, 0xFF};





                            //            unsigned char buf[] = {0x00, 0x20,
                            //    0x00, 0x60, 
                            //    0x00, 0x20, 
                            //    0x00, 0x20, 
                            //    0x00, 0x20, 
                            //    0x00, 0x20, 
                            //    0x00, 0x20, 
                            //    0x00, 0x70};

                               
        for(int i = 0; i<sizeof(buf); i++){
            buffer[i] = buf[i];
        }

        matrix_write(buffer, sizeof(buffer));

    // 0x00, 0x30,
    // 0x00, 0x30,
    // 0x00, 0x30,
    // 0x00, 0x30,
    // 0x00, 0xF0,
    // 0x00, 0x10,
    // 0x00, 0x10,
    // 0x00, 0x10
    //zahl 3


    }
    else {
      //matrix_distance(value.sonic.distance);
       matrix_distance(value.sonic.distance - value.goal);
      //matrix_distance((MATRIX_TEST_DISTANCE  * 100));
    }
}

