#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ArduinoJson.h>

// WiFi Access Point configuratie
const char* ssid = "PDC-System";
const char* password = "12345678";

// Webserver en WebSocket
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Data structuur (moet identiek zijn aan sender)
typedef struct sensor_data {
  float distance1;  // Voor
  float distance2;  // Rechts
  float distance3;  // Links
  float distance4;  // Achter
  unsigned long timestamp;
} sensor_data;

sensor_data lastReadings = {-1, -1, -1, -1, 0};
bool dataReceived = false;
unsigned long lastDataTime = 0;

// HTML webpagina (wordt later toegevoegd als aparte functie)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="nl">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Park Distance Control</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            flex-direction: column;
            align-items: center;
            padding: 20px;
            color: white;
        }
        h1 {
            margin: 20px 0;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        #status {
            background: rgba(255,255,255,0.2);
            padding: 10px 20px;
            border-radius: 20px;
            margin-bottom: 20px;
            font-weight: bold;
        }
        #car-container {
            position: relative;
            width: 300px;
            height: 500px;
            margin: 20px auto;
        }
        #car {
            position: absolute;
            width: 200px;
            height: 350px;
            background: #2c3e50;
            border-radius: 50px;
            left: 50%;
            top: 50%;
            transform: translate(-50%, -50%);
            box-shadow: 0 10px 40px rgba(0,0,0,0.5);
        }
        #car::before {
            content: '';
            position: absolute;
            top: 50px;
            left: 50%;
            transform: translateX(-50%);
            width: 140px;
            height: 180px;
            background: rgba(100, 100, 100, 0.5);
            border-radius: 30px;
        }
        .sensor {
            position: absolute;
            background: #00ff00;
            border-radius: 50%;
            box-shadow: 0 0 20px rgba(0,255,0,0.8);
            transition: all 0.3s ease;
            display: flex;
            align-items: center;
            justify-content: center;
            font-weight: bold;
            color: black;
            font-size: 14px;
        }
        .sensor.warning {
            background: #ffaa00;
            box-shadow: 0 0 20px rgba(255,170,0,0.8);
        }
        .sensor.danger {
            background: #ff0000;
            box-shadow: 0 0 20px rgba(255,0,0,0.8);
            animation: pulse 0.5s infinite;
        }
        @keyframes pulse {
            0%, 100% { transform: scale(1); }
            50% { transform: scale(1.1); }
        }
        #sensor1 {
            width: 50px;
            height: 50px;
            top: -60px;
            left: 50%;
            transform: translateX(-50%);
        }
        #sensor2 {
            width: 50px;
            height: 50px;
            right: -60px;
            top: 50%;
            transform: translateY(-50%);
        }
        #sensor3 {
            width: 50px;
            height: 50px;
            left: -60px;
            top: 50%;
            transform: translateY(-50%);
        }
        #sensor4 {
            width: 50px;
            height: 50px;
            bottom: -60px;
            left: 50%;
            transform: translateX(-50%);
        }
        .sensor-label {
            position: absolute;
            font-size: 12px;
            font-weight: bold;
            text-shadow: 1px 1px 2px rgba(0,0,0,0.5);
        }
        #label1 { top: -90px; left: 50%; transform: translateX(-50%); }
        #label2 { right: -90px; top: 45%; }
        #label3 { left: -90px; top: 45%; }
        #label4 { bottom: -90px; left: 50%; transform: translateX(-50%); }
        
        #info-panel {
            background: rgba(255,255,255,0.15);
            backdrop-filter: blur(10px);
            border-radius: 20px;
            padding: 20px;
            margin-top: 30px;
            width: 90%;
            max-width: 500px;
        }
        .info-row {
            display: flex;
            justify-content: space-between;
            padding: 10px;
            margin: 5px 0;
            background: rgba(255,255,255,0.1);
            border-radius: 10px;
        }
        .info-row span:first-child {
            font-weight: bold;
        }
        #warning-text {
            text-align: center;
            font-size: 24px;
            font-weight: bold;
            margin: 20px 0;
            min-height: 30px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.5);
        }
        .hidden {
            display: none;
        }
    </style>
