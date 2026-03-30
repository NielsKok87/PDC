# ⚙️ Configuratie & Finetuning

## Sensor Kalibratie

### Afstand Limieten Aanpassen

In [src/receiver.cpp](src/receiver.cpp), JavaScript sectie (~regel 370):

```javascript
// Pas deze waardes aan naar jouw voorkeur
if (dist < 20) {              // GEVAAR drempel (in cm)
    element.className = 'sensor danger';
    dangerSensors.push(sensor.name);
} else if (dist < 50) {       // WAARSCHUWING drempel (in cm)
    element.className = 'sensor warning';
} else {                       // VEILIG
    element.className = 'sensor';
}
```

**Voorbeelden voor verschillende scenario's:**

**Auto (standaard):**
```javascript
if (dist < 20) {        // Zeer dichtbij - STOP!
if (dist < 50) {        // Voorzichtig
```

**Vrachtwagen/Camper:**
```javascript
if (dist < 40) {        // Meer ruimte nodig
if (dist < 100) {       // Vroeger waarschuwen
```

**Precisie parkeren:**
```javascript
if (dist < 10) {        // Dichter bij mogen
if (dist < 30) {        // Eerder waarschuwen
```

### Audio Pieptoon Aanpassen

Ook in [src/receiver.cpp](src/receiver.cpp), JavaScript (~regel 260):

```javascript
function updateBeep(minDistance) {
    if (minDistance < 20) {
        // Interval (ms) en frequentie (Hz) aanpassen
        beepInterval = setInterval(() => playBeep(1000, 0.1), 200);
        //                                    freq^    ^dur  ^interval
    }
}
```

**Parameters:**
- **Frequentie**: 600-1000 Hz (hoger = scherpere toon)
- **Duur**: 0.05-0.2 seconden (korter = meer staccato)
- **Interval**: 100-1000 ms (korter = urgenter)

**Voorbeelden:**

**Agressievere waarschuwing:**
```javascript
beepInterval = setInterval(() => playBeep(1200, 0.05), 100);  // Snel en hoog
```

**Subtielere waarschuwing:**
```javascript
beepInterval = setInterval(() => playBeep(500, 0.15), 800);   // Laag en rustig
```

## WiFi Instellingen

### AP Configuratie

In [src/receiver.cpp](src/receiver.cpp), top van bestand:

```cpp
const char* ssid = "PDC-System";      // WiFi naam (max 31 tekens)
const char* password = "12345678";     // Wachtwoord (min 8, max 63 tekens)
```

### Static IP Aanpassen

Standaard IP is 192.168.4.1. Om te wijzigen, voeg toe na `WiFi.softAP()`:

```cpp
IPAddress local_IP(192, 168, 4, 1);      // Pas laatste cijfer aan
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WiFi.softAPConfig(local_IP, gateway, subnet);
```

## Sensor Update Frequentie

### Sender Meetfrequentie

In [src/sender.cpp](src/sender.cpp), einde van loop():

```cpp
delay(200);  // Meet elke 200ms = 5x per seconde
```

**Aanbevolen waardes:**
- **100ms (10 Hz)**: Zeer responsief, meer stroomverbruik
- **200ms (5 Hz)**: Standaard, goede balans
- **500ms (2 Hz)**: Zuiniger, langzamere respons
- **1000ms (1 Hz)**: Zeer zuinig, alleen voor statische situaties

⚠️ **LET OP**: Verlaag ook de delay tussen individuele sensormetingen evenredig!

```cpp
sensorReadings.distance1 = measureDistance(TRIG_PIN_1, ECHO_PIN_1);
delay(60);  // Proportioneel aanpassen met hoofdfrequentie
```

## Sensor Range & Timeout

### Maximum Detectie Afstand

In [src/sender.cpp](src/sender.cpp), functie `measureDistance()`:

```cpp
long duration = pulseIn(echoPin, HIGH, 30000);
//                                      ^
//                                      timeout in microseconds
```

**Berekening:**
- `30000 µs = 30 ms` → max ~5 meter detectie
- `60000 µs = 60 ms` → max ~10 meter detectie
- Formule: `timeout (µs) = afstand (cm) × 58`

**Voorbeeld voor 3 meter max:**
```cpp
long duration = pulseIn(echoPin, HIGH, 17400);  // 3m × 580 = 17400µs
```

⚠️ Langere timeout = langzamere respons als geen object gedetecteerd wordt!

## Visuele Interface Aanpassingen

### Kleuren Aanpassen

In [src/receiver.cpp](src/receiver.cpp), CSS sectie:

```css
.sensor {
    background: #00ff00;  /* Groen - veilig */
}
.sensor.warning {
    background: #ffaa00;  /* Oranje - waarschuwing */
}
.sensor.danger {
    background: #ff0000;  /* Rood - gevaar */
}
```

### Auto Grootte/Vorm

```css
#car {
    width: 200px;         /* Breedte van auto visueel */
    height: 350px;        /* Lengte van auto visueel */
    border-radius: 50px;  /* Afronding hoeken */
}
```

