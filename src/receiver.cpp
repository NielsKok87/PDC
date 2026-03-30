#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel
#define NEOPIXEL_PIN 10
#define NEOPIXEL_POWER 3
Adafruit_NeoPixel pixel(1, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// WiFi Access Point configuratie
const char *ssid = "PDC-System";
const char *password = "12345678";

// Webserver en WebSocket
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Data structuur (moet identiek zijn aan sender)
typedef struct sensor_data
{
    float distance1; // Voor
    float distance2; // Rechts
    float distance3; // Links
    float distance4; // Achter
    unsigned long timestamp;
} sensor_data;

sensor_data lastReadings = {-1, -1, -1, -1, 0};
bool dataReceived = false;
unsigned long lastDataTime = 0;

// Geeft de kortste geldige afstand terug, of -1 als er geen data is
float getNearestDistance()
{
    float minDist = 9999;
    float d[] = {lastReadings.distance1, lastReadings.distance2,
                 lastReadings.distance3, lastReadings.distance4};
    for (int i = 0; i < 4; i++)
    {
        if (d[i] > 0 && d[i] < minDist)
            minDist = d[i];
    }
    return (minDist == 9999) ? -1 : minDist;
}

void updateLED()
{
    // Geen data of signaal verloren -> blauw knipperend
    if (!dataReceived || (millis() - lastDataTime > 5000))
    {
        bool on = (millis() / 500) % 2 == 0;
        pixel.setPixelColor(0, on ? pixel.Color(0, 0, 255) : pixel.Color(0, 0, 0));
        pixel.show();
        return;
    }

    float minDist = getNearestDistance();

    if (minDist < 0 || minDist > 100)
    {
        // Vrij - groen
        pixel.setPixelColor(0, pixel.Color(0, 255, 0));
    }
    else if (minDist < 20)
    {
        // Kritiek - rood knipperend
        bool on = (millis() / 150) % 2 == 0;
        pixel.setPixelColor(0, on ? pixel.Color(255, 0, 0) : pixel.Color(0, 0, 0));
    }
    else if (minDist < 50)
    {
        // Gevaar - rood
        pixel.setPixelColor(0, pixel.Color(255, 0, 0));
    }
    else
    {
        // Waarschuwing - oranje
        pixel.setPixelColor(0, pixel.Color(255, 100, 0));
    }
    pixel.show();
}

// HTML webpagina
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="nl">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Park Distance Control</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: 'Segoe UI', sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            flex-direction: column;
            align-items: center;
            padding: 20px;
            color: white;
        }
        h1 { margin: 20px 0; text-shadow: 2px 2px 4px rgba(0,0,0,0.3); }
        #status {
            background: rgba(255,255,255,0.2);
            padding: 10px 20px;
            border-radius: 20px;
            margin-bottom: 10px;
            font-weight: bold;
        }
        #warning-text {
            text-align: center;
            font-size: 22px;
            font-weight: bold;
            margin: 8px 0;
            min-height: 30px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.5);
        }
        #scene {
            position: relative;
            width: 300px;
            height: 430px;
            margin: 10px auto;
        }
        #car-body {
            position: absolute;
            width: 160px;
            height: 260px;
            background: #2c3e50;
            border-radius: 40px 40px 18px 18px;
            left: 50%;
            top: 20px;
            transform: translateX(-50%);
            box-shadow: 0 8px 30px rgba(0,0,0,0.5);
        }
        #car-body::before {
            content: '';
            position: absolute;
            top: 28px;
            left: 50%;
            transform: translateX(-50%);
            width: 112px;
            height: 68px;
            background: rgba(100,180,220,0.4);
            border-radius: 18px 18px 4px 4px;
            border: 2px solid rgba(255,255,255,0.2);
        }
        #bumper {
            position: absolute;
            width: 172px;
            height: 14px;
            background: #1a252f;
            border-radius: 0 0 8px 8px;
            left: 50%;
            top: 264px;
            transform: translateX(-50%);
            border-bottom: 3px solid #34495e;
        }
        #sensor-row {
            position: absolute;
            width: 210px;
            display: flex;
            justify-content: space-between;
            align-items: center;
            left: 50%;
            top: 266px;
            transform: translateX(-50%);
        }
        .sensor {
            width: 40px;
            height: 40px;
            border-radius: 50%;
            background: #27ae60;
            box-shadow: 0 0 14px rgba(39,174,96,0.8);
            display: flex;
            align-items: center;
            justify-content: center;
            font-weight: bold;
            font-size: 11px;
            color: black;
            transition: background 0.3s, box-shadow 0.3s;
        }
        .sensor.warning {
            background: #f39c12;
            box-shadow: 0 0 14px rgba(243,156,18,0.9);
        }
        .sensor.danger {
            background: #e74c3c;
            box-shadow: 0 0 18px rgba(231,76,60,0.9);
            animation: pulse 0.4s infinite;
        }
        @keyframes pulse {
            0%, 100% { transform: scale(1); }
            50% { transform: scale(1.18); }
        }
        #sensor-labels {
            position: absolute;
            width: 210px;
            display: flex;
            justify-content: space-between;
            left: 50%;
            top: 312px;
            transform: translateX(-50%);
        }
        .slabel {
            width: 40px;
            text-align: center;
            font-size: 9px;
            font-weight: bold;
            opacity: 0.85;
        }
        #arcs {
            position: absolute;
            width: 300px;
            top: 332px;
            left: 0;
            height: 100px;
            overflow: hidden;
        }
        .arc {
            position: absolute;
            border-radius: 50%;
            border-style: solid;
            border-color: transparent;
            left: 50%;
            transform: translateX(-50%);
        }
        #arc-safe   { width: 290px; height: 290px; border-width: 4px; top: -96px;
                      border-bottom-color: rgba(39,174,96,0.35);
                      border-left-color:   rgba(39,174,96,0.35);
                      border-right-color:  rgba(39,174,96,0.35); }
        #arc-warn   { width: 200px; height: 200px; border-width: 4px; top: -56px;
                      border-bottom-color: rgba(243,156,18,0.45);
                      border-left-color:   rgba(243,156,18,0.45);
                      border-right-color:  rgba(243,156,18,0.45); }
        #arc-danger { width: 120px; height: 120px; border-width: 4px; top: -18px;
                      border-bottom-color: rgba(231,76,60,0.55);
                      border-left-color:   rgba(231,76,60,0.55);
                      border-right-color:  rgba(231,76,60,0.55); }
        #info-panel {
            background: rgba(255,255,255,0.15);
            backdrop-filter: blur(10px);
            border-radius: 20px;
            padding: 16px;
            margin-top: 8px;
            width: 90%;
            max-width: 400px;
        }
        .info-row {
            display: flex;
            justify-content: space-between;
            padding: 8px 12px;
            margin: 4px 0;
            background: rgba(255,255,255,0.1);
            border-radius: 10px;
        }
        .info-row span:first-child { font-weight: bold; }
    </style>
