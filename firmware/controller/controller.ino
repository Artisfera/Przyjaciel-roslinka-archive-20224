#include <WiFi.h>
#include <DHT.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

const char* Gemini_Max_Tokens = "100";

const int DHTPIN = 14;
const int CZUJNIK_WILGOTNOSCI_PIN = 34;
const int DHTTYP = DHT11;
const long interwal = 10000;

const int CZERWONA_DIODA_PIN = 32;
const int ZIELONA_DIODA_PIN = 33;
const int NIEBIESKA_DIODA_PIN = 25;

#define TX2 17
#define RX2 16
#define PRZYCISK_PIN 35

bool wiadomoscWyslana = false;

WiFiServer serwer(80);
DHT dht(DHTPIN, DHTTYP);
unsigned long poprzedniMillis = 0;
String wiadomosc = "Łączenie z API";
bool klientPolaczony = false;

void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  pinMode(CZERWONA_DIODA_PIN, OUTPUT);
  pinMode(ZIELONA_DIODA_PIN, OUTPUT);
  pinMode(NIEBIESKA_DIODA_PIN, OUTPUT);

  czekajNaPolaczenieWiFi();
  serwer.begin();
  Serial.println("\nWiFi połączone.");
  Serial.print("Adres IP: ");
  Serial.println(WiFi.localIP());

  Serial2.begin(115200, SERIAL_8N1, RX2, TX2);
  pinMode(PRZYCISK_PIN, INPUT_PULLUP);
  delay(2000);
}

void loop() {
  if (digitalRead(PRZYCISK_PIN) == LOW && !wiadomoscWyslana) {
    wyslijOdpowiedz(wiadomosc);
    Serial.println("Wysłano: " + wiadomosc);
    wiadomoscWyslana = true;
    delay(2000);
  } else if (digitalRead(PRZYCISK_PIN) == HIGH && wiadomoscWyslana) {
    wiadomoscWyslana = false;
  }

  unsigned long obecnyMillis = millis();

  if (obecnyMillis - poprzedniMillis >= interwal) {
    poprzedniMillis = obecnyMillis;
  }

  WiFiClient klient = serwer.available();
  if (klient) {
    klientPolaczony = true;
    obsluzKlienta(klient);
    klientPolaczony = false;
  }

  if (WiFi.status() != WL_CONNECTED) {
    ustawKolorDiody(255, 0, 255);
  } else if (klientPolaczony) {
    ustawKolorDiody(0, 127, 127);
  } else {
    float wilgotnoscGleby = odczytajWilgotnoscGleby();
    if (wilgotnoscGleby >= 60 && wilgotnoscGleby <= 80) {
      ustawKolorDiody(0, 127, 0);
    } else {
      ustawKolorDiody(127, 0, 0);
    }
  }
}

// Forward declaration of the function
void obsluzOdświeżenie(WiFiClient klient, float wilgotnosc, float temperatura, float wilgotnoscGleby);

void obsluzKlienta(WiFiClient klient) {
  String aktualnaLinia = "";
  String zadanie = "";

  float wilgotnosc = dht.readHumidity();
  float temperatura = dht.readTemperature();
  float wilgotnoscGleby = odczytajWilgotnoscGleby();

  String res = "Here are the parameters regarding my strawberry of the Rumba species: Humidity(Ideal is 60 to 80%): " + String(wilgotnosc) + 
               ", Soil Moisture(Ideal is 70 to 80%): " + String(wilgotnoscGleby) + 
               ", Air temperature(Ideal is 18 to 25°C): " + String(temperatura) + 
               ". Write me advice what to do if there is something wrong, how to change it and what should be the correct parameters for the wrong parameters. If the soil moisture, air humidity and temperature are correct, then write for example an interesting fact about this plant or pests to watch out for and praise me that everything is fine (Your answer should have a maximum of 80 characters! Dont write '-'!!).";

  String odpowiedz = pobierzOdpowiedzGoogle(res);
  wiadomosc = (odpowiedz != "") ? przetlumaczOdpowiedz(odpowiedz) : "Brak odpowiedzi z API.";

  while (klient.connected()) {
    if (klient.available()) {
      char c = klient.read();
      zadanie += c;
      if (c == '\n') {
        if (aktualnaLinia.length() == 0) {
          if (zadanie.indexOf("GET /refresh") >= 0) {
            obsluzOdświeżenie(klient, wilgotnosc, temperatura, wilgotnoscGleby);
          } else {
            wyslijOdpowiedzHttp(klient, wilgotnosc, temperatura, wilgotnoscGleby);
          }
          break;
        } else {
          aktualnaLinia = "";
        }
      } else if (c != '\r') {
        aktualnaLinia += c;
      }
    }
  }
  klient.stop();
}

