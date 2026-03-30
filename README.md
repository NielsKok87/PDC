# ESP32 Park Distance Control System

Een complete park-afstand-sensor oplossing met ESP-NOW communicatie tussen twee ESP32's.

## 📋 Overzicht

Dit systeem bestaat uit twee delen:
- **Sender ESP32**: Leest 4 JSN-SR04T ultrasone sensoren en verstuurt de data via ESP-NOW
- **Receiver ESP32**: Ontvangt de data en toont deze op een webpagina met visuele en audio feedback

## 🔧 Hardware Vereisten

### Sender
- 1x ESP32 Development Board
- 4x JSN-SR04T Ultrasone Afstandssensoren (waterbestendig)
- Jumper kabels
- Voeding (5V via USB of externe voeding)

### Receiver  
- 1x ESP32 Development Board
- Voeding (5V via USB of externe voeding)

## 📌 Pinout - Sender ESP32

| Sensor   | Trigger Pin | Echo Pin |
|----------|-------------|----------|
| Voor     | GPIO 13     | GPIO 12  |
| Rechts   | GPIO 14     | GPIO 27  |
| Links    | GPIO 26     | GPIO 25  |
| Achter   | GPIO 33     | GPIO 32  |

### JSN-SR04T Aansluiting
Elke sensor heeft 4 pinnen:
- **VCC** → 5V (ESP32 VIN pin)
- **GND** → GND
- **TRIG** → Trigger Pin (zie tabel)
- **ECHO** → Echo Pin (zie tabel)

⚠️ **LET OP**: JSN-SR04T sensoren werken op 5V, maar de Echo pins zijn 3.3V tolerant. Als je wilt kan je een voltage divider gebruiken voor extra veiligheid.

## 🚀 Installatie

### 1. Hardware Setup
- Sluit de 4 sensoren aan op de sender ESP32 volgens de pinout tabel
- Plaats de sensoren op de gewenste posities (voor, achter, links, rechts)
- Zorg dat beide ESP32's voeding hebben

### 2. Software Setup

#### A. Uploadmethode 1: Automatisch MAC adres (Aanbevolen)
1. **Receiver eerst uploaden**:
   ```bash
   # Open terminal in project directory
   pio run -e receiver -t upload
   pio device monitor -e receiver
   ```
   
2. **Noteer het MAC adres** dat geprint wordt in de serial monitor:
   ```
   Receiver MAC Address: XX:XX:XX:XX:XX:XX
   ```

3. **Update sender.cpp**:
   Open `src/sender.cpp` en vervang regel 8:
   ```cpp
   uint8_t receiverAddress[] = {0xXX, 0xXX, 0xXX, 0xXX, 0xXX, 0xXX};
   ```
   Vervang de XX'en met het MAC adres van je receiver.

4. **Sender uploaden**:
   ```bash
   pio run -e sender -t upload
   pio device monitor -e sender
   ```

#### B. Uploadmethode 2: Broadcast Mode
Laat het MAC adres in sender.cpp op broadcast staan:
```cpp
uint8_t receiverAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
```
Dit werkt, maar is minder betrouwbaar in omgevingen met meerdere ESP32's.

### 3. Gebruik

1. **Start de Receiver ESP32** - deze maakt een WiFi Access Point aan
   
2. **Start de Sender ESP32** - deze begint meetdata te verzenden

3. **Verbind je telefoon/computer met WiFi**:
   - SSID: `PDC-System`
   - Wachtwoord: `12345678`

4. **Open je browser** en ga naar:
   - `http://192.168.4.1`

5. **Klik ergens op de webpagina** om audio te activeren (browser vereiste)

## 📱 Webinterface Functionaliteit

### Visuele Feedback
- **Groene sensoren**: Veilig (> 100 cm)
- **Oranje sensoren**: Waarschuwing (50-100 cm)
- **Rode sensoren**: Gevaar (< 50 cm) - knippert!

