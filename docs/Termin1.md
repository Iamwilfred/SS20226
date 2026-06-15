1. Wofür stehen die einzelnen Registerabkürzungen und welchen Nutzen 
haben diese?
2. Wieso muss Peripherie im PMC aktiviert werden?
3. Welchen Unterschied gibt es zwischen der Nutzung von Busy Waiting und 
Polling?  Was sind die Vor- und Nachteile?
4. Haben Sie weitere Fragen?

1.
OER – Output Enable Register: Konfiguriert einen Pin als Ausgang.
ODR – Output Disable Register: Konfiguriert einen Pin als Eingang (deaktiviert den Ausgang).
SODR – Set Output Data Register: Setzt einen Ausgangspin auf HIGH (LED an).
CODR – Clear Output Data Register: Setzt einen Ausgangspin auf LOW (LED aus).
ODSR – Output Data Status Register: Liest den aktuellen Zustand des Ausgangs.
PDSR – Pin Data Status Register: Liest den tatsächlichen Pegel an einem Pin (wichtig für Eingänge wie Tasten).
PCERx – Peripheral Clock Enable Register: Aktiviert den Takt für einen bestimmten PIO-Controller im PMC.PUER – Pull-Up Enable Register: Aktiviert den internen Pull-Up-Widerstand an einem Eingangspin.

2. Warum muss Peripherie im PMC aktiviert werden?
Der SAM3X8E(unser mikrokontroller ) verwendet ein Taktgating-System um Energie zu sparen. Standardmäßig ist der Takt für alle Peripherieblöcke (PIO-Controller, Timer, I²C, etc.) deaktiviert. Ohne Takt funktioniert der jeweilige Block nicht — Register können zwar geschrieben werden, haben aber keine Wirkung. Über das PCERx-Register im PMC wird der Takt für den gewünschten Block explizit eingeschaltet. Das gilt auch für PIOB (LED) und PIOD (Tasten).

3. Busy Waiting vs. Polling
Busy Waiting bedeutet, dass der Prozessor in einer Schleife aktiv wartet, bis ein Ereignis eintritt — er macht in dieser Zeit nichts anderes:
cwhile (!(PIOD->PIO_PDSR & PIO_PDSR_P0)); // blockiert komplett
Vorteil: Sehr einfach zu implementieren, sofortige Reaktion. Nachteil: Der Prozessor ist vollständig blockiert, kein anderer Code kann laufen, sehr ineffizient.
Polling bedeutet, dass der Zustand eines Pins/Registers regelmäßig in der Hauptschleife abgefragt wird, aber der Code zwischendurch weiterläuft:
c// in main_loop():
if (!(PIOD->PIO_PDSR & PIO_PDSR_P0)) {
    // Taste gedrückt
}
// anderer Code läuft weiter...
Vorteil: Prozessor bleibt für andere Aufgaben verfügbar, einfacher als Interrupts. Nachteil: Ereignisse können verpasst werden wenn die Schleife zu langsam ist, Reaktionszeit abhängig von der Loop-Frequenz.
Interrupts (zur Vollständigkeit) reagieren sofort auf Ereignisse ohne aktives Warten und blockieren den Prozessor nicht — aber komplexer zu implementieren.
Für dieses Praktikum wird in der Hauptschleife Polling empfohlen, da die Loop-Frequenz hoch genug ist und die Implementierung überschaubar bleibt.