void wyslijOdpowiedzHttp(WiFiClient klient, float wilgotnosc, float temperatura, float wilgotnoscGleby) {
  klient.println("HTTP/1.1 200 OK");
  klient.println("Content-type:text/html; charset=UTF-8");
  klient.println("Connection: close");
  klient.println();
  klient.println("<!DOCTYPE html><html><head><link href='https://fonts.googleapis.com/css2?family=Open+Sans:wght@700&display=swap' rel='stylesheet'>");
  klient.println("<script src='https://cdnjs.cloudflare.com/ajax/libs/progressbar.js/1.1.0/progressbar.min.js'></script>");
  klient.println("<style>body{background-color:#1a1a1a;display:flex;flex-direction:column;justify-content:center;align-items:center;height:100vh;margin:0;font-family:'Open Sans',sans-serif;font-weight:bold}.container{display:flex;flex-direction:column;justify-content:center;align-items:center}.progress-bars{display:flex;justify-content:center;align-items:center;margin:20px 0}.progress-bar{width:200px;height:200px;margin:30px;background-color:#1a1a1a;border-radius:50%;overflow:hidden}.progress-bar svg{border-radius:50%}.progress-bar-text{font-size:27px;color:#ffffff;text-align:center}h2{color:#ffffff}.message-box{width:500px;max-width:90%;padding:20px;background-color:rgba(26,26,26,0.9);color:#ffffff;font-size:24px;border:2px solid #ffffff;border-radius:20px;box-shadow:0 4px 8px rgba(0,0,0,0.3);text-align:center;word-wrap:break-word;margin-top:20px}</style></head><body><div class='container'><div class='progress-bars'>");

  klient.println("<div class='progress-bar' id='temperature'></div>");
  klient.println("<script>var temperature=new ProgressBar.Circle('#temperature',{strokeWidth:6,trailWidth:6,color:'#FF5722',trailColor:'#333333',duration:2e3,text:{value:'" + String(temperatura) + "°C',className:'progress-bar-text'},svgStyle:{transform:'rotate(135deg)'},easing:'easeInOut',from:{color:'#4CAF50',width:6},to:{color:'#FF5722',width:6},step:function(t,e,n){e.path.setAttribute('stroke-linecap','round')}});temperature.animate(" + String(temperatura / 100) + ");</script>");

  klient.println("<div class='progress-bar' id='humidity'></div>");
  klient.println("<script>var humidity=new ProgressBar.Circle('#humidity',{strokeWidth:6,trailWidth:6,color:'#03A9F4',trailColor:'#333333',duration:2e3,text:{value:'" + String(wilgotnosc) + "%',className:'progress-bar-text'},svgStyle:{transform:'rotate(135deg)'},easing:'easeInOut',from:{color:'#4CAF50',width:6},to:{color:'#03A9F4',width:6},step:function(t,e,n){e.path.setAttribute('stroke-linecap','round')}});humidity.animate(" + String(wilgotnosc / 100) + ");</script>");

  klient.println("<div class='progress-bar' id='soilMoisture'></div>");
  klient.println("<script>var soilMoisture=new ProgressBar.Circle('#soilMoisture',{strokeWidth:6,trailWidth:6,color:'#4CAF50',trailColor:'#333333',duration:2e3,text:{value:'" + String(wilgotnoscGleby) + "%',className:'progress-bar-text'},svgStyle:{transform:'rotate(135deg)'},easing:'easeInOut',from:{color:'#4CAF50',width:6},to:{color:'#4CAF50',width:6},step:function(t,e,n){e.path.setAttribute('stroke-linecap','round')}});soilMoisture.animate(" + String(wilgotnoscGleby / 100) + ");</script>");

  klient.println("</div><div class='message-box'>" + wiadomosc + "</div></div></body></html>");
}

