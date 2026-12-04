/*
  IniK-Box - Zwei Taster, drei Seiten
  Informatik im Kontext, WiSe 26/27 - Uebungszettel 07, Aufgabe 1

  Nach Maik Rohlfs, Aufgabenzettel 3.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 4      schwarzer Taster - weiter
  GPIO 5      roter Taster     - zurueck zur ersten Seite

  Haengen die Taster bei deiner Box an anderen Pins, passe die beiden
  Konstanten unten an.

  Achtung: Die Funktion zeigeWert(int i) fehlt noch. Ohne sie laesst sich
  der Sketch nicht uebersetzen. Sie ist Teil der Aufgabe.
*/

const int TASTER_SCHWARZ = 4;   // weiter
const int TASTER_ROT     = 5;   // zurueck

int menuIndex   = 0;
int letzterIndex = -1;



void setup() {
  Serial.begin(115200);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 3;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeWert(menuIndex);
    letzterIndex = menuIndex;
  }
}

void zeigeWert(int i) {
  Serial.println(i);
}
