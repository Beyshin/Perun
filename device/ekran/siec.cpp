#include "siec.h"
#include "config.h"
#include "dane.h"
#include "wyswietlacz.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFiManager.h>

static String ssid, haslo, serwerMqtt;
static int    portMqtt;

static WiFiClient   wifiKlient;
static PubSubClient mqtt(wifiKlient);
static Preferences  pamiec;

static bool trybStartowy = true;
static bool wymusMenu = false;

static bool bootWcisniety() {
  if (trybStartowy && digitalRead(PIN_BOOT) == LOW) wymusMenu = true;
  return wymusMenu;
}

static void wczytajUstawienia() {
  ssid       = pamiec.getString("ssid",  DOMYSLNE_SSID);
  haslo      = pamiec.getString("haslo", DOMYSLNE_HASLO);
  serwerMqtt = pamiec.getString("mqtt",  DOMYSLNY_SERWER_MQTT);
  portMqtt   = pamiec.getInt("port",     DOMYSLNY_PORT_MQTT);
  daneUstawJasnosc(pamiec.getInt("jasnosc", DOMYSLNA_JASNOSC));
  Serial.printf("Ustawienia: WiFi \"%s\", serwer MQTT \"%s\", port %d\n",
                ssid.c_str(), serwerMqtt.c_str(), portMqtt);
}

static void zapiszUstawienia(const String &nSsid, const String &nHaslo, const String &nSerwer, int nPort) {
  pamiec.putString("ssid",  nSsid);
  pamiec.putString("haslo", nHaslo);
  pamiec.putString("mqtt",  nSerwer);
  pamiec.putInt("port",     nPort);
  pamiec.remove("broker");
  Serial.println("Zapisano nowe ustawienia w pamieci plytki.");
}

static bool parsujCzas(JsonVariantConst v, uint32_t &sek) {
  int h = -1, m = 0, s = 0;
  if (v.is<const char *>()) {
    int n = sscanf(v.as<const char *>(), "%d%*[:.]%d%*[:.]%d", &h, &m, &s);
    if (n < 2) return false;
    if (n < 3) s = 0;
  } else if (v.is<float>() || v.is<int>()) {
    float f = v.as<float>();
    h = (int)f;
    m = (int)lroundf((f - h) * 100);
  } else {
    return false;
  }
  if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) return false;
  sek = h * 3600 + m * 60 + s;
  return true;
}

static bool parsujLiczbe(JsonVariantConst v, float &wynik) {
  if (v.is<float>() || v.is<int>()) { wynik = v.as<float>(); return true; }
  if (v.is<const char *>()) {
    const char *s = v.as<const char *>();
    char *koniec;
    wynik = strtof(s, &koniec);
    return koniec != s;
  }
  return false;
}

static void odbierzWiadomosc(char *temat, byte *payload, unsigned int dlugosc) {
  Serial.printf("MQTT [%s]: ", temat);
  Serial.write(payload, dlugosc);
  Serial.println();

  JsonDocument doc;
  DeserializationError blad = deserializeJson(doc, payload, dlugosc);
  if (blad) {
    Serial.print("Blad parsowania JSON: ");
    Serial.println(blad.c_str());
    return;
  }

  JsonObjectConst o = doc.as<JsonObjectConst>();
  float f;
  uint32_t sek;
  if (parsujLiczbe(o["temperature"], f)) daneUstawTemp(f);
  if (parsujLiczbe(o["humidity"], f))    daneUstawWilg(f);
  if (parsujCzas(o["time"], sek))        daneUstawCzas(sek);
  if (parsujLiczbe(o["brightness"], f)) {
    int j = constrain((int)lroundf(f), 0, 100);
    daneUstawJasnosc(j);
    if (pamiec.getInt("jasnosc", DOMYSLNA_JASNOSC) != j) pamiec.putInt("jasnosc", j);   // zapis tylko przy zmianie
  }
}

static const int      TIMEOUT_SKANU_MS   = 150;    // przy skanowaniu podsieci (duzo adresow)
static const int      TIMEOUT_ZNANEGO_MS = 2000;   // zapamietany adres i adres z ustawien:
                                                   
static const uint32_t MAKS_ADRESOW_SKANU = 1024;

