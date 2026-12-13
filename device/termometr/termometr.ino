#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <PubSubClient.h>
#include <Preferences.h>
#include <WiFiManager.h>

// --- CZUJNIK AHT20 ---
#define PIN_SDA 21
#define PIN_SCL 22

// --- PŁYTKA ---
#define PIN_LED  2   
#define PIN_BOOT 0   

const char* DOMYSLNE_SSID        = "";
const char* DOMYSLNE_HASLO       = "";
const char* DOMYSLNY_SERWER_MQTT = "192.168.1.13";
const int   DOMYSLNY_PORT_MQTT   = 1883;
const char* TEMAT_POMIAR          = "device/weather/temperature";
const char* TEMAT_ZADANIE_POMIARU = "server/weather/measure";

const unsigned long INTERWAL_POMIARU_MS = 10000;   // wysyłanie co 10 sekund

String ssid;
String password;
String mqtt_server;
int    mqtt_port;


const char* NAZWA_SIECI_AP   = "Perun-Termometr";
const char* HASLO_SIECI_AP   = "Student1";
const int   PROBY_PRZED_MENU = 5;
const unsigned long TIMEOUT_WIFI_MS = 10000;
const int   TIMEOUT_MENU_S   = 180;
const unsigned long OKNO_BOOT_MS = 1500;

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_AHTX0 aht;

unsigned long ostatni_pomiar = 0;
bool pomiar_na_zadanie = false;
bool wymus_menu = false;
bool tryb_startowy = true;

bool boot_wcisniety() {
  if (tryb_startowy && digitalRead(PIN_BOOT) == LOW) wymus_menu = true;
  return wymus_menu;
}

Preferences pamiec;

void wczytaj_ustawienia() {
  ssid        = pamiec.getString("ssid",  DOMYSLNE_SSID);
  password    = pamiec.getString("haslo", DOMYSLNE_HASLO);
  mqtt_server = pamiec.getString("mqtt",  DOMYSLNY_SERWER_MQTT);
  mqtt_port   = pamiec.getInt("port",     DOMYSLNY_PORT_MQTT);
  Serial.printf("Ustawienia: WiFi \"%s\", serwer MQTT \"%s\", port %d\n",
                ssid.c_str(), mqtt_server.c_str(), mqtt_port);
}

void zapisz_ustawienia(const String& n_ssid, const String& n_haslo, const String& n_serwer, int n_port) {
  pamiec.putString("ssid",  n_ssid);
  pamiec.putString("haslo", n_haslo);
  pamiec.putString("mqtt",  n_serwer);
  pamiec.putInt("port",     n_port);
  pamiec.remove("broker");
  Serial.println("Zapisano nowe ustawienia w pamieci plytki.");
}


const int TIMEOUT_SKANU_MS   = 150;
const int TIMEOUT_ZNANEGO_MS = 2000;
const uint32_t MAKS_ADRESOW_SKANU = 1024;

