# Aansluiting Schema - Park Distance Control

## Sender ESP32 met 4 JSN-SR04T Sensoren

```
┌─────────────────────────────────────────────────────────────────┐
│                          SENDER ESP32                            │
│                                                                   │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐        │
│  │ Sensor 1 │  │ Sensor 2 │  │ Sensor 3 │  │ Sensor 4 │        │
│  │  (Voor)  │  │ (Rechts) │  │ (Links)  │  │ (Achter) │        │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘        │
│       │             │             │             │                │
│  ┌────▼─────────────▼─────────────▼─────────────▼────┐          │
│  │ GPIO 13/12   GPIO 14/27   GPIO 26/25   GPIO 33/32 │          │
│  │                                                    │          │
│  │              ESP32 Development Board              │          │
│  │                                                    │          │
│  │  [USB] ◄── Voeding & Programmeren                │          │
│  └────────────────────────────────────────────────────┘          │
└─────────────────────────────────────────────────────────────────┘

JSN-SR04T Sensor Details (elk):
┌──────────────┐
│  JSN-SR04T   │
│              │
│ VCC  → 5V    │ (ESP32 VIN of externe 5V)
│ TRIG → GPIO  │ (zie pinout tabel)
│ ECHO → GPIO  │ (zie pinout tabel)
│ GND  → GND   │
└──────────────┘
```

## Pinout Tabel Sender

| Component    | Pin Type | GPIO | Functie                         |
|--------------|----------|------|---------------------------------|
| Sensor 1     | TRIG     | 13   | Trigger pulse voor meting       |
| Sensor 1     | ECHO     | 12   | Echo ontvangst                  |
| Sensor 2     | TRIG     | 14   | Trigger pulse voor meting       |
| Sensor 2     | ECHO     | 27   | Echo ontvangst                  |
| Sensor 3     | TRIG     | 26   | Trigger pulse voor meting       |
| Sensor 3     | ECHO     | 25   | Echo ontvangst                  |
| Sensor 4     | TRIG     | 33   | Trigger pulse voor meting       |
| Sensor 4     | ECHO     | 32   | Echo ontvangst                  |
| Alle Sensoren| VCC      | VIN  | 5V voeding                      |
| Alle Sensoren| GND      | GND  | Ground                          |

## Receiver ESP32

```
┌─────────────────────────────────────────────────────────────────┐
│                         RECEIVER ESP32                           │
│                                                                   │
│  ┌────────────────────────────────────────────────────┐          │
│  │                                                    │          │
│  │              ESP32 Development Board              │          │
│  │                                                    │          │
│  │         • ESP-NOW Data Ontvangst                  │          │
│  │         • WiFi Access Point: PDC-System           │          │
│  │         • Webserver op 192.168.4.1                │          │
│  │         • WebSocket voor real-time updates        │          │
│  │                                                    │          │
│  │  [USB] ◄── Voeding & Programmeren                │          │
│  └────────────────────────────────────────────────────┘          │
│                                                                   │
│                          ▼                                        │
│                    [WiFi Signal]                                 │
│                          ▼                                        │
│                 ┌─────────────────┐                              │
│                 │  📱 Smartphone  │                              │
│                 │ of 💻 Computer  │                              │
│                 │                 │                              │
│                 │ http://192.168  │                              │
│                 │       .4.1      │                              │
│                 └─────────────────┘                              │
└─────────────────────────────────────────────────────────────────┘
```

## Auto Montage Suggestie

```
                          ┌─────────────┐
                          │   VOORKANT  │
                          │             │
                          │  Sensor 1   │
                          │   (Voor)    │
                          └─────────────┘
                                 ▲
                                 │
        ┌────────────────────────┼────────────────────────┐
        │                        │                        │
    Sensor 3                  [AUTO]                  Sensor 2
    (Links)                  Bovenaanzicht             (Rechts)
        │                                                  │
        └────────────────────────┼────────────────────────┘
                                 │
                                 ▼
                          ┌─────────────┐
                          │  Sensor 4   │
                          │  (Achter)   │
                          │             │
                          │ ACHTERKANT  │
                          └─────────────┘

Montage Tips:
• Plaats sensoren zo laag mogelijk (bumper hoogte)
• Zorg voor vrij zicht (niet achter roosters)
• Test de detectiehoek (ongeveer 30 graden)
• Bescherm tegen water indien nodig (JSN-SR04T is waterbestendig)
```

