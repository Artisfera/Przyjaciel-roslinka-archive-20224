#include "Arduino.h"
#include "WiFi.h"
#include "Audio.h"
#include "config.h"

#define I2S_DOUT   25
#define I2S_BCLK   26
#define I2S_LRC    22
#define TX2        17  // GPIO17 (TX2)
#define RX2        16  // GPIO16 (RX2)
#define BUTTON_PIN 33 // GPIO33 dla przycisku

Audio audio;
int volume = 10; // Initial volume
bool radioMode = false; // Początkowo w trybie komunikacji

void setup() {
    Serial.begin(115200);
    Serial2.begin(115200, SERIAL_8N1, RX2, TX2);

    pinMode(BUTTON_PIN, INPUT_PULLUP); // Konfiguracja pinu przycisku z pull-up

    WiFi.disconnect();
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED && radioMode) {
        delay(1500);
    }

    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio.setVolume(volume);
}

void loop() {

    if (digitalRead(BUTTON_PIN) == LOW) { // Sprawdzenie, czy przycisk został wciśnięty
        radioMode = !radioMode;           // Zmiana trybu
        delay(500);                       // Debouncing (zapobieganie wielokrotnemu wywołaniu)

        if (radioMode) {
            Serial.println("Radio mode ON");
            audio.connecttohost("https://an.cdn.eurozet.pl/ant-waw.mp3");
        } else {
            Serial.println("Radio mode OFF");
            audio.stopSong(); // Zatrzymanie radia
        }
    }

    if (radioMode) {
        audio.loop(); // Obsługa radia

        // Obsługa zmiany głośności (jeśli chcesz)
        if (Serial.available() > 0) {
            // ... (kod do zmiany głośności, taki sam jak poprzednio)
        }
    } else {
        // Obsługa komunikacji z nadajnikiem
        if (Serial2.available()) {
            String Answer = Serial2.readString();

            size_t chunkSize = 80; // Define chunk size (adjust if necessary)
            for (size_t i = 0; i < Answer.length(); i += chunkSize) {
                String chunk = Answer.substring(i, (i + chunkSize));
                Serial.println(chunk);
                audio.connecttospeech(chunk.c_str(), "pl");

                while (audio.isRunning()) {
                    audio.loop();
                }
            }
        }
    }
}

// Definicja funkcji audio_info poza funkcją loop()
void audio_info(const char *info) {
    Serial.print("audio_info: ");
    Serial.println(info);
}
