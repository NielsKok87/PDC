/*
 * ESP32 Park Distance Control System
 * 
 * Dit project heeft twee aparte programma's:
 * 
 * 1. SENDER (sender.cpp) - ESP32 met 4 JSN-SR04T sensoren
 *    - Leest afstandsmetingen van 4 ultrasone sensoren
 *    - Verstuurt data via ESP-NOW naar receiver
 * 
 * 2. RECEIVER (receiver.cpp) - ESP32 met webserver
 *    - Ontvangt sensor data via ESP-NOW
 *    - Maakt WiFi Access Point (PDC-System)
 *    - Draait webserver met real-time visualisatie
 *    - Toont visuele en audio feedback
 * 
 * GEBRUIK:
 * --------
 * Upload sender.cpp naar de eerste ESP32:
 *   pio run -e sender -t upload
 * 
 * Upload receiver.cpp naar de tweede ESP32:
 *   pio run -e receiver -t upload
 * 
 * Zie README.md voor volledige instructies!
 * Zie QUICKSTART.md voor snelle setup!
 * Zie WIRING.md voor hardware schema!
 * 
 * BELANGRIJK:
 * -----------
 * Dit main.cpp bestand wordt NIET gebruikt!
 * De platformio.ini is geconfigureerd om automatisch
 * sender.cpp of receiver.cpp te compileren afhankelijk
 * van welke environment je selecteert (-e sender of -e receiver)
 */

#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial.println("");
  Serial.println("╔════════════════════════════════════════════════════╗");
  Serial.println("║   ESP32 Park Distance Control System              ║");
  Serial.println("║                                                    ║");
  Serial.println("║   FOUT: Dit is het verkeerde programma!           ║");
  Serial.println("║                                                    ║");
  Serial.println("║   Upload de juiste versie:                        ║");
  Serial.println("║                                                    ║");
  Serial.println("║   Voor SENDER:   pio run -e sender -t upload      ║");
  Serial.println("║   Voor RECEIVER: pio run -e receiver -t upload    ║");
  Serial.println("║                                                    ║");
  Serial.println("║   Check README.md voor instructies!               ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  Serial.println("");
}

void loop() {
  delay(5000);
  Serial.println("⚠️  Upload sender.cpp of receiver.cpp met juiste environment!");
}