uint32_t ip_na_liczbe(IPAddress ip) {
  return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) | ((uint32_t)ip[2] << 8) | ip[3];
}
IPAddress liczba_na_ip(uint32_t v) {
  return IPAddress((v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

bool sprobuj_broker(IPAddress ip, int timeout_ms) {
  WiFiClient test;
  if (!test.connect(ip, mqtt_port, timeout_ms)) return false;
  test.stop();

  client.setServer(ip, mqtt_port);
  String clientId = "ESP32-Termometr-" + String(random(0xffff), HEX);
  if (!client.connect(clientId.c_str())) return false;

  pamiec.putUInt("broker", ip_na_liczbe(ip));
  Serial.println("Broker MQTT znaleziony pod adresem: " + ip.toString());
  return true;
}

bool znajdz_broker(bool skanuj) {
  uint32_t zapisany = pamiec.getUInt("broker", 0);
  if (zapisany != 0) {
    Serial.println("Probuje zapamietany adres: " + liczba_na_ip(zapisany).toString());
    if (sprobuj_broker(liczba_na_ip(zapisany), TIMEOUT_ZNANEGO_MS)) return true;
  }

  IPAddress podpowiedz;
  if (podpowiedz.fromString(mqtt_server)) {
    Serial.println("Probuje adres z ustawien: " + podpowiedz.toString());
    if (sprobuj_broker(podpowiedz, TIMEOUT_ZNANEGO_MS)) return true;
  }

  if (!skanuj) return false;

  uint32_t moj_ip  = ip_na_liczbe(WiFi.localIP());
  uint32_t maska   = ip_na_liczbe(WiFi.subnetMask());
  uint32_t brama   = ip_na_liczbe(WiFi.gatewayIP());
  uint32_t siec    = moj_ip & maska;
  uint32_t adresow = ~maska;

  if (adresow > MAKS_ADRESOW_SKANU) {
    Serial.println("Siec za duza do skanowania - ustaw IP serwera w menu konfiguracji.");
    return false;
  }

  Serial.println("Skanuje podsiec " + liczba_na_ip(siec).toString() + " w poszukiwaniu brokera...");
  for (uint32_t h = 1; h < adresow; h++) {
    if (WiFi.status() != WL_CONNECTED) return false;
    if (boot_wcisniety()) return false;
    uint32_t kandydat = siec | h;
    if (kandydat == moj_ip || kandydat == brama) continue;
    digitalWrite(PIN_LED, (h / 4) % 2);
    if (sprobuj_broker(liczba_na_ip(kandydat), TIMEOUT_SKANU_MS)) {
      digitalWrite(PIN_LED, LOW);
      return true;
    }
  }
  digitalWrite(PIN_LED, LOW);

  Serial.println("Nie znaleziono brokera w podsieci.");
  return false;
}

void odbierz_wiadomosc_mqtt(char* topic, byte* payload, unsigned int length) {
  Serial.print("Odebrano wiadomosc z tematu: ");
  Serial.println(topic);
  if (strcmp(topic, TEMAT_ZADANIE_POMIARU) == 0) {
    pomiar_na_zadanie = true;
  }
}

bool polacz_wifi(unsigned long timeout_ms) {
  if (ssid.length() == 0) {
    Serial.println("Brak nazwy sieci WiFi w ustawieniach.");
    return false;
  }
  Serial.print("Laczenie z WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (boot_wcisniety()) return false;
    if (millis() - start >= timeout_ms) {
      Serial.println("\nNie udalo sie polaczyc z WiFi.");
      return false;
    }
    delay(100);
  }
  Serial.println("Polaczono z WiFi! IP: " + WiFi.localIP().toString());
  return true;
}

void po_polaczeniu_mqtt() {
  Serial.println("Polaczono z brokerem MQTT!");
  client.subscribe(TEMAT_ZADANIE_POMIARU);
  Serial.print("Zasubskrybowano: ");
  Serial.println(TEMAT_ZADANIE_POMIARU);
}

void polacz_mqtt() {
  while (!client.connected()) {
    if (WiFi.status() != WL_CONNECTED) return;

    Serial.println("Laczenie z brokerem MQTT...");
    if (znajdz_broker(true)) {
      po_polaczeniu_mqtt();
    } else {
      Serial.print("Blad, rc=");
      Serial.print(client.state());
      Serial.println(" ponowna proba za 3 sekundy");
      delay(3000);
    }
  }
}

bool menu_zapisano = false;

void po_zapisie_menu() {
  menu_zapisano = true;
}

void uruchom_menu_konfiguracji() {
  Serial.println("=== Uruchamiam menu konfiguracji ===");
  Serial.printf("Polacz sie z siecia \"%s\" i otworz http://10.0.0.1\n", NAZWA_SIECI_AP);
  WiFi.disconnect();

  WiFiManager wm;
  char port_tekst[6];
  snprintf(port_tekst, sizeof(port_tekst), "%d", mqtt_port);

  WiFiManagerParameter pole_serwer("mqtt", "IP serwera MQTT (puste = szukaj automatycznie)", mqtt_server.c_str(), 40);
  WiFiManagerParameter pole_port("port", "Port MQTT", port_tekst, 5);
  wm.addParameter(&pole_serwer);
  wm.addParameter(&pole_port);

  wm.setTitle("Perun - termometr");
  std::vector<const char*> menu = {"wifi", "exit"};
  wm.setMenu(menu);
  wm.setAPStaticIPConfig(IPAddress(10, 0, 0, 1), IPAddress(10, 0, 0, 1), IPAddress(255, 255, 255, 0));
  wm.setBreakAfterConfig(true);
  wm.setSaveConfigCallback(po_zapisie_menu);
  wm.setConfigPortalTimeout(TIMEOUT_MENU_S);
  wm.setConfigPortalBlocking(false);

  wm.startConfigPortal(NAZWA_SIECI_AP, HASLO_SIECI_AP);

  while (true) {
    wm.process();
    digitalWrite(PIN_LED, (millis() / 250) % 2);

    if (menu_zapisano) {
      int nowy_port = atoi(pole_port.getValue());
      if (nowy_port <= 0 || nowy_port > 65535) nowy_port = DOMYSLNY_PORT_MQTT;
      zapisz_ustawienia(wm.getWiFiSSID(), wm.getWiFiPass(), String(pole_serwer.getValue()), nowy_port);
      Serial.println("Restart z nowymi ustawieniami...");
      delay(1000);
      ESP.restart();
    }

    if (!wm.getConfigPortalActive()) {
      Serial.println("Menu nieuzywane - restart i ponowne proby polaczenia.");
      delay(500);
      ESP.restart();
    }
    delay(10);
  }
}

void polaczenie_startowe() {

  digitalWrite(PIN_LED, HIGH);
  unsigned long start = millis();
  while (millis() - start < OKNO_BOOT_MS && !boot_wcisniety()) delay(20);
  digitalWrite(PIN_LED, LOW);

  bool skan_wykonany = false;

  for (int proba = 1; proba <= PROBY_PRZED_MENU && !wymus_menu; proba++) {
    Serial.printf("--- Proba polaczenia %d/%d ---\n", proba, PROBY_PRZED_MENU);

    if (WiFi.status() == WL_CONNECTED || polacz_wifi(TIMEOUT_WIFI_MS)) {
      bool skanuj = (proba >= 2) && !skan_wykonany;
      if (znajdz_broker(skanuj)) {
        po_polaczeniu_mqtt();
        return;
      }
      if (skanuj) skan_wykonany = true;
    } else if (ssid.length() == 0) {
      break;
    }
    for (int i = 0; i < 20 && !boot_wcisniety(); i++) delay(100);
  }

  if (wymus_menu) Serial.println("Wcisnieto BOOT - otwieram menu.");
  uruchom_menu_konfiguracji();
}

void wyslij_pomiar() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);

  char payload[100];
  snprintf(payload, sizeof(payload), "{\"temperature\": %.2f, \"humidity\": %.2f}",
           temp.temperature, humidity.relative_humidity);

  Serial.print("Wysylanie do MQTT: ");
  Serial.println(payload);
  client.publish(TEMAT_POMIAR, payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  digitalWrite(PIN_LED, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  while (!aht.begin()) {
    Serial.println("Blad: Nie znaleziono czujnika AHT20! Ponowna proba za 2 s...");
    for (int i = 0; i < 10; i++) { digitalWrite(PIN_LED, i % 2); delay(200); }
  }
  Serial.println("AHT20 wykryty!");

  pamiec.begin("perun", false);
  wczytaj_ustawienia();

  client.setSocketTimeout(2);
  client.setCallback(odbierz_wiadomosc_mqtt);

  polaczenie_startowe();
  tryb_startowy = false;

  wyslij_pomiar();
  ostatni_pomiar = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Utracono WiFi - ponowne laczenie...");
    WiFi.disconnect();
    if (!polacz_wifi(TIMEOUT_WIFI_MS)) return;
  }

  if (!client.connected()) {
    polacz_mqtt();
  }
  client.loop();

  unsigned long teraz = millis();
  if (pomiar_na_zadanie || teraz - ostatni_pomiar >= INTERWAL_POMIARU_MS) {
    pomiar_na_zadanie = false;
    ostatni_pomiar = teraz;
    wyslij_pomiar();
  }
}