</head>
<body>
    <h1>🚗 Park Distance Control</h1>
    <div id="status">Verbinding maken...</div>
    <div id="warning-text"></div>
    
    <div id="car-container">
        <div id="car">
            <div id="sensor1" class="sensor">--</div>
            <div id="sensor2" class="sensor">--</div>
            <div id="sensor3" class="sensor">--</div>
            <div id="sensor4" class="sensor">--</div>
            <div id="label1" class="sensor-label">VOOR</div>
            <div id="label2" class="sensor-label">RECHTS</div>
            <div id="label3" class="sensor-label">LINKS</div>
            <div id="label4" class="sensor-label">ACHTER</div>
        </div>
    </div>

    <div id="info-panel">
        <div class="info-row">
            <span>Voor:</span>
            <span id="dist1">-- cm</span>
        </div>
        <div class="info-row">
            <span>Rechts:</span>
            <span id="dist2">-- cm</span>
        </div>
        <div class="info-row">
            <span>Links:</span>
            <span id="dist3">-- cm</span>
        </div>
        <div class="info-row">
            <span>Achter:</span>
            <span id="dist4">-- cm</span>
        </div>
    </div>

    <script>
        let ws;
        let audioContext;
        let oscillator;
        let gainNode;
        let isBeeping = false;
        let beepInterval;
        
        // Audio initialiseren
        function initAudio() {
            audioContext = new (window.AudioContext || window.webkitAudioContext)();
        }
        
        // Pieptoon afspelen
        function playBeep(frequency, duration) {
            if (!audioContext) initAudio();
            
            oscillator = audioContext.createOscillator();
            gainNode = audioContext.createGain();
            
            oscillator.connect(gainNode);
            gainNode.connect(audioContext.destination);
            
            oscillator.frequency.value = frequency;
            oscillator.type = 'sine';
            
            gainNode.gain.setValueAtTime(0.3, audioContext.currentTime);
            gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + duration);
            
            oscillator.start(audioContext.currentTime);
            oscillator.stop(audioContext.currentTime + duration);
        }
        
        // Update pieptoon op basis van afstand
        function updateBeep(minDistance) {
            clearInterval(beepInterval);
            
            if (minDistance < 0 || minDistance > 100) {
                isBeeping = false;
                return;
            }
            
            if (minDistance < 20) {
                // Zeer dichtbij - snelle pieptoon
                beepInterval = setInterval(() => playBeep(1000, 0.1), 200);
            } else if (minDistance < 50) {
                // Dichtbij - medium pieptoon
                beepInterval = setInterval(() => playBeep(800, 0.1), 500);
            } else if (minDistance < 100) {
                // Ver - langzame pieptoon
                beepInterval = setInterval(() => playBeep(600, 0.1), 1000);
            }
        }
        
        // WebSocket verbinding
        function connectWebSocket() {
            ws = new WebSocket('ws://' + window.location.hostname + '/ws');
            
            ws.onopen = function() {
                document.getElementById('status').textContent = '✅ Verbonden';
                document.getElementById('status').style.background = 'rgba(0,255,0,0.3)';
            };
            
            ws.onclose = function() {
                document.getElementById('status').textContent = '❌ Verbinding verbroken';
                document.getElementById('status').style.background = 'rgba(255,0,0,0.3)';
                setTimeout(connectWebSocket, 2000);
            };
            
            ws.onerror = function(error) {
                console.error('WebSocket error:', error);
            };
            
            ws.onmessage = function(event) {
                const data = JSON.parse(event.data);
                updateSensors(data);
            };
        }
        
        // Update sensor weergave
        function updateSensors(data) {
            const sensors = [
                {id: 1, distance: data.distance1, name: 'Voor'},
                {id: 2, distance: data.distance2, name: 'Rechts'},
                {id: 3, distance: data.distance3, name: 'Links'},
                {id: 4, distance: data.distance4, name: 'Achter'}
            ];
            
            let minDistance = 1000;
            let warningMessage = '';
            let dangerSensors = [];
            
            sensors.forEach(sensor => {
                const element = document.getElementById('sensor' + sensor.id);
                const distElement = document.getElementById('dist' + sensor.id);
                
                if (sensor.distance < 0) {
                    element.className = 'sensor';
                    element.textContent = '--';
                    distElement.textContent = '-- cm';
                } else {
                    const dist = Math.round(sensor.distance);
                    element.textContent = dist;
                    distElement.textContent = dist + ' cm';
                    
                    if (dist < minDistance) minDistance = dist;
                    
                    if (dist < 20) {
                        element.className = 'sensor danger';
                        dangerSensors.push(sensor.name);
                    } else if (dist < 50) {
                        element.className = 'sensor warning';
                    } else {
                        element.className = 'sensor';
                    }
                }
            });
            
            // Update waarschuwingstekst
            if (dangerSensors.length > 0) {
                warningMessage = '⚠️ LET OP: ' + dangerSensors.join(', ').toUpperCase() + ' TE DICHTBIJ!';
                document.getElementById('warning-text').style.color = '#ff0000';
            } else if (minDistance < 50 && minDistance > 0) {
                warningMessage = '⚠️ Voorzichtig!';
                document.getElementById('warning-text').style.color = '#ffaa00';
            }
            
            document.getElementById('warning-text').textContent = warningMessage;
            
            // Update audio
            updateBeep(minDistance);
        }
        
        // Start bij laden van pagina
        window.onload = function() {
            connectWebSocket();
            
            // Audio context activeren bij eerste gebruikersinteractie
            document.body.addEventListener('click', () => {
                if (!audioContext) initAudio();
            }, { once: true });
        };
    </script>
</body>
</html>
)rawliteral";

// ESP-NOW receive callback
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&lastReadings, incomingData, sizeof(lastReadings));
  dataReceived = true;
  lastDataTime = millis();
  
  // Print ontvangen data
  Serial.println("\n--- Data Ontvangen ---");
  Serial.printf("Voor:   %.1f cm\n", lastReadings.distance1);
  Serial.printf("Rechts: %.1f cm\n", lastReadings.distance2);
  Serial.printf("Links:  %.1f cm\n", lastReadings.distance3);
  Serial.printf("Achter: %.1f cm\n", lastReadings.distance4);
  
  // Verstuur naar alle WebSocket clients
  if (ws.count() > 0) {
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
void onWsEvent(AsyncWebSocket * server, AsyncWebSocketClient * client, 
               AwsEventType type, void * arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("WebSocket client #%u connected\n", client->id());
    
    // Stuur laatste data naar nieuwe client
    if (dataReceived) {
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
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("WebSocket client #%u disconnected\n", client->id());
  }
}

void setup() {
  Serial.begin(115200);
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
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  // Register callback voor data ontvangst
  esp_now_register_recv_cb(OnDataRecv);
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Setup webserver
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  
  // Start server
  server.begin();
  
  Serial.println("Webserver gestart!");
  Serial.println("Verbind met WiFi: " + String(ssid));
  Serial.println("Open browser op: http://" + IP.toString());
}

void loop() {
  // Check of data nog steeds binnenkomt
  if (dataReceived && (millis() - lastDataTime > 5000)) {
    Serial.println("Waarschuwing: Geen data ontvangen in laatste 5 seconden!");
  }
  
  // WebSocket cleanup
  ws.cleanupClients();
  
  delay(100);
}
