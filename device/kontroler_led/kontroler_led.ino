#include <WiFi.h>
#include <PubSubClient.h>
#include <FastLED.h>
#include <ArduinoJson.h>
#include <Preferences.h>   // zapisuje ustawienia w pamięci płytki, żeby przetrwały wyłączenie prądu
#include <WiFiManager.h>

// --- PASEK LED ---
#define PIN_DO_STEROWANIA 16
#define LICZBA_WSZYSTKICH_DIOD 15
#define BAZOWA_JASNOSC 76 // około 30% pełnej jasności (255)

// --- WIFI I MQTT ---
// Po zmianie konfiguracji domyślne wartości nie są używane
const char* DOMYSLNE_SSID        = "Galaxy S96826";
const char* DOMYSLNE_HASLO       = "zetp7862";
const char* DOMYSLNY_SERWER_MQTT = "10.63.113.8";
const int   DOMYSLNY_PORT_MQTT   = 1883;
const char* mqtt_topic  = "server/light/switch";

// Ustawienia, z których płytka faktycznie korzysta. Wczytane z pamięci w setup().
String ssid;
String password;
String mqtt_server;
int    mqtt_port;

// --- MENU KONFIGURACJI ---
// Gdy płytka nie może się połączyć, sama tworzy sieć WiFi, do której wchodzisz z telefonu.
const char* NAZWA_SIECI_AP   = "Perun-LED";
const char* HASLO_SIECI_AP   = "Student1";
const int   PROBY_PRZED_MENU = 5;
const unsigned long TIMEOUT_WIFI_MS = 10000;
const int   TIMEOUT_MENU_S   = 180;

// --- STAN PASKA ---
enum TrybSwiecenia {
  TRYB_STATIC,
  TRYB_RAINBOW,
  TRYB_PULSE
};

// Tak pasek świeci zaraz po podłączeniu do prądu: włączony, na biało, bez animacji
bool czy_wlaczone = true;
TrybSwiecenia aktualny_tryb = TRYB_STATIC;
uint8_t kolor_r = 255;
uint8_t kolor_g = 255;
uint8_t kolor_b = 255;

// --- DO ANIMACJI ---
CRGB tablica_z_diodami[LICZBA_WSZYSTKICH_DIOD];
uint8_t przesuniecie_kolorow_teczy = 0;
unsigned long ostatni_czas_animacji = 0;

WiFiClient espClient;
PubSubClient client(espClient);

// ===================== ZAPAMIĘTYWANIE USTAWIEŃ =====================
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
  pamiec.remove("broker");   // skoro sieć się zmieniła, stary adres brokera pewnie już nie zadziała
  Serial.println("Zapisano nowe ustawienia w pamieci plytki.");
}

// ===================== SZUKANIE BROKERA =====================
// Hotspot w telefonie przy każdym włączeniu daje inne adresy, więc laptop z brokerem
// raz ma jeden adres, raz inny. Dlatego płytka szuka go po kolei:
//   1. pod adresem, który zadziałał ostatnio (pamięta go nawet po restarcie),
//   2. pod adresem z ustawień,
//   3. a jak to nie pomoże, sprawdza wszystkie adresy w sieci (od .1 do .254).
// Jak już go znajdzie, zapamiętuje adres i następnym razem łączy się od razu.

const int  TIMEOUT_SKANU_MS     = 150;   // ile czekamy na odpowiedź od jednego adresu
const uint32_t MAKS_ADRESOW_SKANU = 1024; // dużych sieci nie przeszukujemy, trwałoby to wieki