### Audio Feedback
De pieptoon past zich aan op basis van de dichtstbijzijnde sensor:
- **< 20 cm**: Snelle pieptoon (200ms interval)
- **20-50 cm**: Medium pieptoon (500ms interval)  
- **50-100 cm**: Langzame pieptoon (1000ms interval)
- **> 100 cm**: Geen pieptoon

## 🛠️ Configuratie Opties

### WiFi Instellingen aanpassen (receiver.cpp)
```cpp
const char* ssid = "PDC-System";         // Wijzig WiFi naam
const char* password = "12345678";        // Wijzig wachtwoord (min. 8 tekens)
```

### Sensor Afstand Drempels (receiver.cpp - JavaScript sectie)
```javascript
if (dist < 20) {           // Gevaar drempel
    element.className = 'sensor danger';
} else if (dist < 50) {    // Waarschuwing drempel
    element.className = 'sensor warning';
}
```

### Meet Frequentie aanpassen (sender.cpp)
```cpp
delay(200);  // Meet elke 200ms (5x per seconde)
             // Verhoog voor langzamere updates
```

## 🐛 Troubleshooting

### Geen data ontvangen op receiver?
1. Check of beide ESP32's opstarten zonder errors (serial monitor)
2. Controleer of het juiste MAC adres gebruikt wordt
3. Zorg dat beide ESP32's voldoende voeding krijgen (ESP-NOW werkt niet goed bij lage spanning)
4. Houd ESP32's binnen 100 meter van elkaar (richtlijn voor ESP-NOW)

### Sensoren geven geen metingen?
1. Controleer de bedrading (VCC, GND, TRIG, ECHO)
2. Zorg dat sensoren 5V spanning krijgen
3. Check of er geen verkeerd aangesloten TRIG/ECHO pinnen zijn
4. Test sensoren individueel via serial monitor

### Webpagina laadt niet?
1. Check of je verbonden bent met "PDC-System" WiFi
2. Probeer `http://192.168.4.1` in plaats van `192.168.4.1`
3. Controleer serial monitor van receiver voor IP adres
4. Probeer een andere browser (Chrome/Firefox aanbevolen)

### Geen audio?
1. Klik/tap ergens op de webpagina om audio te activeren
2. Check browser audio instellingen
3. Sommige mobiele browsers blokkeren auto-play audio

## 📊 Serial Monitor Output

### Sender
```
ESP-NOW Sender - Park Distance Control
Sender MAC Address: XX:XX:XX:XX:XX:XX
ESP-NOW Initialized

--- Sensor Readings ---
Voor:   45.2 cm
Rechts: 120.5 cm
Links:  85.3 cm
Achter: 30.1 cm
Data sent successfully
```

### Receiver
```
ESP-NOW Receiver - Park Distance Control
AP IP adres: 192.168.4.1
Receiver MAC Address: XX:XX:XX:XX:XX:XX
Webserver gestart!

--- Data Ontvangen ---
Voor:   45.2 cm
Rechts: 120.5 cm
Links:  85.3 cm
Achter: 30.1 cm
```

## 🔄 Volgende Stappen / Uitbreidingen

Mogelijke verbeteringen:
- [ ] OLED display toevoegen aan sender voor lokale weergave
- [ ] Data logging naar SD kaart
- [ ] Calibratie modus voor sensoren
- [ ] Meerdere senders ondersteunen
- [ ] Battery monitoring
- [ ] OTA (Over-The-Air) updates
- [ ] Mobile app in plaats van web interface
- [ ] Haptic feedback (trilmotor)

## 📚 Referenties

- [ESP-NOW Protocol](https://www.espressif.com/en/products/software/esp-now/overview)
- [JSN-SR04T Datasheet](https://www.robotshop.com/media/files/pdf/jsn-sr04t_datasheet.pdf)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [ESP Async WebServer](https://github.com/me-no-dev/ESPAsyncWebServer)

## 📝 Licentie

Dit project is open source en vrij te gebruiken voor persoonlijke en commerciële doeleinden.

## 👤 Auteur

Ontwikkeld voor ESP32 Park Distance Control System

---

**Veel succes met je project! 🚗💨**
