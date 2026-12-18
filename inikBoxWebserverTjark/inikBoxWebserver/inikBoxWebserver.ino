/*
  IniK-Box - Messwerte auf dem Display (mit Menue) und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27 - Uebungszettel 08 (Aufgabe 2 & 4)
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80); // 80 ist der uebliche Port fuer Webseiten


float temperatur = 0; // Grad Celsius
float feuchte    = 0; // Prozent relative Luftfeuchte
float druck      = 0; // Hektopascal
String nachricht = "Noch keine Nachricht";

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 1000;   // alle 1 Sekunden messen

// ----------- Taster-Pins ----------------
const int TASTER_SCHWARZ = 4;   // weiter
const int TASTER_ROT     = 5;   // zurueck zur ersten Seite

int menuIndex    = 0;
int letzterIndex = -1;

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0f;
}

// ---------- Ausgabe 1: Display (1 Wert pro Seite) ----------
void zeigeWert(int i) {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  if (i == 0) {
    display.setCursor(0, 12);
    display.print("Temp:");
    display.setCursor(0, 28);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (i == 1) {
    display.setCursor(0, 12);
    display.print("Feuchte:");
    display.setCursor(0, 28);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (i == 2) {
    display.setCursor(0, 12);
    display.print("Druck:");
    display.setCursor(0, 28);
    display.print(druck, 1);
    display.print(" hPa");
  } else if (i == 3) {
    display.setCursor(0, 12);
    display.print("Nachricht:");
    display.setCursor(0, 22);
    display.print(nachricht.substring(0, 10));
    if (nachricht.length() > 10) {
      display.setCursor(0, 32);
      display.print(nachricht.substring(10, 20));
    }
  }


  // Eigene Access-Point-IP-Adresse anzeigen
  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());
  display.sendBuffer();
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  server.sendHeader("Location", "/");
  server.send(303);
}

// ---------- Ausgabe 2: Webseite ----------
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  if (feuchte < 30.0f) {
    seite += "<p style='color: #b45309; font-weight: bold;'>Warnung: Luftfeuchte zu niedrig (&lt; 30 %)</p>";
  } else if (feuchte > 60.0f) {
    seite += "<p style='color: #dc2626; font-weight: bold;'>Warnung: Luftfeuchte zu hoch (&gt; 60 %)</p>";
  }
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  seite += "<p><strong>Aktuelle Nachricht:</strong> " + nachricht + "</p>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'><button>Senden</button></form>";
  seite += "<p><a href='/weiter'>N&auml;chste Seite</a> | <a href='/start'>Zur&uuml;ck zu Seite 1</a></p>";
  seite += "<p><a href='/ueber'>&Uuml;ber diese Box</a></p>";

  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// ---------- Aufgabe 4a: Infoseite ----------
void sendeUeber() {
  String seite = R"(<!DOCTYPE html><html><head>
  <meta charset='utf-8'>
  <meta name='viewport' content='width=device-width'>
  <title>Über diese Box</title></head><body>
  <style>
    body {
      background-color: #2bb2e7;
      color: red;
      font-family: Arial, sans-serif;
      }
    h1, h2, p, ul {
      color: #15181d;
      }
  </style>
  <h1>Über diese Box</h1>
  <img src="data:image/png;base64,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" alt='Meine IniK-Box' width='200'>
  <h2>Steckbrief</h2>
  <p>Im Winter habe ich das Fenster immer sehr lange auf, da mir nie so wirklich warm ist und ich es kühl mag. Wenn das Fenster dann lange offen ist in Winter oder Herbst zeiten, kann die Luftfechtigkeit sehr schnell sehr hoch werden das kann zu schimmel führen. Daher ist meine Box auf sehr Vorteilhaft für mein Zimmer, damit das nicht passiert. Ich bekomme dann eine Warnung auf der Website, falls die Luftfeuchte zu hoch oder niedrig ist. Sie ist auch besser als so eine Wetterstation aus dem Markt, da ich selbst diese weiterentwickeln kann wie ich will und auch noch andere Sensoren dran löten kann wie einen CO2-Sensor.
</p>
  <h2>Ziele</h2>
  <ul>
    <li>Temperatur, Luftfeuchte und Luftdruck messen und auf der Website/dem Display anzeigen</li>
    <li>Auf dem Display mit Tastern zwischen den Messwerten wechseln</li>
    <li>Auf der Website eine Nachricht eingeben, die auf dem Display angezeigt wird</li>
    <li>Auf der Website Warnungen anzeigen, wenn die Luftfeuchte zu niedrig oder zu hoch ist</li>
  </ul>
  <p><a href='/'>&lt; Zurück zu den Messwerten</a></p>
  </body></html>)";
  server.send(200, "text/html", seite);
}

// ---------- Routen ----------
void handleWeiter() {
  menuIndex = (menuIndex + 1) % 4;
  sendeSeite();
}

void handleStart() {
  menuIndex = 0;
  sendeSeite();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.clearBuffer();
  display.enableUTF8Print();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Starte AP");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x76)");

  // ---------- eigenes WLAN aufmachen ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Tjark", "mindestens8");

  Serial.print("Eigenes WLAN aktiv. Adresse: http://");
  Serial.println(WiFi.softAPIP());

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);
  server.on("/weiter", handleWeiter);
  server.on("/start", handleStart);
  server.on("/ueber", sendeUeber);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.begin();

  messen();
  zeigeWert(menuIndex);
  letzterIndex = menuIndex;
}

void loop() {
  server.handleClient();

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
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

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeWert(menuIndex);
  }
}