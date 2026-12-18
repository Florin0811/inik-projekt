/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"
#include <Adafruit_NeoPixel.h>

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte - noch nicht gemessen
float druck      = 0;        // Hektopascal                  - noch nicht gemessen

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 1000;   // alle 1 Sekunden messen

//Für den Warnhinweis in 2f muss die LED benutzt werden:

const int PIN_LED  = 7;   // RGB-LED
Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);
long letztesBlinken = 0;
bool ledAn = false;

const int TASTER_SCHWARZ = 4;   // weiter
const int TASTER_ROT     = 5;   // zurueck

int menuIndex   = 0;
int letzterIndex = -1;
int menueSeiten = 4;

String nachricht = ""; //Für die Methoden von Aufg. 8.2
// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  // AUFGABE (Stelle 1 von 3): Luftfeuchte und Luftdruck messen
  // Die Luftfeuchte kommt vom AHT20 und wird anders abgeholt als die
  // Temperatur vom BMP280:
     sensors_event_t f, t;
     aht.getEvent(&f, &t);
     feuchte = f.relative_humidity;
  // Den Luftdruck liefert bmp.readPressure() in Pascal.
  // Rechne ihn in Hektopascal um. 1 hPa = 100 Pascal (Pa)
  druck = bmp.readPressure() / 100;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  if(menuIndex == 0) {
  display.setCursor(0, 10);
  display.print("Temperatur:");
  display.setCursor(0, 20);
  display.print(temperatur, 1);
  display.print(" Grad C");
  }

  if(menuIndex == 1) {
  display.setCursor(0, 10);
  display.print("Luftfeucht-:");
  display.setCursor(0, 20);
  display.print("igkeit:");
  display.setCursor(0, 30);
  display.print(feuchte, 1);
  display.print(" %");
  }

  if(menuIndex == 2) {
  display.setCursor(0, 10);
  display.print("Luftdruck:");
  display.setCursor(0, 20);
  display.print(druck, 1);
  display.print(" hPa");
  }

  if(menuIndex == 3) {
  display.setCursor(0, 10);
  display.print(nachricht);
  }

  /*display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);
  display.print(temperatur, 1);
  display.print(" C");

  // AUFGABE (Stelle 2 von 3): Luftfeuchte in Zeile 2 (y = 21) und Luftdruck in Zeile 3
  // (y = 32) anzeigen - nach demselben Muster wie die Temperatur.
  display.setCursor(0, 21);
  display.print(feuchte, 1);
  display.print(" %");

  display.setCursor(0, 32);
  display.print(druck, 1);
  display.print(" hPa");*/


  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
void handleWeiter() {
  menuIndex = (menuIndex + 1) % menueSeiten;
  zeigeWert(menuIndex);
  letzterIndex = menuIndex;
  sendeSeite();
}
void handleStart() {
  menuIndex = 0;
  zeigeWert(menuIndex);
  letzterIndex = menuIndex;
  sendeSeite();
}

void nimmNachricht() {
  nachricht =  server.arg("text");
  menuIndex = 3; // Nachricht auf der Box anzeigen
  letzterIndex = menuIndex;
  zeigeAufDisplay();
  server.sendHeader("Location", "/");
  server.send(303);
}

void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>Über - IniK-Box</title></head><body>";
  seite += "<h1>Über mich &amp; das Projekt</h1>";

  // Steckbrief aus Aufgabe 3c
  seite += "<h2>Steckbrief</h2>";
  seite += "<p><b>Name:</b> Florin</p>";
  seite += "<p><b>Kurs:</b> Informatik im Kontext (WiSe 26/27)</p>";
  seite += "<p><b>Hardware:</b> Carenuity C3 Mini auf IniK-Box v1.3</p>";
  seite += "<p> Die erweiterte IniK-Box löst das Problem des falschen oder vergessenen Lüftens, indem sie den optimalen Zeitpunkt sowie die ideale Dauer ermittelt, um Wärmeverluste zu minimieren und Schimmelbildung vorzubeugen. Davon profitieren alle Menschen, die im stressigen Alltag das regelmäßige Lüften vergessen oder einfach ein gesundes Raumklima sicherstellen möchten. Anders als herkömmliche Lösungen erfasst die Box mithilfe spezieller Luftqualitäts- und Fenstersensoren nicht nur Werte, sondern wertet sie über ein Dashboard langfristig zur Routine- und Wirkungsgradanalyse aus. Besser als eine klassische Wetterstation macht sie dabei vor allem ein geplantes aktives Warnsystem (wie Display/Webseite-Nachrichten oder LED-Signale), das bei kritischen Schwellenwerten sofort alarmiert, statt auf eine manuelle Überprüfung der Messwerte durch den Nutzer angewiesen zu sein.</p>";

  // Ziele aus der Tabelle in Aufgabe 3a
  seite += "<h2>Projektziele</h2>";
  seite += "<ul>";
  seite += "<li>Umweltdaten (Temperatur, Luftfeuchte, Luftdruck) präzise erfassen</li>";
  seite += "<li>Werte lokal auf dem OLED-Display und mobil via Webserver bereitstellen</li>";
  seite += "<li>Visuelle Warnhinweise bei Grenzwertüberschreitungen (RGB-LED) realisieren</li>";
  seite += "</ul>";

  seite += "<br><a href='/'>Zur&uuml;ck zur Startseite</a>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='10'>";   // alle 10 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Florin's IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  // AUFGABE (Stelle 3 von 3): je eine Zeile fuer Luftfeuchte und Luftdruck ergaenzen
  seite += "<p>Luftfeuchtigkeit: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";

  seite += "<form action='/nachricht' method='post'>";
  seite += "<input name='text' maxlength='40'>";
  seite += "<button>Senden</button>";
  seite += "</form>";
  seite += "<p>Nachricht: " + nachricht + "</p>";

  if(feuchte < 30 || feuchte > 60) {
    seite += "<p>WARNUNG: Luftfeuchtigkeit ist außerhalb des Idealbereichs von 30-60% !<p>";
  }

  seite += "<a href='/weiter'>Weiter</a> | <a href='/start'>Start</a> | <a href='/ueber'>&Uuml;ber das Projekt</a>";

  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void setup() {
  Serial.begin(115200);

  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  Wire.begin(8, 10);

  display.enableUTF8Print(); // Für Umlaute und Sonerzeichen auf dem Display

  led.begin();
  led.setBrightness(150);
  led.clear();
  led.show();

  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x76)");

  // ---------- ins WLAN ----------
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  // Verbindet sich deine Box nicht, entferne die beiden // vor der
  // naechsten Zeile. Sie senkt die Sendeleistung; bei manchen C3-Mini-
  // Platinen klappt die Verbindung erst dann.
  // WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", handleWeiter);
  server.on("/start", handleStart);
  server.on("/Ueber", sendeUeber);
  server.on("/nachricht", nimmNachricht);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.begin();

  messen();
  zeigeAufDisplay();
}

void zeigeWert(int i) {
  Serial.println(i);
}

void loop() {
  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % menueSeiten;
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
  
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay();
  }

  if(feuchte < 30 || feuchte > 60) {
    if(millis() - letztesBlinken >= 500) { //alle 500 ms umschalten
      letztesBlinken = millis();
      ledAn = !ledAn;
      if(ledAn) {
        led.setPixelColor(0, led.Color(0, 0, 150));
      }else{
        led.clear();
      }
      led.show();
    }
  }else{
    if(ledAn) { // Um die LED auszuschalten, wenn der Idealwert wieder erreicht wurde
      ledAn = false;
      led.clear();
      led.show();
    }
  }
}
