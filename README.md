PL
# Przyjaciel Roślinka (archiwum, 2024)

To jest mój stary projekt inteligentnej doniczki z 2024. Wrzucam jako archiwum do portfolio i jako materiał do inspiracji.
Projekt jest porzucony i nie jest utrzymywany, więc firmware może wymagać poprawek pod aktualne biblioteki.

## O co chodzi
Dwa ESP32:
- controller: czujniki rośliny + prosta strona WWW + zapytanie do modelu (Gemini) + wysyłka tekstu po UART
- receiver_audio: odbiera tekst po UART i odtwarza go jako mowę (TTS) przez I2S

## Struktura repo
- firmware/controller
- firmware/receiver_audio
- hardware (schemat/PCB)
- docs (podglądy i PDF opisu)

## Szybki start (jeśli chcesz to odpalić)
1) Arduino IDE:
- firmware/controller/controller.ino
- firmware/receiver_audio/receiver_audio.ino

2) Sekrety:
- w każdym folderze firmware skopiuj config.example.h -> config.h
- wpisz WiFi i klucze API (dla controller)

3) Biblioteki:
- DHT sensor library (DHT11)
- ArduinoJson
- audio I2S (dla receiver_audio, zależnie od użytej biblioteki)

## Połączenia (skrót)
controller:
- DHT11: GPIO14
- wilgotność gleby (ADC): GPIO34
- RGB: R GPIO32, G GPIO33, B GPIO25
- przycisk: GPIO35
- UART: TX2 GPIO17, RX2 GPIO16

receiver_audio:
- przycisk: GPIO33
- UART: TX2 GPIO17, RX2 GPIO16
- I2S: DOUT GPIO25, BCLK GPIO26, LRC GPIO22

## Bezpieczeństwo
Jeśli kiedykolwiek klucze API były publicznie, traktuj je jako skompromitowane: unieważnij w panelu i wygeneruj nowe.


EN
# Przyjaciel Roślinka (archive, 2024)

This is my old smart flowerpot project from 2024. I am adding it as an archived project in my portfolio and as inspiration material.  
The project is discontinued and not maintained, so the firmware may require updates to work with current libraries.

## What it does

Two ESP32 boards:
- controller: plant sensors + simple web page + request to the model (Gemini) + sending text over UART
- receiver_audio: receives text over UART and plays it back as speech (TTS) via I2S

## Repo structure

- firmware/controller
- firmware/receiver_audio
- hardware (schematic/PCB)
- docs (previews and description PDF)

## Quick start (if you want to run it)

1) Arduino IDE:
- firmware/controller/controller.ino
- firmware/receiver_audio/receiver_audio.ino

2) Secrets:
- in each firmware folder copy `config.example.h` -> `config.h`
- enter WiFi credentials and API keys (for controller)

3) Libraries:
- DHT sensor library (DHT11)
- ArduinoJson
- I2S audio (for receiver_audio, depending on the library you choose)

## Connections (summary)

controller:
- DHT11: GPIO14
- soil moisture (ADC): GPIO34
- RGB: R GPIO32, G GPIO33, B GPIO25
- button: GPIO35
- UART: TX2 GPIO17, RX2 GPIO16

receiver_audio:
- button: GPIO33
- UART: TX2 GPIO17, RX2 GPIO16
- I2S: DOUT GPIO25, BCLK GPIO26, LRC GPIO22

## Security

If any API keys have ever been public, treat them as compromised: revoke them in the dashboard and generate new ones.