// Zamiana adresu IP na zwykłą liczbę i z powrotem, żeby dało się łatwo przejść pętlą po całej sieci
uint32_t ip_na_liczbe(IPAddress ip) {
  return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) | ((uint32_t)ip[2] << 8) | ip[3];
}
IPAddress liczba_na_ip(uint32_t v) {
  return IPAddress((v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

// Sprawdza, czy pod tym adresem jest broker, i jeśli tak, od razu się z nim łączy
bool sprobuj_broker(IPAddress ip) {
  // czy ktoś odpowiada na tym porcie
  WiFiClient test;
  if (!test.connect(ip, mqtt_port, TIMEOUT_SKANU_MS)) return false;
  test.stop();

  // Ktoś odpowiada, ale to jeszcze nie znaczy, że to broker MQTT. Próbujemy się połączyć.
  client.setServer(ip, mqtt_port);
  String clientId = "ESP32-LED-" + String(random(0xffff), HEX);
  if (!client.connect(clientId.c_str())) return false;

  pamiec.putUInt("broker", ip_na_liczbe(ip));   // zapamiętujemy
  Serial.println("Broker MQTT znaleziony pod adresem: " + ip.toString());
  return true;
}

// Szuka brokera w kolejności opisanej wyżej. Przeszukiwanie całej sieci robimy tylko, gdy skanuj = true.
bool znajdz_broker(bool skanuj) {
  // 1. Adres, który zadziałał ostatnio
  uint32_t zapisany = pamiec.getUInt("broker", 0);
  if (zapisany != 0) {
    Serial.println("Probuje zapamietany adres: " + liczba_na_ip(zapisany).toString());
    if (sprobuj_broker(liczba_na_ip(zapisany))) return true;
  }

  // 2. Adres wpisany w ustawieniach
  IPAddress podpowiedz;
  if (podpowiedz.fromString(mqtt_server)) {
    Serial.println("Probuje adres z ustawien: " + podpowiedz.toString());
    if (sprobuj_broker(podpowiedz)) return true;
  }

  if (!skanuj) return false;

  // 3. Przeszukujemy całą sieć
  uint32_t moj_ip  = ip_na_liczbe(WiFi.localIP());
  uint32_t maska   = ip_na_liczbe(WiFi.subnetMask());
  uint32_t brama   = ip_na_liczbe(WiFi.gatewayIP());
  uint32_t siec    = moj_ip & maska;
  uint32_t adresow = ~maska;   // ile adresów jest w sieci, dla zwykłej domowej sieci wychodzi 255

  if (adresow > MAKS_ADRESOW_SKANU) {
    Serial.println("Siec za duza do skanowania - ustaw IP serwera w menu konfiguracji.");
    return false;
  }

  Serial.println("Skanuje podsiec " + liczba_na_ip(siec).toString() + " w poszukiwaniu brokera...");
  for (uint32_t h = 1; h < adresow; h++) {
    if (WiFi.status() != WL_CONNECTED) return false;   // WiFi zerwało się w trakcie, zakończenie szukania
    uint32_t kandydat = siec | h;
    if (kandydat == moj_ip || kandydat == brama) continue;  
    if (sprobuj_broker(liczba_na_ip(kandydat))) return true;
  }

  Serial.println("Nie znaleziono brokera w podsieci.");
  return false;
}

// --- ODBIERANIE WIADOMOŚCI Z MQTT ---
void odbierz_wiadomosc_mqtt(char* topic, byte* payload, unsigned int length) {
  Serial.print("Odebrano wiadomosc z tematu: ");
  Serial.println(topic);

  Serial.println();
  Serial.print("Surowa wiadomosc: ");
  Serial.write(payload, length);
  Serial.println();

  // Rozbieramy JSON-a na części
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, payload, length);

  if (error) {
    Serial.print("Blad parsowania JSON: ");
    Serial.println(error.c_str());
    return;
  }

  // off/on
  if (!doc["state"].isNull()) {
    String stan = doc["state"].as<String>();
    stan.toUpperCase();
    if (stan == "ON" || stan == "SET_ON") {
      czy_wlaczone = true;
    } else if (stan == "OFF" || stan == "SET_OFF") {
      czy_wlaczone = false;
    }
  }

  // tryb
  if (!doc["type"].isNull()) {
    String typ = doc["type"].as<String>();
    typ.toLowerCase();
    if (typ == "rainbow") {
      aktualny_tryb = TRYB_RAINBOW;
    } else if (typ == "pulse") {
      aktualny_tryb = TRYB_PULSE;
    } else if (typ == "solid") {
      aktualny_tryb = TRYB_STATIC;
    }
  }

  // Kolor
  if (!doc["R"].isNull()) kolor_r = constrain(doc["R"].as<int>(), 0, 255);
  if (!doc["G"].isNull()) kolor_g = constrain(doc["G"].as<int>(), 0, 255);
  if (!doc["B"].isNull()) kolor_b = constrain(doc["B"].as<int>(), 0, 255);

  Serial.printf("Nowy stan -> ON: %d | Tryb: %d | R:%d G:%d B:%d\n",
                czy_wlaczone, aktualny_tryb, kolor_r, kolor_g, kolor_b);
}

// --- ŁĄCZENIE Z WIFI ---
// Czeka na połączenie najwyżej timeout_ms. Zwraca true, jak się udało, a false, jak czas minął.
bool polacz_wifi(unsigned long timeout_ms) {
  Serial.print("Laczenie z WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start >= timeout_ms) {  
      Serial.println("\nNie udalo sie polaczyc z WiFi.");
      return false;
    }
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nPolaczono z WiFi! IP: " + WiFi.localIP().toString());
  return true;
}

// Subskrypcja tematu
void po_polaczeniu_mqtt() {
  Serial.println("Polaczono z brokerem MQTT!");
  client.subscribe(mqtt_topic);
  Serial.print("Zasubskrybowano: ");
  Serial.println(mqtt_topic);
}

// --- PONOWNE ŁĄCZENIE Z BROKEREM ---
// Gdy połączenie zerwie się już w trakcie pracy. Płytka próbuje do skutku
// na tych samych ustawieniach (i przeszukuje sieć, gdyby hotspot rozdał nowe adresy).
// Menu konfiguracji się tu nie pokazuje.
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

// ===================== MENU KONFIGURACJI (WiFiManager) =====================
// Pokazuje się tylko zaraz po włączeniu płytki,  dopiero wtedy, gdy kilka prób połączenia się nie uda.
// Należy połączyć się z siecią "Perun-LED" (hasło: Student1)
// http://10.0.0.1. Dopóki menu jest włączone, pasek pulsuje na niebiesko.

bool menu_zapisano = false;

void po_zapisie_menu() {
  menu_zapisano = true;
}

void pulsuj_niebiesko() {
  uint8_t jasnosc = beatsin8(25, 15, BAZOWA_JASNOSC);
  FastLED.setBrightness(jasnosc);
  fill_solid(tablica_z_diodami, LICZBA_WSZYSTKICH_DIOD, CRGB(0, 0, 255));
  FastLED.show();
}

void uruchom_menu_konfiguracji() {
  Serial.println("=== Uruchamiam menu konfiguracji ===");
  Serial.printf("Polacz sie z siecia \"%s\" i otworz http://10.0.0.1\n", NAZWA_SIECI_AP);

  WiFiManager wm;
  char port_tekst[6];
  snprintf(port_tekst, sizeof(port_tekst), "%d", mqtt_port);

  WiFiManagerParameter pole_serwer("mqtt", "IP serwera MQTT (puste = szukaj automatycznie)", mqtt_server.c_str(), 40);
  WiFiManagerParameter pole_port("port", "Port MQTT", port_tekst, 5);
  wm.addParameter(&pole_serwer);
  wm.addParameter(&pole_port);

  wm.setTitle("Perun - kontroler LED");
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
    pulsuj_niebiesko();

    if (menu_zapisano) {
      int nowy_port = atoi(pole_port.getValue());
      if (nowy_port <= 0 || nowy_port > 65535) nowy_port = DOMYSLNY_PORT_MQTT;
      zapisz_ustawienia(wm.getWiFiSSID(), wm.getWiFiPass(), String(pole_serwer.getValue()), nowy_port);
      Serial.println("Restart z nowymi ustawieniami...");
      delay(1000);
      ESP.restart();
    }

    if (!wm.getConfigPortalActive()) {   // nikt nic nie zapisał przez TIMEOUT_MENU_S, więc menu się zamknęło
      Serial.println("Menu nieuzywane - restart i ponowne proby polaczenia.");
      delay(500);
      ESP.restart();
    }
    delay(10);
  }
}

// Pierwsze łączenie po włączeniu płytki. Próbujemy PROBY_PRZED_MENU razy, a jak nic z tego, otwieramy menu.
void polaczenie_startowe() {
  bool skan_wykonany = false;

  for (int proba = 1; proba <= PROBY_PRZED_MENU; proba++) {
    Serial.printf("--- Proba polaczenia %d/%d ---\n", proba, PROBY_PRZED_MENU);

    if (WiFi.status() == WL_CONNECTED || polacz_wifi(TIMEOUT_WIFI_MS)) {
      if (znajdz_broker(!skan_wykonany)) {
        po_polaczeniu_mqtt();
        return;   // połączone
      }
      skan_wykonany = true;
    }
    delay(2000);
  }

  uruchom_menu_konfiguracji();
}

void setup() {
  Serial.begin(115200);

  FastLED.addLeds<WS2812B, PIN_DO_STEROWANIA, GRB>(tablica_z_diodami, LICZBA_WSZYSTKICH_DIOD);
  FastLED.setBrightness(BAZOWA_JASNOSC);
  FastLED.clear();
  FastLED.show();

  pamiec.begin("perun", false);   // otwarcie pamięci z zapisanymi ustawieniami
  wczytaj_ustawienia();

  client.setSocketTimeout(2);
  client.setCallback(odbierz_wiadomosc_mqtt);

  polaczenie_startowe();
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

  if (!czy_wlaczone) {
    FastLED.clear();
    FastLED.show();
    return;
  }

  unsigned long aktualny_czas = millis();

  switch (aktualny_tryb) {

    case TRYB_STATIC:
      FastLED.setBrightness(BAZOWA_JASNOSC);
      fill_solid(tablica_z_diodami, LICZBA_WSZYSTKICH_DIOD, CRGB(kolor_r, kolor_g, kolor_b));
      FastLED.show();
      break;

    case TRYB_RAINBOW:
      if (aktualny_czas - ostatni_czas_animacji >= 20) {   // nowa klatka co 20 ms
        ostatni_czas_animacji = aktualny_czas;
        FastLED.setBrightness(BAZOWA_JASNOSC);
        fill_rainbow(tablica_z_diodami, LICZBA_WSZYSTKICH_DIOD, przesuniecie_kolorow_teczy, 255 / LICZBA_WSZYSTKICH_DIOD);
        FastLED.show();
        przesuniecie_kolorow_teczy++; 
      }
      break;

    case TRYB_PULSE:
      if (aktualny_czas - ostatni_czas_animacji >= 20) {
        ostatni_czas_animacji = aktualny_czas;

        uint8_t pulsujaca_jasnosc = beatsin8(25, 15, BAZOWA_JASNOSC);

        FastLED.setBrightness(pulsujaca_jasnosc);
        fill_solid(tablica_z_diodami, LICZBA_WSZYSTKICH_DIOD, CRGB(kolor_r, kolor_g, kolor_b));
        FastLED.show();
      }
      break;
  }
}