</head>
<body>
    <h1>Park Distance Control</h1>
    <div id="status">Verbinding maken...</div>
    <div id="warning-text"></div>

    <div id="scene">
        <div id="car-body"></div>
        <div id="bumper"></div>
        <div id="sensor-row">
            <div class="sensor" id="sensor1">--</div>
            <div class="sensor" id="sensor2">--</div>
            <div class="sensor" id="sensor3">--</div>
            <div class="sensor" id="sensor4">--</div>
        </div>
        <div id="sensor-labels">
            <div class="slabel">L.BU</div>
            <div class="slabel">L.MI</div>
            <div class="slabel">R.MI</div>
            <div class="slabel">R.BU</div>
        </div>
        <div id="arcs">
            <div class="arc" id="arc-safe"></div>
            <div class="arc" id="arc-warn"></div>
            <div class="arc" id="arc-danger"></div>
        </div>
    </div>

    <div id="info-panel">
        <div class="info-row">
            <span>Links Buiten:</span>
            <span id="dist1">-- cm</span>
        </div>
        <div class="info-row">
            <span>Links Midden:</span>
            <span id="dist2">-- cm</span>
        </div>
        <div class="info-row">
            <span>Rechts Midden:</span>
            <span id="dist3">-- cm</span>
        </div>
        <div class="info-row">
            <span>Rechts Buiten:</span>
            <span id="dist4">-- cm</span>
        </div>
    </div>

    <script>
        let ws;
        let audioContext;
        let beepInterval;

        function initAudio() {
            audioContext = new (window.AudioContext || window.webkitAudioContext)();
        }

        function playBeep(frequency, duration) {
            if (!audioContext) return;
            const osc = audioContext.createOscillator();
            const gain = audioContext.createGain();
            osc.connect(gain);
            gain.connect(audioContext.destination);
            osc.frequency.value = frequency;
            osc.type = 'sine';
            gain.gain.setValueAtTime(0.3, audioContext.currentTime);
            gain.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + duration);
            osc.start(audioContext.currentTime);
            osc.stop(audioContext.currentTime + duration);
        }

        function updateBeep(minDistance) {
            clearInterval(beepInterval);
            if (minDistance < 0 || minDistance > 100) return;
            if (minDistance < 20) {
                beepInterval = setInterval(() => playBeep(1000, 0.1), 200);
            } else if (minDistance < 50) {
                beepInterval = setInterval(() => playBeep(800, 0.1), 500);
            } else {
                beepInterval = setInterval(() => playBeep(600, 0.1), 1000);
            }
        }

        function connectWebSocket() {
            ws = new WebSocket('ws://' + window.location.hostname + '/ws');
            ws.onopen = function() {
                document.getElementById('status').textContent = 'Verbonden';
                document.getElementById('status').style.background = 'rgba(0,255,0,0.3)';
            };
            ws.onclose = function() {
                document.getElementById('status').textContent = 'Verbinding verbroken';
                document.getElementById('status').style.background = 'rgba(255,0,0,0.3)';
                setTimeout(connectWebSocket, 2000);
            };
            ws.onerror = function(e) { console.error('WebSocket error:', e); };
            ws.onmessage = function(event) {
                updateSensors(JSON.parse(event.data));
            };
        }

        function updateSensors(data) {
            const sensors = [
                {id: 1, distance: data.distance1, name: 'Links Buiten'},
                {id: 2, distance: data.distance2, name: 'Links Midden'},
                {id: 3, distance: data.distance3, name: 'Rechts Midden'},
                {id: 4, distance: data.distance4, name: 'Rechts Buiten'}
            ];

            let minDistance = 1000;
            let dangerSensors = [];

            sensors.forEach(sensor => {
                const el = document.getElementById('sensor' + sensor.id);
                const distEl = document.getElementById('dist' + sensor.id);
                if (sensor.distance < 0) {
                    el.className = 'sensor';
                    el.textContent = '--';
                    distEl.textContent = '-- cm';
                } else {
                    const dist = Math.round(sensor.distance);
                    el.textContent = dist;
                    distEl.textContent = dist + ' cm';
                    if (dist < minDistance) minDistance = dist;
                    if (dist < 20) {
                        el.className = 'sensor danger';
                        dangerSensors.push(sensor.name);
                    } else if (dist < 50) {
                        el.className = 'sensor warning';
                    } else {
                        el.className = 'sensor';
                    }
                }
            });
            
            const warnEl = document.getElementById('warning-text');
            if (dangerSensors.length > 0) {
                warnEl.textContent = 'LET OP: ' + dangerSensors.join(', ') + ' te dichtbij!';
                warnEl.style.color = '#ff4444';
            } else if (minDistance < 50 && minDistance > 0) {
                warnEl.textContent = 'Voorzichtig!';
                warnEl.style.color = '#ffaa00';
            } else {
                warnEl.textContent = '';
            }

            updateBeep(minDistance);
        }

        window.onload = function() {
            connectWebSocket();
            document.body.addEventListener('click', () => { if (!audioContext) initAudio(); }, { once: true });
        };
    </script>
