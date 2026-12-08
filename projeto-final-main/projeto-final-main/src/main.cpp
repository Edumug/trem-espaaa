/*
  Trem Automático - ESP32 + Firebase Realtime Database (REST, sem biblioteca)
  Somente sensores: Parada 1 GPIO 25 | Parada 2 GPIO 27
*/
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <time.h>

#define WIFI_SSID       "EduardoAM"
#define WIFI_PASSWORD   "eduardo1234"
#define DATABASE_URL    "https://senai-23-10-2026-default-rtdb.firebaseio.com"
// Opcional: segredo do banco. Deixe "" se as regras estiverem abertas para teste.
#define DB_SECRET       ""

const int SENSOR1 = 25;
const int SENSOR2 = 27;

// false = PNP ativo em HIGH; true = NPN ativo em LOW
const bool SENSOR_NPN = false;

bool ultimo1 = false;
bool ultimo2 = false;
bool pendente1 = true;   // precisa publicar o estado do sensor 1
bool pendente2 = true;   // precisa publicar o estado do sensor 2

bool detectado(int pino) {
  int leitura = digitalRead(pino);
  return SENSOR_NPN ? (leitura == LOW) : (leitura == HIGH);
}

// ---------- Firebase (REST) ----------
String montarUrl(const String& caminho) {
  String url = String(DATABASE_URL) + caminho + ".json";
  if (String(DB_SECRET).length() > 0) url += "?auth=" + String(DB_SECRET);
  return url;
}

bool firebaseEnviar(const char* metodo, const String& caminho, const String& corpoJson) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(4000);
  if (!http.begin(client, montarUrl(caminho))) return false;
  http.addHeader("Content-Type", "application/json");
  int codigo = http.sendRequest(metodo, corpoJson);
  http.end();
  if (codigo != 200) {
    Serial.printf("Erro %s %s: %d\n", metodo, caminho.c_str(), codigo);
    return false;
  }
  return true;
}

String agoraMs() {
  time_t agora = time(nullptr);
  if (agora < 100000) return "null";  // NTP ainda não sincronizou
  char buf[24];
  snprintf(buf, sizeof(buf), "%lld", (long long)agora * 1000LL);
  return String(buf);
}

// Formato que o site lê: { detectado: bool, atualizadoEm: ms }
bool publicarSensor(const char* caminho, bool valor) {
  String corpo = String("{\"detectado\":") + (valor ? "true" : "false") +
                 ",\"atualizadoEm\":" + agoraMs() + "}";
  return firebaseEnviar("PATCH", caminho, corpo);
}

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR1, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);
  pinMode(SENSOR2, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);  // menos pico de corrente (ajuda no brownout)
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado.");

  configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  ultimo1 = detectado(SENSOR1);
  ultimo2 = detectado(SENSOR2);
  Serial.println("Monitoramento iniciado.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(1000);
    return;
  }

  bool s1 = detectado(SENSOR1);
  bool s2 = detectado(SENSOR2);

  if (s1 != ultimo1) {
    Serial.println(s1 ? "Parada 1: DETECTADO" : "Parada 1: livre");
    ultimo1 = s1;
    pendente1 = true;
  }
  if (s2 != ultimo2) {
    Serial.println(s2 ? "Parada 2: DETECTADO" : "Parada 2: livre");
    ultimo2 = s2;
    pendente2 = true;
  }

  // Se o envio falhar, continua pendente e tenta de novo na próxima volta
  if (pendente1) pendente1 = !publicarSensor("/sensores/parada1", ultimo1);
  if (pendente2) pendente2 = !publicarSensor("/sensores/parada2", ultimo2);

  delay(50);
}