static uint32_t ipNaLiczbe(IPAddress ip) {
  return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) | ((uint32_t)ip[2] << 8) | ip[3];
}
static IPAddress liczbaNaIp(uint32_t v) {
  return IPAddress((v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

static bool sprobujBroker(IPAddress ip, int timeoutMs) {
  WiFiClient test;
  if (!test.connect(ip, portMqtt, timeoutMs)) return false;
  test.stop();

  mqtt.setServer(ip, portMqtt);
  String id = "ESP32-Ekran-" + String(random(0xffff), HEX);
  if (!mqtt.connect(id.c_str())) return false;

  pamiec.putUInt("broker", ipNaLiczbe(ip));
  Serial.println("Broker MQTT znaleziony pod adresem: " + ip.toString());
  return true;
}

static bool znajdzBroker(bool skanuj) {
  uint32_t zapisany = pamiec.getUInt("broker", 0);
  if (zapisany != 0) {
    Serial.println("Probuje zapamietany adres: " + liczbaNaIp(zapisany).toString());
    if (sprobujBroker(liczbaNaIp(zapisany), TIMEOUT_ZNANEGO_MS)) return true;
  }

  IPAddress podpowiedz;
  if (podpowiedz.fromString(serwerMqtt)) {
    Serial.println("Probuje adres z ustawien: " + podpowiedz.toString());
    if (sprobujBroker(podpowiedz, TIMEOUT_ZNANEGO_MS)) return true;
  }

  if (!skanuj) return false;

  uint32_t mojIp   = ipNaLiczbe(WiFi.localIP());
  uint32_t maska   = ipNaLiczbe(WiFi.subnetMask());
  uint32_t brama   = ipNaLiczbe(WiFi.gatewayIP());
  uint32_t siec    = mojIp & maska;
  uint32_t adresow = ~maska;

  if (adresow > MAKS_ADRESOW_SKANU) {
    Serial.println("Siec za duza do skanowania - ustaw IP serwera w menu konfiguracji.");
    return false;
  }

  Serial.println("Skanuje podsiec " + liczbaNaIp(siec).toString() + " w poszukiwaniu brokera...");
  for (uint32_t h = 1; h < adresow; h++) {
    if (WiFi.status() != WL_CONNECTED) return false;
    if (bootWcisniety()) return false;
    uint32_t kandydat = siec | h;
    if (kandydat == mojIp || kandydat == brama) continue;
    if (trybStartowy && h % 8 == 1) {
      ekranStartowy("Szukam serwera MQTT...", liczbaNaIp(kandydat).toString().c_str());
    }
    if (sprobujBroker(liczbaNaIp(kandydat), TIMEOUT_SKANU_MS)) return true;
  }

  Serial.println("Nie znaleziono brokera w podsieci.");
  return false;
}

static void poPolaczeniuMqtt() {
  mqtt.subscribe(MQTT_TEMAT_DANE);
  daneUstawPolaczenie(true, true);
  Serial.println("Polaczono z MQTT, zasubskrybowano: " MQTT_TEMAT_DANE);
}


static bool polaczWifi(unsigned long timeoutMs) {
  Serial.println("Laczenie z WiFi: " + ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), haslo.c_str());
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (bootWcisniety()) return false;
    if (millis() - start >= timeoutMs) {
      Serial.println("Nie udalo sie polaczyc z WiFi.");
      return false;
    }
    delay(100);
  }
  Serial.println("Polaczono z WiFi! IP: " + WiFi.localIP().toString());
  return true;
}

static bool menuZapisano = false;
static void poZapisieMenu() { menuZapisano = true; }

static void uruchomMenuKonfiguracji() {
  Serial.printf("=== Menu konfiguracji: siec \"%s\", http://10.0.0.1 ===\n", NAZWA_SIECI_AP);
  WiFi.disconnect();

  WiFiManager wm;
  char portTekst[6];
  snprintf(portTekst, sizeof(portTekst), "%d", portMqtt);

  WiFiManagerParameter poleSerwer("mqtt", "IP serwera MQTT (puste = szukaj automatycznie)", serwerMqtt.c_str(), 40);
  WiFiManagerParameter polePort("port", "Port MQTT", portTekst, 5);
  wm.addParameter(&poleSerwer);
  wm.addParameter(&polePort);

  wm.setTitle("Perun - ekran");
  std::vector<const char *> menu = {"wifi", "exit"};
  wm.setMenu(menu);
  wm.setAPStaticIPConfig(IPAddress(10, 0, 0, 1), IPAddress(10, 0, 0, 1), IPAddress(255, 255, 255, 0));
  wm.setBreakAfterConfig(true);
  wm.setSaveConfigCallback(poZapisieMenu);
  wm.setConfigPortalTimeout(TIMEOUT_MENU_S);
  wm.setConfigPortalBlocking(false);
  wm.startConfigPortal(NAZWA_SIECI_AP, HASLO_SIECI_AP);

  unsigned long start = millis();
  int ostatnioPokazane = -1;

  while (true) {
    wm.process();

    int pozostalo = TIMEOUT_MENU_S - (int)((millis() - start) / 1000);
    if (pozostalo != ostatnioPokazane) {
      ekranMenu(pozostalo);
      ostatnioPokazane = pozostalo;
    }

    if (menuZapisano) {
      int nowyPort = atoi(polePort.getValue());
      if (nowyPort <= 0 || nowyPort > 65535) nowyPort = DOMYSLNY_PORT_MQTT;
      zapiszUstawienia(wm.getWiFiSSID(), wm.getWiFiPass(), String(poleSerwer.getValue()), nowyPort);
      ekranKomunikat("Zapisano!", "Restart...");
      delay(1500);
      ESP.restart();
    }

    if (!wm.getConfigPortalActive()) {
      Serial.println("Menu nieuzywane - restart i ponowne proby polaczenia.");
      ekranKomunikat("Brak zmian", "Restart...");
      delay(1000);
      ESP.restart();
    }
    delay(10);
  }
}

static void polaczenieStartowe() {
  ekranStartowy("Start...", nullptr);
  for (int i = 0; i < 15 && !bootWcisniety(); i++) delay(100);

  bool skanWykonany = false;
  char linia[32];

  for (int proba = 1; proba <= PROBY_PRZED_MENU && !wymusMenu; proba++) {
    Serial.printf("--- Proba polaczenia %d/%d ---\n", proba, PROBY_PRZED_MENU);
    snprintf(linia, sizeof(linia), "%s (%d/%d)", ssid.c_str(), proba, PROBY_PRZED_MENU);
    ekranStartowy("Laczenie z WiFi...", linia);

    if (WiFi.status() == WL_CONNECTED || polaczWifi(TIMEOUT_WIFI_MS)) {
      daneUstawPolaczenie(true, false);
      snprintf(linia, sizeof(linia), "proba %d/%d", proba, PROBY_PRZED_MENU);
      ekranStartowy("Laczenie z MQTT...", linia);

      bool skanuj = (proba >= 2) && !skanWykonany;
      if (znajdzBroker(skanuj)) {
        poPolaczeniuMqtt();
        ekranStartowy("Polaczono!", WiFi.localIP().toString().c_str());
        delay(800);
        return;
      }
      if (skanuj) skanWykonany = true;
    }
    for (int i = 0; i < 20 && !bootWcisniety(); i++) delay(100);
  }

  uruchomMenuKonfiguracji();
}

static void zadanieSieci(void *) {
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      daneUstawPolaczenie(false, false);
      Serial.println("Utracono WiFi - ponowne laczenie...");
      WiFi.disconnect();
      if (!polaczWifi(TIMEOUT_WIFI_MS)) { vTaskDelay(pdMS_TO_TICKS(2000)); continue; }
    }

    if (!mqtt.connected()) {
      daneUstawPolaczenie(true, false);
      Serial.println("Laczenie z brokerem MQTT...");
      if (znajdzBroker(true)) {
        poPolaczeniuMqtt();
      } else {
        vTaskDelay(pdMS_TO_TICKS(3000));
        continue;
      }
    }

    mqtt.loop();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void siecStart() {
  pamiec.begin("perun", false);
  wczytajUstawienia();

  podswietlenieNatychmiast(max(daneKopia().jasnosc, MIN_JASNOSC_STARTU));

  mqtt.setSocketTimeout(2);
  mqtt.setBufferSize(512);
  mqtt.setCallback(odbierzWiadomosc);

  polaczenieStartowe();

  trybStartowy = false;
  xTaskCreate(zadanieSieci, "siec", 8192, nullptr, 1, nullptr);
}