</body>
</html>
)rawliteral";

// ESP-NOW receive callback
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len)
{
    memcpy(&lastReadings, incomingData, sizeof(lastReadings));
    dataReceived = true;
    lastDataTime = millis();

    // Print ontvangen data
    Serial.println("\n--- Data Ontvangen ---");
    Serial.printf("Links Buiten:   %.1f cm\n", lastReadings.distance1);
    Serial.printf("Links Midden:   %.1f cm\n", lastReadings.distance2);
    Serial.printf("Rechts Midden:  %.1f cm\n", lastReadings.distance3);
    Serial.printf("Rechts Buiten:  %.1f cm\n", lastReadings.distance4);

    // Verstuur naar alle WebSocket clients
    if (ws.count() > 0)
    {
        StaticJsonDocument<200> doc;
        doc["distance1"] = lastReadings.distance1;
        doc["distance2"] = lastReadings.distance2;
        doc["distance3"] = lastReadings.distance3;
        doc["distance4"] = lastReadings.distance4;
        doc["timestamp"] = lastReadings.timestamp;

        String jsonString;
        serializeJson(doc, jsonString);
        ws.textAll(jsonString);
    }
}

// WebSocket event handler
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len)
{
    if (type == WS_EVT_CONNECT)
    {
        Serial.printf("WebSocket client #%u connected\n", client->id());

        // Stuur laatste data naar nieuwe client
        if (dataReceived)
        {
            StaticJsonDocument<200> doc;
            doc["distance1"] = lastReadings.distance1;
            doc["distance2"] = lastReadings.distance2;
            doc["distance3"] = lastReadings.distance3;
            doc["distance4"] = lastReadings.distance4;
            doc["timestamp"] = lastReadings.timestamp;

            String jsonString;
            serializeJson(doc, jsonString);
            client->text(jsonString);
        }
    }
    else if (type == WS_EVT_DISCONNECT)
    {
        Serial.printf("WebSocket client #%u disconnected\n", client->id());
    }
}

