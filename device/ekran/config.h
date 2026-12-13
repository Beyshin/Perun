#pragma once
#include <Arduino.h>

// --- PINY (ESP32-C3 Mini) ---
#define TFT_SCK            4    // SCK
#define TFT_MOSI           6    // SDA
#define TFT_DC             5    // A0
#define TFT_CS             7    // CS
#define TFT_RST            10   // RESET
#define PIN_PODSWIETLENIE  3    // LED wyswietlacza (PWM)
#define PIN_BOOT           9    // przycisk BOOT na plytce

#define TFT_SPI_HZ   27000000   // jesli smieci na ekranie -> 20000000
#define EKRAN_W      160
#define EKRAN_H      128

#define DOMYSLNE_SSID         "Siec"
#define DOMYSLNE_HASLO        "Haslo"
#define DOMYSLNY_SERWER_MQTT  "10.63.113.8"
#define DOMYSLNY_PORT_MQTT    1883

#define MQTT_TEMAT_DANE       "server/screen/data"

#define NAZWA_SIECI_AP        "Perun-Ekran"
#define HASLO_SIECI_AP        "Student1"
#define PROBY_PRZED_MENU      5
#define TIMEOUT_WIFI_MS       10000
#define TIMEOUT_MENU_S        180

// --- EKRANY ---
#define CZAS_EKRANU_MS        10000   // jak dlugo widac jeden ekran
#define CZAS_PRZEJSCIA_MS     700     // jak dlugo trwa przesuwanie
#define TIMEOUT_DANYCH_MS     60000   // po tylu ms bez danych pokazujemy "??"
#define DOMYSLNA_JASNOSC      100     // 0-100
#define MIN_JASNOSC_STARTU    30      // zeby menu bylo widac nawet przy jasnosci 0
#define ZEGAR_MRUGA_DWUKROPEK 1       // 1 = dwukropek mruga co sekunde, 0 = staly

// --- PROGI TEMPERATURY (stacja pogodowa) ---
#define PROG_ZIMNO    5.0f    // ponizej: snieg
#define PROG_GORACO   20.0f   // od tej wartosci: samo slonce

// --- PORY DNIA (minuty od polnocy) ---
#define POCZATEK_RANO          (6 * 60)
#define POCZATEK_POLUDNIE      (11 * 60)
#define POCZATEK_WIECZOR       (17 * 60)
#define POCZATEK_NOC           (21 * 60)
#define POCZATEK_GLEBOKIEJ_NOCY (23 * 60)
#define MIESZANIE_MOTYWOW_MIN  30     // przez tyle minut przed zmiana pory kolory sie przenikaja