## Stroomverbruik en Voeding

```
Component           Spanning    Stroom (typ)    Opmerkingen
─────────────────────────────────────────────────────────────────
ESP32 (actief)      3.3V        80-160 mA       WiFi actief: meer
ESP32 (ESP-NOW)     3.3V        ~100 mA         Lager dan WiFi
JSN-SR04T (per st)  5V          30 mA           Bij meting
JSN-SR04T (idle)    5V          2 mA            Tussen metingen

Sender Totaal:      5V          ~200-250 mA     ESP32 + 4 sensoren
Receiver Totaal:    5V          ~100-150 mA     ESP32 + WiFi AP

Aanbevolen Voeding:
• USB 5V 1A (minimum)
• Liever 5V 2A voor stabiliteit
• Powerbank: minimaal 2000 mAh voor ~8 uur gebruik
```

## Communicatie Flow

```
┌─────────────┐                           ┌──────────────┐
│   SENDER    │      ESP-NOW Protocol     │   RECEIVER   │
│             │ ─────────────────────────►│              │
│ ESP32 + 4x  │  Sensor Data (60 bytes)   │ ESP32 + WiFi │
│  Sensoren   │         ~5x/sec           │   Access     │
│             │◄──────────────────────────│    Point     │
└─────────────┘   Acknowledgment          └──────┬───────┘
                                                  │
                                                  │ WiFi
                                                  │
                                            ┌─────▼─────┐
                                            │  WEB      │
                                            │  CLIENT   │
                                            │           │
                                            │ WebSocket │
                                            │ Real-time │
                                            └───────────┘

Data Packet Structuur:
┌──────────────────────────────┐
│ float distance1  (4 bytes)   │  Sensor 1 - Voor
│ float distance2  (4 bytes)   │  Sensor 2 - Rechts
│ float distance3  (4 bytes)   │  Sensor 3 - Links
│ float distance4  (4 bytes)   │  Sensor 4 - Achter
│ unsigned long ts (4 bytes)   │  Timestamp
└──────────────────────────────┘
Totaal: 20 bytes per packet
Frequentie: ~5 packets/seconde
Bandbreedte: ~100 bytes/sec
```

## Bereik en Limieten

```
Component           Bereik          Notities
─────────────────────────────────────────────────────────────────
JSN-SR04T Sensor    20 cm - 600 cm  Beste resultaten: 30-400 cm
ESP-NOW Range       0 - 200 meter   In open ruimte, minder binnen
WiFi AP Range       0 - 50 meter    Voor mobiele apparaten
Detectie Hoek       ~30 graden      Per sensor cone
Responstijd         ~250 ms         Van meting tot display
Update Frequentie   5 Hz            5 metingen per seconde
```

## Veiligheidsnotities

⚠️ **BELANGRIJK**:
1. JSN-SR04T sensoren werken op 5V, ESP32 GPIO is 3.3V
   - De meeste ESP32's hebben 5V tolerante inputs, maar check je datasheet
   - Voor extra veiligheid kan je een voltage divider (2x weerstand) gebruiken

2. Voeding:
   - Gebruik een goede 5V voeding (minimum 1A, liever 2A)
   - Bij batterij voeding: zorg voor stabiele spanning (brownout reset!)
   - Test altijd eerst zonder sensoren aangesloten

3. Montage:
   - Sensoren moeten vrij zicht hebben
   - Niet direct in regen/water (hoewel JSN-SR04T waterbestendig is)
   - Zorg voor goede bevestiging (trillingen beïnvloeden metingen)

4. Testing:
   - Test eerst op de werkbank voor je in de auto monteert
   - Test elke sensor individueel
   - Controleer bereik en nauwkeurigheid
```

## Optionele Voltage Divider voor ECHO pins

```
Voor extra bescherming van ESP32 (optioneel):

JSN-SR04T ECHO (5V) ────┬──── ESP32 GPIO (3.3V)
                        │
                       10kΩ
                        │
                       GND
                        │
                       10kΩ
                        │
                       GND

Of simpeler:
ECHO ─── 1kΩ ─┬─── ESP32 GPIO
              │
             2kΩ
              │
             GND

Dit verlaagt 5V naar ~3.3V
```