void setup()
{
    Serial.begin(115200);

    // NeoPixel opstarten
    pinMode(NEOPIXEL_POWER, OUTPUT);
    digitalWrite(NEOPIXEL_POWER, HIGH);
    pixel.begin();
    pixel.setBrightness(80);
    pixel.setPixelColor(0, pixel.Color(0, 0, 255));
    pixel.show();

    delay(1000);

    Serial.println("ESP-NOW Receiver - Park Distance Control");

    // Start WiFi Access Point
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);

    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP IP adres: ");
    Serial.println(IP);

    // Print MAC adres
    Serial.print("Receiver MAC Address: ");
    Serial.println(WiFi.macAddress());

    // Initialiseer ESP-NOW
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("Error initializing ESP-NOW");
        return;
    }

    // Register callback voor data ontvangst
    esp_now_register_recv_cb(OnDataRecv);

    // Setup WebSocket
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    // Setup webserver
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send_P(200, "text/html", index_html); });

    // Start server
    server.begin();

    Serial.println("Webserver gestart!");
    Serial.println("Verbind met WiFi: " + String(ssid));
    Serial.println("Open browser op: http://" + IP.toString());
}

void loop()
{
    // Check of data nog steeds binnenkomt
    if (dataReceived && (millis() - lastDataTime > 5000))
    {
        Serial.println("Waarschuwing: Geen data ontvangen in laatste 5 seconden!");
    }

    // WebSocket cleanup
    ws.cleanupClients();

    updateLED();

    delay(50);
}
