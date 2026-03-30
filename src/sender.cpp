#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

// ── Demo modus ──────────────────────────────────────────────────
// Zet op true om gesimuleerde afstanden te versturen (geen sensoren nodig)
const bool DEMO_MODE = true;
// ────────────────────────────────────────────────────────────────

// MAC adres van de receiver ESP32 - pas dit aan naar jouw receiver!
// Je kunt het MAC adres van de receiver vinden door WiFi.macAddress() te printen
uint8_t receiverAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; // Broadcast adres (werkt met elke receiver)

// JSN-SR04T sensor pinnen (Adafruit QT Py ESP32-C3 geldige GPIO's: 0-10, 20, 21)
// Sensor 1 (Voor)
#define TRIG_PIN_1 0
#define ECHO_PIN_1 1

// Sensor 2 (Rechts)
#define TRIG_PIN_2 2
#define ECHO_PIN_2 4

// Sensor 3 (Links)
#define TRIG_PIN_3 5
#define ECHO_PIN_3 6

// Sensor 4 (Achter)
#define TRIG_PIN_4 7
#define ECHO_PIN_4 8

// Data structuur om te verzenden
typedef struct sensor_data
{
  float distance1; // Voor
  float distance2; // Rechts
  float distance3; // Links
  float distance4; // Achter
  unsigned long timestamp;
} sensor_data;

sensor_data sensorReadings;

// ESP-NOW send callback
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
  Serial.print("Last Packet Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

// Simuleert een afstand die soepel op en neer beweegt tussen min en max
float simulateDistance(float minVal, float maxVal, float speedFactor)
{
  float t = (millis() / 1000.0) * speedFactor;
  // Sinus golft tussen 0 en 1
  float normalized = (sin(t) + 1.0) / 2.0;
  return minVal + normalized * (maxVal - minVal);
}

// Functie om afstand te meten met JSN-SR04T
float measureDistance(int trigPin, int echoPin)
{
  // Trigger pin LOW voor clean pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // Trigger pin HIGH voor 10 microseconden
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Lees de echo pin (timeout van 30ms = ~5 meter max)
  long duration = pulseIn(echoPin, HIGH, 30000);

  // Bereken afstand in cm (snelheid geluid = 343 m/s)
  // distance = (duration / 2) * 0.0343
  if (duration == 0)
  {
    return -1; // Geen echo ontvangen (te ver of geen object)
  }

  float distance = duration * 0.0343 / 2;
  return distance;
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("ESP-NOW Sender - Park Distance Control");

  if (DEMO_MODE)
  {
    Serial.println("[DEMO MODE]");
  }
  else
  {
    // Configureer sensor pinnen
    pinMode(TRIG_PIN_1, OUTPUT);
    pinMode(ECHO_PIN_1, INPUT);
    pinMode(TRIG_PIN_2, OUTPUT);
    pinMode(ECHO_PIN_2, INPUT);
    pinMode(TRIG_PIN_3, OUTPUT);
    pinMode(ECHO_PIN_3, INPUT);
    pinMode(TRIG_PIN_4, OUTPUT);
    pinMode(ECHO_PIN_4, INPUT);
  }

  // Zet ESP32 in WiFi Station mode
  WiFi.mode(WIFI_STA);

  // Print MAC adres van deze ESP32
  Serial.print("Sender MAC Address: ");
  Serial.println(WiFi.macAddress());

  // Initialiseer ESP-NOW
  if (esp_now_init() != ESP_OK)
  {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register callback voor send status
  esp_now_register_send_cb(OnDataSent);

  // Registreer peer (receiver)
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  // Voeg peer toe
  if (esp_now_add_peer(&peerInfo) != ESP_OK)
  {
    Serial.println("Failed to add peer");
    return;
  }

  Serial.println("ESP-NOW Initialized");
  Serial.println("Reading sensors...");
}

void loop()
{
  // Lees of simuleer alle 4 sensoren
  if (DEMO_MODE)
  {
    // Alle sensoren zitten achteraan - simuleer inparkeren (auto rijdt achteruit)
    sensorReadings.distance1 = simulateDistance(10, 200, 0.30); // Links Buiten
    sensorReadings.distance2 = simulateDistance(10, 200, 0.33); // Links Midden
    sensorReadings.distance3 = simulateDistance(10, 200, 0.31); // Rechts Midden
    sensorReadings.distance4 = simulateDistance(10, 200, 0.28); // Rechts Buiten
  }
  else
  {
    sensorReadings.distance1 = measureDistance(TRIG_PIN_1, ECHO_PIN_1);
    delay(60); // Wacht tussen metingen om interferentie te voorkomen

    sensorReadings.distance2 = measureDistance(TRIG_PIN_2, ECHO_PIN_2);
    delay(60);

    sensorReadings.distance3 = measureDistance(TRIG_PIN_3, ECHO_PIN_3);
    delay(60);

    sensorReadings.distance4 = measureDistance(TRIG_PIN_4, ECHO_PIN_4);
    delay(60);
  }

  sensorReadings.timestamp = millis();

  // Print sensor data naar Serial Monitor
  Serial.println("\n--- Sensor Readings ---");
  Serial.printf("Voor:   %.1f cm\n", sensorReadings.distance1);
  Serial.printf("Rechts: %.1f cm\n", sensorReadings.distance2);
  Serial.printf("Links:  %.1f cm\n", sensorReadings.distance3);
  Serial.printf("Achter: %.1f cm\n", sensorReadings.distance4);

  // Verstuur data via ESP-NOW
  esp_err_t result = esp_now_send(receiverAddress, (uint8_t *)&sensorReadings, sizeof(sensorReadings));

  if (result == ESP_OK)
  {
    Serial.println("Data sent successfully");
  }
  else
  {
    Serial.println("Error sending data");
  }

  // Herhaal elke 200ms (5 keer per seconde)
  delay(200);
}
