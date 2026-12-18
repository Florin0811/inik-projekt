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
  <h1>Über diese Box</h1>
  <h2>Steckbrief</h2>
  <p>Im Winter habe ich das Fenster immer sehr lange auf, da mir nie so wirklich warm ist und ich es kühl mag.
     Wenn das Fenster dann lange offen ist in Winter oder Herbst zeiten, kann die Luftfechtigkeit sehr schnell sehr hoch werden
     das kann zu schimmel führen.
     Daher ist meine Box auf sehr Vorteilhaft für mein Zimmer, damit das nicht passiert.
     Ich bekomem dann eine Warnung auf der Website, fals die Luftfeuchte zu hoch oder niedrig ist.
     Sie ist auch besser als so eine Wetterstation aus dem Markt, da ich selbst diese weiterentwickeln kann wie ich will und auch noch andre Sensoren dranfügen kann wie ein CO2 sensor.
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