## Stroombesparende Opties

### Verlaag Transmissie Power

In [src/sender.cpp](src/sender.cpp), na `WiFi.mode(WIFI_STA)`:

```cpp
WiFi.mode(WIFI_STA);
esp_wifi_set_max_tx_power(8);  // Waarde: 8-84 (2-20 dBm)
                                // Lager = korter bereik, minder stroom
```

### Deep Sleep tussen Metingen

Voor battery powered gebruik, vervang delay in sender loop():

```cpp
// Vervang: delay(200);
// Door:
esp_sleep_enable_timer_wakeup(200000);  // 200ms in microseconden
esp_light_sleep_start();                 // Light sleep (behoud verbinding)
```

## ESP-NOW Optimalisaties

### Gebruik Long Range Mode

In [src/sender.cpp](src/sender.cpp), na `esp_now_init()`:

```cpp
if (esp_now_init() == ESP_OK) {
    // Long Range mode (meer bereik, langzamer)
    esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);
}
```

⚠️ Beide ESP32's moeten LR mode ondersteunen en gebruiken!

### Specifiek MAC Adres (Beste Performance)

Vind MAC adres van receiver via serial monitor, update in sender.cpp:

```cpp
// Vervang broadcast:
uint8_t receiverAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Door specifiek adres:
uint8_t receiverAddress[] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x56};
//                            ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//                            Vul in met MAC van jouw receiver
```

## WebSocket Buffer Size

Voor meerdere clients of snellere updates, in receiver.cpp:

```cpp
AsyncWebSocket ws("/ws");
// Voeg toe in setup():
ws.setCloseClientOnQueueFull(false);
```

## Data Compressie (Geavanceerd)

Voor battery/bandwidth besparing, gebruik integers in plaats van floats:

**sender.cpp:**
```cpp
typedef struct sensor_data {
    uint16_t distance1;  // 0-65535 mm (ipv float cm)
    uint16_t distance2;
    uint16_t distance3;
    uint16_t distance4;
    uint32_t timestamp;
} sensor_data;

// In loop:
sensorReadings.distance1 = (uint16_t)(measureDistance(...) * 10);  // cm → mm
```

**receiver.cpp:**
```cpp
// Zelfde struct definitie
// Bij verwerken:
float distInCm = lastReadings.distance1 / 10.0;  // mm → cm
```

**Voordeel:** 20 bytes → 12 bytes per packet (-40% data!)

## Multi-Sensor Modes

### Selectieve Sensoren Activeren

In sender.cpp, voeg configuratie toe:

```cpp
const bool SENSOR_ENABLED[4] = {true, true, false, true};  // Voor, Rechts, Links (uit), Achter

// In loop:
if (SENSOR_ENABLED[0]) {
    sensorReadings.distance1 = measureDistance(TRIG_PIN_1, ECHO_PIN_1);
} else {
    sensorReadings.distance1 = -1;  // Disabled
}
```

## Debugging Opties

### Verbose Logging (Sender)

```cpp
#define DEBUG_MODE 1  // Zet op 0 voor productie

#if DEBUG_MODE
    Serial.printf("Sensor 1: %.1f cm (duration: %ld µs)\n", distance, duration);
#endif
```

### Performance Monitoring (Receiver)

```cpp
// In loop():
static unsigned long lastFPS = 0;
static int frameCount = 0;

frameCount++;
if (millis() - lastFPS >= 1000) {
    Serial.printf("Updates/sec: %d\n", frameCount);
    frameCount = 0;
    lastFPS = millis();
}
```

## Failsafe Features

### Connection Watchdog

In receiver.cpp, loop():

```cpp
void loop() {
    static unsigned long lastData = 0;
    
    if (dataReceived) {
        lastData = millis();
    } else if (millis() - lastData > 10000) {
        // Geen data in 10 seconden - reset ESP-NOW
        Serial.println("Reconnecting ESP-NOW...");
        esp_now_deinit();
        esp_now_init();
        esp_now_register_recv_cb(OnDataRecv);
        lastData = millis();
    }
}
```

## Presets

### Preset 1: Maximum Performance

```cpp
// sender.cpp
delay(100);  // 10 Hz update rate
pulseIn(echoPin, HIGH, 30000);  // 5m range

// receiver.cpp  
// Geen aanpassingen nodig
```

### Preset 2: Battery Optimized

```cpp
// sender.cpp
delay(500);  // 2 Hz update rate
pulseIn(echoPin, HIGH, 15000);  // 2.5m range
esp_wifi_set_max_tx_power(8);   // Low power TX

// receiver.cpp
WiFi.setTxPower(WIFI_POWER_8_5dBm);  // Low power AP
```

### Preset 3: Long Range

```cpp
// sender.cpp
esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);
delay(300);  // Medium update rate

// receiver.cpp
esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_LR);
```

---

**💡 Tip:** Test aanpassingen altijd eerst via serial monitor voordat je in productie neemt!
