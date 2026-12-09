# Entrega final – Wi-Fi y envío de datos por IP

Nodo IoT con **ESP32** (simulado en Wokwi) que lee un sensor **DHT22**, decide si el estado es NORMAL o ALERTA (LED verde / rojo) y envía cada lectura en **JSON por HTTP POST** a un servidor en internet (`http://httpbin.org/post`), verificando que el servidor devuelva el mismo dato (eco).

**Simulación pública en Wokwi:** <https://wokwi.com/projects/482889274541996033>

> Wokwi no incluye la miniplaca ESP8266, por eso se usó un ESP32 (misma familia Espressif, Wi-Fi 802.11 b/g/n y pila TCP/IP integradas). Con ESP8266 se cambiarían las librerías `WiFi`/`HTTPClient` por `ESP8266WiFi`/`ESP8266HTTPClient`.

## Conexiones

| Elemento | Pin ESP32 |
|---|---|
| DHT22 VCC / GND | 3V3 / GND |
| DHT22 SDA | GPIO15 |
| LED verde (normal) + 220 Ω | GPIO26 |
| LED rojo (alerta) + 220 Ω | GPIO27 |

Estado NORMAL: 18 ≤ T ≤ 30 °C y H ≤ 70 %. Intervalo de envío: 2 s.

## Archivos

- `sketch.ino`, `diagram.json`, `libraries.txt`: proyecto de Wokwi.
- `registros/monitor_serial_2026-12-08.txt`: texto original del monitor serial de la corrida.
- `registros/muestras_2026-12-08.csv`: las 23 muestras en CSV.
- `evidencias/`: capturas de cada estado.
- `figuras/`: diagramas y gráficas del artículo.

## Resultados (corrida del 2026-12-08)

- Conexión a Wokwi-GUEST en 1810 ms; IP 10.10.0.2, máscara 255.255.0.0, puerta de enlace y DNS 10.0.0.1.
- 23 envíos: 23 con HTTP 200, 23 con eco correcto, 0 fallidos.
- Latencia HTTP: mínima 143 ms, mediana 446 ms, promedio 476,5 ms, máxima 1830 ms.

| Muestras | DHT22 | Estado esperado | Resultado |
|---|---|---|---|
| 1–7 | 24 °C / 45 % | NORMAL | Cumple |
| 8–12 | 35 °C / 45 % | ALERTA (temperatura) | Cumple |
| 13–18 | 24 °C / 80 % | ALERTA (humedad) | Cumple |
| 19–23 | 22,5 °C / 55 % | NORMAL | Cumple |
