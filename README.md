# Mercedes W169 (180 CDI) OBD2 Touchscreen-Dashboard (ESP32-2432S028R)

Ein kompaktes, flackerfreies 8-Kachel-Echtzeit-Dashboard für den **Mercedes-Benz A 180 CDI (W169, Motor OM 640)** auf Basis des **ESP32-2432S028R („Cheap Yellow Display“)** und eines **Bluetooth-ELM327-Adapters**.

## Funktionen
- **Freie Sensorwahl per Touchscreen:** Jede der 8 Kacheln lässt sich während der Fahrt oder im Stand durch Antippen umschalten. Die gewählte Belegung wird dauerhaft im Flash-Speicher (`Preferences`) des ESP32 gesichert.
- **12 auswählbare OBD2-Messwerte:**
  1. `DREHZ.` – Motordrehzahl (`U/min`, Warnung ab 4.000 U/min)
  2. `TEMPO` – Geschwindigkeit (`km/h`)
  3. `WASSER` – Kühlmitteltemperatur (`°C`, Warnung ab 105 °C)
  4. `LAST` – Motorlast (`%`)
  5. `LADE.` – Relativer Ladedruck (`bar`, Absolutdruck minus 100 kPa)
  6. `ANSAUG` – Absoluter Ansaugdruck (`kPa`)
  7. `LUFT` – Ansauglufttemperatur (`°C`)
  8. `RAIL` – Common-Rail-Druck (`bar`)
  9. `BATT.` – Batteriespannung (`Volt`, Warnung unter 12,2 V)
  10. `MAF` – Luftmassenmesser (`g/s`)
  11. `OEL` – Motoröltemperatur (`°C`, sofern vom Fahrzeug unterstützt)
  12. `DROSS.` – Drosselklappenstellung (`%`)
- **Schneller Verbindungsaufbau:** Nutzt fest das W169-Diagnoseprotokoll (`ISO 15765-4 CAN, 11-Bit, 500 kBaud`).

## Benötigte Hardware & Bibliotheken
- **Board:** ESP32-2432S028R (2,8" ILI9341 TFT + XPT2046 Touch)
- **Adapter:** ELM327 mit **Bluetooth Classic (SPP)**
- **Arduino Bibliotheken:**
  - `GFX Library for Arduino` (Moon On Our Nation)
  - `XPT2046_Touchscreen` (Paul Stoffregen)
  - `ELMduino` (PowerBroker2)

## Board-Einstellungen (Arduino IDE)
- **Board:** `ESP32 Dev Module`
- **Partition Scheme:** `Default 4MB with spiffs`
- **Upload Speed:** `921600`

## Anpassung
Bluetooth-Name (`ELM_BT_NAME`), PIN (`ELM_BT_PIN`), Start-Belegung und Warnschwellenwerte können zentral in `w169_obd2_dashboard/config.h` geändert werden.

## Lizenz
Dieses Projekt steht unter der MIT-Lizenz – siehe [LICENSE](LICENSE).
