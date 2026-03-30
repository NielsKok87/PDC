# 🚀 Quick Start Guide - Park Distance Control

## Snelle Setup in 5 Minuten

### Stap 1: Hardware Aansluiten (2 min)

**Sender ESP32:**
```
Sensor 1 (Voor):   TRIG→GPIO13, ECHO→GPIO12
Sensor 2 (Rechts): TRIG→GPIO14, ECHO→GPIO27  
Sensor 3 (Links):  TRIG→GPIO26, ECHO→GPIO25
Sensor 4 (Achter): TRIG→GPIO33, ECHO→GPIO32

Alle sensoren: VCC→5V (VIN), GND→GND
```

**Receiver ESP32:**
- Alleen USB aansluiten (geen sensoren nodig)

### Stap 2: Software Uploaden (2 min)

**Terminal commands:**
```bash
# Upload receiver EERST
pio run -e receiver -t upload
pio device monitor -e receiver

# Kopieer het MAC adres dat verschijnt:
# "Receiver MAC Address: XX:XX:XX:XX:XX:XX"

# Stop monitor (Ctrl+C) en upload sender
pio run -e sender -t upload
```

**Optioneel:** Update MAC adres in [src/sender.cpp](src/sender.cpp) regel 8 voor directe verbinding.

### Stap 3: Gebruik (1 min)

1. **Verbind met WiFi**
   - Netwerk: `PDC-System`  
   - Wachtwoord: `12345678`

2. **Open Browser**
   - URL: `http://192.168.4.1`

3. **Activeer Audio**
   - Klik/tap ergens op de pagina

## ✅ Test Checklist

- [ ] Receiver toont "Webserver gestart" in serial monitor
- [ ] Sender toont "Data sent successfully" in serial monitor
- [ ] Je ziet WiFi netwerk "PDC-System"
- [ ] Webpagina laadt met auto visualisatie
- [ ] Sensor waardes updaten real-time
- [ ] Sensoren kleuren groen/oranje/rood afhankelijk van afstand
- [ ] Audio piept als je hand voor sensor houdt

## 🐛 Probleem Oplossen

| Probleem | Oplossing |
|----------|-----------|
| Geen data op receiver | Check MAC adres, zet beide ESP32's dichtbij elkaar |
| Sensoren meten niet | Check TRIG/ECHO pinnen, zorg voor 5V voeding |
| Geen WiFi netwerk | Wacht 10 sec, check serial monitor receiver |
| Geen audio | Klik op pagina, check browser instellingen |

## 📊 Verwacht Gedrag

**Sensor Kleuren:**
- 🟢 Groen: > 100 cm (veilig)
- 🟠 Oranje: 50-100 cm (voorzichtig)  
- 🔴 Rood: < 50 cm (gevaar - knippert!)

**Audio:**
- Langzaam piepen: 50-100 cm
- Medium piepen: 20-50 cm
- Snel piepen: < 20 cm

## 💡 Tips

- Gebruik broadcast MAC adres (0xFF, 0xFF, ...) voor snelle test
- Houd ESP32's binnen 50 meter van elkaar
- Download web app op telefoon voor volledig scherm
- Test eerst op tafel voor je in auto monteert

## 📖 Meer Info

- Volledige instructies: [README.md](README.md)
- Hardware schema: [WIRING.md](WIRING.md)
- Problemen? Check troubleshooting sectie in README

---
**Succes! Vragen? Check de README of serial monitor output.**
