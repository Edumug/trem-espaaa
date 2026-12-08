/*
  Trem Automático - ESP32 + Firebase Realtime Database
  Sensores: Parada 1 GPIO 25 | Parada 2 GPIO 27 | Motor GPIO 18
  Instale a biblioteca "Firebase ESP Client" (Mobizt) pela Library Manager.
  Preencha Wi-Fi e usuário/senha do Firebase antes de gravar.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>
#include <time.h>

#define WIFI_SSID       "EduardoAM"
#define WIFI_PASSWORD   "eduardo1234"
#define API_KEY         "AIzaSyC7xPocXD14A96TJV0scibyy3SBc8MV3wg"
#define DATABASE_URL    "https://senai-23-10-2026-default-rtdb.firebaseio.com"

const int SENSOR1 = 25;
const int SENSOR2 = 27;
const int MOTOR = 18;

// false = PNP ativo em HIGH; true = NPN ativo em LOW
const bool SENSOR_NPN = false;
// Seu módulo do motor liga com LOW
const bool ATIVO_EM_LOW = true;

const unsigned long INTERVALO_CONSULTA = 1000;  // ms, só enquanto parado

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool ultimo1 = false;
bool ultimo2 = false;
bool primeiroEnvio = true;
bool motorLigado = false;
unsigned long ultimaConsulta = 0;

bool detectado(int pino) {
  int leitura = digitalRead(pino);
  return SENSOR_NPN ? (leitura == LOW) : (leitura == HIGH);
}

void motor(bool ligado) {
  bool nivel = ATIVO_EM_LOW ? !ligado : ligado;
  digitalWrite(MOTOR, nivel ? HIGH : LOW);
  motorLigado = ligado;
  Serial.println(ligado ? "Motor: LIGADO" : "Motor: PARADO");
}

bool enviarEstado(const char* caminho, bool valor, const char* caminhoTempo) {
  if (!Firebase.ready()) return false;
  bool ok = Firebase.RTDB.setBool(&fbdo, caminho, valor);
  if (!ok) {
    Serial.printf("Erro ao gravar %s: %s\n", caminho, fbdo.errorReason().c_str());
    return false;
  }
  time_t agora = time(nullptr);
  if (agora > 100000) {
    Firebase.RTDB.setDouble(&fbdo, caminhoTempo, (double)agora * 1000.0);
  }
  return true;
}

void publicarSensores(bool s1, bool s2) {
  enviarEstado("/sensores/parada1/detectado", s1, "/sensores/parada1/atualizadoEm");
  enviarEstado("/sensores/parada2/detectado", s2, "/sensores/parada2/atualizadoEm");
}

void publicarStatus(const char* status) {
  if (!Firebase.ready()) return;
  Firebase.RTDB.setString(&fbdo, "/trem/status", status);
}

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR1, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);
  pinMode(SENSOR2, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);

  // Motor começa desligado, sem pulso indevido no pino
  digitalWrite(MOTOR, ATIVO_EM_LOW ? HIGH : LOW);
  pinMode(MOTOR, OUTPUT);
  motorLigado = false;

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado.");

  configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  ultimo1 = detectado(SENSOR1);
  ultimo2 = detectado(SENSOR2);
  Serial.println("Monitoramento iniciado. Motor parado, aguardando 'Iniciar' no site.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    return;
  }

  bool s1 = detectado(SENSOR1);
  bool s2 = detectado(SENSOR2);

  bool mudou1 = s1 != ultimo1;
  bool mudou2 = s2 != ultimo2;

  // Nova detecção = sensor passou de livre para detectado
  bool novo1 = s1 && !ultimo1;
  bool novo2 = s2 && !ultimo2;

  ultimo1 = s1;
  ultimo2 = s2;

  if (mudou1) Serial.println(s1 ? "Parada 1: DETECTADO" : "Parada 1: livre");
  if (mudou2) Serial.println(s2 ? "Parada 2: DETECTADO" : "Parada 2: livre");

  // Sensor detectou: para o motor PRIMEIRO, só depois fala com o Firebase
  bool parou = false;
  if (motorLigado && (novo1 || novo2)) {
    motor(false);
    parou = true;
  }

  // Primeira publicação, ou mudança nos sensores
  if (Firebase.ready() && (primeiroEnvio || mudou1 || mudou2 || parou)) {
    publicarSensores(s1, s2);
    if (primeiroEnvio) {
      Firebase.RTDB.setBool(&fbdo, "/trem/iniciar", false);
      publicarStatus("parado");
      primeiroEnvio = false;
    } else if (parou) {
      Firebase.RTDB.setBool(&fbdo, "/trem/iniciar", false);
      Firebase.RTDB.setInt(&fbdo, "/trem/parada", novo1 ? 1 : 2);
      publicarStatus("parado");
    }
  }

  // Parado: consulta se o usuário apertou "Iniciar" no site
  if (!motorLigado && !primeiroEnvio && Firebase.ready() &&
      millis() - ultimaConsulta >= INTERVALO_CONSULTA) {
    ultimaConsulta = millis();
    if (Firebase.RTDB.getBool(&fbdo, "/trem/iniciar") && fbdo.boolData()) {
      motor(true);
      Firebase.RTDB.setBool(&fbdo, "/trem/iniciar", false);
      publicarStatus("andando");
    }
  }

  delay(20);
}