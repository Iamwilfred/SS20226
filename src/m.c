#include "matrix.h"
#include <cm3.h>
#include <sam.h>
#include <state.h>
#include <stdbool.h>

// Array mit 17 Bytes: Index 0 ist die RAM-Startadresse (0x00) des HT16K33, Index 1-16 sind die LED-Zustände
static unsigned char buffer[17] = {0};

static bool matrix_ready()
{
    // Ist der TWI Bus bereit für eine neue Übertragung?
    if ((TWI1_SR & TWI1_SR_TXRDY) && (TWI1_SR & TWI1_SR_TXCOMP)) {
        return true;
    }
    return false;
}

static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    if (n == 0) return false;

    // Warten, falls der Bus noch von einer vorherigen Operation belegt ist
    while (!(TWI1_SR & TWI1_SR_TXCOMP));

    for (unsigned int i = 0; i < n; i++) {
        // SAM3X HARDWARE REGEL: Das STOP-Bit muss im CR (Control Register) 
        // gesetzt werden, BEVOR das letzte Byte ins THR geschrieben wird!
        if (i == (n - 1)) {
            TWI1_CR = TWI1_CR_STOP;
        }

        // Byte in das Übertragungsregister schieben
        TWI1_THR = buf[i];

        // Warten, bis das Byte auf den I2C-Bus getaktet wurde (TXRDY)
        while (!(TWI1_SR & TWI1_SR_TXRDY)) {
            // Fehlerüberprüfung: NACK (Gerät meldet sich nicht) oder Arbitration Lost
            if (TWI1_SR & (TWI1_SR_NACK | TWI1_SR_ARBLST)) {
                return false;
            }
        }
    }

    // Warten, bis die gesamte Übertragung inkl. STOP-Bedingung auf dem Bus fertig ist
    while (!(TWI1_SR & TWI1_SR_TXCOMP));

    return true;
}

static bool matrix_distance(int dist)
{
    // 1. Buffer bereinigen. WICHTIG: i startet bei 1! buffer[0] muss 0x00 bleiben (Speicheradresse)
    for (unsigned int i = 1; i < sizeof(buffer); i++) {
        buffer[i] = 0x00;
    }

    // 2. Negative Werte abfangen
    if (dist < 0) {
        dist = 0;
    }

    // 3. Balkendiagramm auf Basis von "dist" berechnen
    // Max 8 Reihen können leuchten. Die Skalierung hängt von deiner Einheit ab.
    // Hier als Beispiel: 1 Reihe = 1 Einheit.
    int rows_to_light = dist;
    if (rows_to_light > 8) {
        rows_to_light = 8;
    }

    // Die HT16K33 speichert die 8 Reihen in jedem zweiten Byte (Index 1, 3, 5 ... 15)
    for (int i = 0; i < rows_to_light; i++) {
        buffer[1 + i * 2] = 0xFF; // 0xFF schaltet alle 8 LEDs dieser speziellen Reihe ein
    }

    // 17 Bytes an den Treiber senden (1 Byte Startadresse 0x00 + 16 Bytes Bilddaten)
    return matrix_write(buffer, sizeof(buffer));
}

void matrix_init(void)
{
    // 1. PMC-Takt für TWI1 einschalten (ID = 23)
    PMC_PCER0 = 1 << TWI1_ID;

    // 2. Pins PB12/PB13 von PIO auf TWI1-Funktion umschalten
    PIOB_PDR = (1 << 12 | 1 << 13);           // Pin Disable (von GPIO entkoppeln)
    PIOB_ABSR &= ~((1 << 12 | 1 << 13));      // Peripheral A wählen (I2C)

    // 3. TWI1 Software-Reset
    TWI1_CR = TWI1_CR_SWRST;

    // 4. Slave deaktivieren, Master aktivieren
    TWI1_CR = TWI1_CR_SVDIS | TWI1_CR_MSEN;
    
    // 5. Slave-Adresse setzen (0x70 für HT16K33). Keine internen Adress-Bytes (IADRSZ_NONE)
    // Das erste Byte im Datenstrom ist für diesen Chip bereits die RAM-Adresse.
    TWI1_MMR = TWI1_MMR_DADR(0x70) | TWI1_MMR_IADRSZ_NONE;

    // 6. Clock Waveform Generator: 100 kHz (MCK=84MHz, CKDIV=1, CHDIV=CLDIV=208)
    TWI1_CWGR = TWI1_CWGR_CKDIV(1) | TWI1_CWGR_CHDIV(208) | TWI1_CWGR_CLDIV(208);

    // 7. HT16K33A Initialisierungssequenz senden
    unsigned char init_sequence[] = {
        0x21, // System Clock Enable
        0xA0, // Row Output Pin Set
        0xE0, // Dimming Set
        0x81, // Blinking Set / Display On
    };

    // Befehle einzeln senden
    for (unsigned int i = 0; i < sizeof(init_sequence); i++) {
        while (!matrix_write(&init_sequence[i], 1));
    }

    // 8. Kompletten Buffer (Bildspeicher) löschen und anzeigen
    while (!matrix_write(buffer, sizeof(buffer)));
}

void matrix_loop(void)
{
    if (!state.sonic) {
        // Alle Bilddaten löschen (buffer[0] bleibt weiterhin unangetastet auf 0x00)
        for (unsigned int i = 1; i < sizeof(buffer); i++) {
            buffer[i] = 0x00;
        }
        
        // Beispiel-Muster anzeigen (z.B. ein einfaches Fadenkreuz in der Mitte)
        // Row 3 und 4 ansteuern
        buffer[7] = 0x18; 
        buffer[9] = 0x18; 
        
        matrix_write(buffer, sizeof(buffer));
    } else {
        // Abstand minus Ziellänge an die Matrix übergeben
        matrix_distance(value.sonic.distance - value.goal);
    }
}