void obsluzOdświeżenie(WiFiClient klient, float wilgotnosc, float temperatura, float wilgotnoscGleby) {
  String jsonResponse = "{\"wiadomosc\":\"" + wiadomosc + "\",\"temperatura\":" + String(temperatura) + ",\"wilgotnosc\":" + String(wilgotnosc) + ",\"wilgotnoscGleby\":" + String(wilgotnoscGleby) + "}";
  klient.println("HTTP/1.1 200 OK");
  klient.println("Content-type: application/json");
  klient.println("Connection: close");
  klient.println();
  klient.println(jsonResponse);
}

float odczytajWilgotnoscGleby() {
  int sensorValue = analogRead(CZUJNIK_WILGOTNOSCI_PIN);
  return map(sensorValue, 864, 2689, 100, 0);
}

void czekajNaPolaczenieWiFi() {
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 30000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Nie udało się połączyć z WiFi.");
    while (true) {
      delay(1000);
    }
  }
}

String pobierzOdpowiedzGoogle(String zapytanie) {
  HTTPClient https;
  String odpowiedz = "";
  if (https.begin(String("https://generativelanguage.googleapis.com/v1beta/models/") + GEMINI_MODEL + ":generateContent?key=" + GEMINI_API_KEY)) {
    https.addHeader("Content-Type", "application/json");
    String payload = "{\"contents\":[{\"parts\":[{\"text\":\"" + zapytanie + "\"}]}],\"generationConfig\":{\"maxOutputTokens\":" + (String)Gemini_Max_Tokens + "}}";
    int kodHttp = https.POST(payload);
    if (kodHttp == HTTP_CODE_OK || kodHttp == HTTP_CODE_MOVED_PERMANENTLY) {
      String payload = https.getString();
      DynamicJsonDocument doc(2048);
      deserializeJson(doc, payload);
      odpowiedz = doc["candidates"][0]["content"]["parts"][0]["text"].as<String>();
      odpowiedz.trim();
      String filtrowanaOdpowiedz = "";
      for (size_t i = 0; i < odpowiedz.length(); i++) {
        char c = odpowiedz[i];
        if (isalnum(c) || isspace(c)) {
          filtrowanaOdpowiedz += c;
        } else {
          filtrowanaOdpowiedz += ' ';
        }
      }
      odpowiedz = filtrowanaOdpowiedz;
    } else {
      Serial.printf("[HTTPS] POST... nieudane, błąd: %s\n", https.errorToString(kodHttp).c_str());
    }
    https.end();
  } else {
    Serial.printf("[HTTPS] Nieudane połączenie\n");
  }
  return odpowiedz;
}

String przetlumaczOdpowiedz(String odpowiedz) {
  if (WiFi.status() != WL_CONNECTED) {
    return "Brak połączenia z WiFi";
  }
  HTTPClient http;
  http.begin(String("https://translation.googleapis.com/language/translate/v2?key=") + GOOGLE_TRANSLATE_API_KEY);
  http.addHeader("Content-Type", "application/json");
  String trescZadania = "{\"q\":\"" + odpowiedz + "\",\"source\":\"en\",\"target\":\"pl\",\"format\":\"text\"}";
  int kodHttpOdp = http.POST(trescZadania);
  String przetlumaczonaOdpowiedz = (kodHttpOdp > 0) ? deserializujTlumaczenie(http.getString()) : "Błąd tłumaczenia";
  http.end();
  return przetlumaczonaOdpowiedz;
}

String deserializujTlumaczenie(String payload) {
  DynamicJsonDocument doc(1024);
  deserializeJson(doc, payload);
  return doc["data"]["translations"][0]["translatedText"].as<String>();
}

void ustawKolorDiody(int czerwony, int zielony, int niebieski) {
  analogWrite(CZERWONA_DIODA_PIN, czerwony);
  analogWrite(ZIELONA_DIODA_PIN, zielony);
  analogWrite(NIEBIESKA_DIODA_PIN, niebieski);
}

void wyslijOdpowiedz(const String& odpowiedz) {
  Serial2.println(odpowiedz); 
}
