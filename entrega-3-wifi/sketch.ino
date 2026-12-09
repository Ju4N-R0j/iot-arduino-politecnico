/*
  ============================================================================
  Entrega final - Internet de las Cosas (Politecnico Grancolombiano)
  Comunicacion Wi-Fi y envio de datos por IP con un microcontrolador
  Autor: Juan Camilo Rojas Rojas
  Placa: ESP32 DevKit V1 (simulado en Wokwi)
  ============================================================================

  Por que ESP32 y no ESP8266:
    Wokwi no incluye la miniplaca ESP8266. El ESP32 es de la misma familia
    (Espressif), trae Wi-Fi 802.11 b/g/n integrado y se programa con el mismo
    entorno de Arduino, asi que el codigo y la logica son practicamente iguales.

  Que hace:
    1. Se conecta a la red Wi-Fi "Wokwi-GUEST" (red simulada con salida a
       internet) y muestra la IP asignada, la puerta de enlace, el DNS y el RSSI.
    2. Cada 2 segundos lee temperatura y humedad del sensor DHT22.
    3. Decide el estado: NORMAL si 18 <= T <= 30 C y H <= 70 %, si no ALERTA.
       LED verde = normal, LED rojo = alerta.
    4. Envia los datos en formato JSON por HTTP POST (TCP/IP, puerto 80) al
       servidor de pruebas httpbin.org, que devuelve una copia de lo recibido.
    5. Verifica que el servidor recibio el mismo dato (eco) y muestra en el
       monitor serial el codigo HTTP, la latencia y los contadores.

  Conexiones:
    DHT22  VCC -> 3V3, GND -> GND, SDA -> GPIO15
    LED verde (+ 220 ohm) -> GPIO26
    LED rojo  (+ 220 ohm) -> GPIO27
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <DHTesp.h>

// ---------------- Configuracion ----------------
const char *WIFI_SSID     = "Wokwi-GUEST";   // red abierta del simulador
const char *WIFI_PASSWORD = "";
const int   WIFI_CANAL    = 6;               // canal fijo: conecta mas rapido en Wokwi

const char *SERVIDOR_URL  = "http://httpbin.org/post";   // servidor de eco
const unsigned long INTERVALO_MS = 2000;     // tiempo entre envios

const int PIN_DHT       = 15;
const int PIN_LED_VERDE = 26;
const int PIN_LED_ROJO  = 27;

// Umbrales del estado normal
const float T_MIN = 18.0, T_MAX = 30.0, H_MAX = 70.0;

DHTesp dht;

// ---------------- Contadores ----------------
unsigned long muestra = 0;
unsigned long enviosOk = 0, enviosFallidos = 0, ecosOk = 0;
unsigned long tUltimoEnvio = 0;

// Conecta al Wi-Fi y muestra los datos de la red. Devuelve true si conecto.
bool conectarWiFi() {
  Serial.print("Conectando a la red Wi-Fi \"");
  Serial.print(WIFI_SSID);
  Serial.print("\"");
  unsigned long t0 = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CANAL);
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No se pudo conectar al Wi-Fi (tiempo agotado).");
    return false;
  }
  Serial.println("Wi-Fi conectado en " + String(millis() - t0) + " ms");
  Serial.println("  IP asignada por DHCP : " + WiFi.localIP().toString());
  Serial.println("  Mascara de subred    : " + WiFi.subnetMask().toString());
  Serial.println("  Puerta de enlace     : " + WiFi.gatewayIP().toString());
  Serial.println("  Servidor DNS         : " + WiFi.dnsIP().toString());
  Serial.println("  MAC del ESP32        : " + WiFi.macAddress());
  Serial.println("  RSSI                 : " + String(WiFi.RSSI()) + " dBm");
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);
  dht.setup(PIN_DHT, DHTesp::DHT22);

  Serial.println("Entrega final IoT - ESP32 + DHT22 + Wi-Fi + HTTP");
  conectarWiFi();
  Serial.println("muestra;t_ms;temp_C;hum_pct;estado;http;latencia_ms;bytes_resp;eco;ok;fallidos");
}

// Envia un JSON por HTTP POST y valida el eco del servidor
void enviarDatos(float temp, float hum, const char *estado) {
  // Armar el mensaje JSON a mano (sin librerias extra)
  String json = "{\"dispositivo\":\"esp32-wokwi\",\"muestra\":" + String(muestra) +
                ",\"temperatura\":" + String(temp, 1) +
                ",\"humedad\":" + String(hum, 1) +
                ",\"estado\":\"" + String(estado) + "\"}";

  HTTPClient http;
  http.begin(SERVIDOR_URL);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(8000);

  unsigned long t0 = millis();
  int codigo = http.POST(json);            // codigo HTTP (200 = OK) o error negativo
  unsigned long latencia = millis() - t0;

  String respuesta = (codigo > 0) ? http.getString() : "";
  http.end();

  // El servidor devuelve el JSON recibido; se busca la misma temperatura
  bool eco = respuesta.indexOf("\"temperatura\": " + String(temp, 1)) >= 0;

  if (codigo == 200) enviosOk++; else enviosFallidos++;
  if (eco) ecosOk++;

  Serial.println(String(muestra) + ";" + String(millis()) + ";" + String(temp, 1) + ";" +
                 String(hum, 1) + ";" + estado + ";" + String(codigo) + ";" +
                 String(latencia) + ";" + String(respuesta.length()) + ";" +
                 (eco ? "si" : "no") + ";" + String(enviosOk) + ";" + String(enviosFallidos));
}

void loop() {
  delay(10);   // pausa corta: deja libre la CPU y acelera la simulacion en Wokwi
  if (millis() - tUltimoEnvio < INTERVALO_MS && tUltimoEnvio != 0) return;
  tUltimoEnvio = millis();

  // Si se perdio la conexion, se intenta de nuevo antes de enviar
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Conexion Wi-Fi perdida, reconectando...");
    if (!conectarWiFi()) return;
  }

  TempAndHumidity datos = dht.getTempAndHumidity();
  if (isnan(datos.temperature) || isnan(datos.humidity)) {
    Serial.println("Error leyendo el DHT22");
    return;
  }
  muestra++;

  bool normal = datos.temperature >= T_MIN && datos.temperature <= T_MAX &&
                datos.humidity <= H_MAX;
  digitalWrite(PIN_LED_VERDE, normal ? HIGH : LOW);
  digitalWrite(PIN_LED_ROJO,  normal ? LOW : HIGH);

  enviarDatos(datos.temperature, datos.humidity, normal ? "NORMAL" : "ALERTA");
}
