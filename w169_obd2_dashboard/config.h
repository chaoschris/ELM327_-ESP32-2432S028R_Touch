#ifndef CONFIG_H
#define CONFIG_H

// --- Bluetooth Einstellungen ---
#define ELM_BT_NAME      "OBDII"   // Bluetooth-Name des ELM327-Adapters
#define ELM_BT_PIN       "1234"    // Standard-PIN ("1234" oder "0000")
#define ESP_DEVICE_NAME  "W169_OBD_Display"

// --- OBD2 Protokoll (Mercedes W169 180 CDI) ---
#define OBD_PROTOCOL     ISO_15765_11_BIT_500_KBAUD
#define OBD_TIMEOUT_MS   2000

// --- Display Pinout für ESP32-2432S028R (CYD) ---
#define TFT_BL   21
#define TFT_DC    2
#define TFT_CS   15
#define TFT_SCK  14
#define TFT_MOSI 13
#define TFT_MISO 12
#define TFT_ROTATION 1 // 1 = Querformat (320x240)

// --- Touchscreen Pinout (XPT2046 am CYD) ---
#define TOUCH_CS   33
#define TOUCH_IRQ  36
#define TOUCH_SCK  25
#define TOUCH_MISO 39
#define TOUCH_MOSI 32

// --- Verfügbare Sensoren zur Auswahl (Reihenfolge beim Antippen) ---
enum SensorType {
  SENS_RPM = 0,       // Motordrehzahl (U/min)
  SENS_SPEED,         // Geschwindigkeit (km/h)
  SENS_COOLANT,       // Kühlmitteltemperatur (Grad C)
  SENS_LOAD,          // Motorlast (%)
  SENS_BOOST_BAR,     // Relativer Ladedruck (bar)
  SENS_MAP_KPA,       // Absoluter Ansaugdruck (kPa)
  SENS_INTAKE_TEMP,   // Ansauglufttemperatur (Grad C)
  SENS_RAIL_BAR,      // Common-Rail-Druck (bar)
  SENS_BATTERY,       // Batteriespannung (Volt)
  SENS_MAF,           // Luftmassenmesser / MAF (g/s)
  SENS_OIL_TEMP,      // Motoröltemperatur (Grad C)
  SENS_THROTTLE,      // Drosselklappenstellung (%)
  SENSOR_COUNT        // Gesamtanzahl (automatisch 12)
};

// --- Standard-Belegung beim allerersten Start ---
const SensorType DEFAULT_TILE_SENSORS[8] = {
  SENS_RPM,          // Kachel 0 (oben links)
  SENS_SPEED,        // Kachel 1
  SENS_COOLANT,      // Kachel 2
  SENS_LOAD,         // Kachel 3 (oben rechts)
  SENS_BOOST_BAR,    // Kachel 4 (unten links)
  SENS_INTAKE_TEMP,  // Kachel 5
  SENS_RAIL_BAR,     // Kachel 6
  SENS_BATTERY       // Kachel 7 (unten rechts)
};

// --- Warnschwellenwerte & Kalibrierung ---
#define ATMOSPHERIC_KPA     100.0
#define WARN_RPM_MAX       4000.0
#define WARN_COOLANT_MAX    105.0
#define WARN_OIL_MAX        125.0
#define WARN_LOAD_MAX        85.0
#define WARN_BOOST_HIGH       1.1
#define WARN_RAIL_HIGH     1450.0
#define WARN_BATT_MIN        12.2

#endif
