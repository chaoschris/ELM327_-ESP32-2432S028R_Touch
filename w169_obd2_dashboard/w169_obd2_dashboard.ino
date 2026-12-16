#include <SPI.h>
#include <Preferences.h>
#include <BluetoothSerial.h>
#include <Arduino_GFX_Library.h>
#include <XPT2046_Touchscreen.h>
#include "ELMduino.h"
#include "config.h"

// --- Farbdefinitionen (RGB565) ---
#define BLACK     0x0000
#define WHITE     0xFFFF
#define RED       0xF800
#define GREEN     0x07E0
#define CYAN      0x07FF
#define YELLOW    0xFFE0
#define ORANGE    0xFD20
#define DARKGREY  0x7BEF
#define LIGHTGREY 0xC618

// --- Globale Objekte ---
BluetoothSerial SerialBT;
ELM327 myELM327;
Preferences prefs;

// Display (HSPI)
Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, TFT_MISO);
Arduino_GFX *gfx = new Arduino_ILI9341(bus, GFX_NOT_DEFINED, TFT_ROTATION);

// Touchscreen auf eigenem SPI-Bus (VSPI)
SPIClass touchSPI(VSPI);
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

struct GaugeTile {
  int x;
  int y;
  int w;
  int h;
  SensorType sensor;
  const char* title;
  const char* unit;
  int decimals;
  float lastValue;
};

GaugeTile tiles[8] = {
  { 4,   5,   75, 112, SENS_RPM, "", "", 0, -999 },
  { 83,  5,   75, 112, SENS_RPM, "", "", 0, -999 },
  { 162, 5,   75, 112, SENS_RPM, "", "", 0, -999 },
  { 241, 5,   75, 112, SENS_RPM, "", "", 0, -999 },
  { 4,   123, 75, 112, SENS_RPM, "", "", 0, -999 },
  { 83,  123, 75, 112, SENS_RPM, "", "", 0, -999 },
  { 162, 123, 75, 112, SENS_RPM, "", "", 0, -999 },
  { 241, 123, 75, 112, SENS_RPM, "", "", 0, -999 }
};

int activeTileIndex = 0;
unsigned long lastTouchTime = 0;

// --- Metadaten für eine einzelne Kachel aktualisieren ---
void applySensorMetadata(int i) {
  tiles[i].lastValue = -999; // Erzwingt Neuzeichnen des Zahlenwerts
  switch (tiles[i].sensor) {
    case SENS_RPM:         tiles[i].title = "DREHZ.";  tiles[i].unit = "U/min"; tiles[i].decimals = 0; break;
    case SENS_SPEED:       tiles[i].title = "TEMPO";   tiles[i].unit = "km/h";  tiles[i].decimals = 0; break;
    case SENS_COOLANT:     tiles[i].title = "WASSER";  tiles[i].unit = "Grad";  tiles[i].decimals = 0; break;
    case SENS_LOAD:        tiles[i].title = "LAST";    tiles[i].unit = "%";     tiles[i].decimals = 0; break;
    case SENS_BOOST_BAR:   tiles[i].title = "LADE.";   tiles[i].unit = "bar";   tiles[i].decimals = 1; break;
    case SENS_MAP_KPA:     tiles[i].title = "ANSAUG";  tiles[i].unit = "kPa";   tiles[i].decimals = 0; break;
    case SENS_INTAKE_TEMP: tiles[i].title = "LUFT";    tiles[i].unit = "Grad";  tiles[i].decimals = 0; break;
    case SENS_RAIL_BAR:    tiles[i].title = "RAIL";    tiles[i].unit = "bar";   tiles[i].decimals = 0; break;
    case SENS_BATTERY:     tiles[i].title = "BATT.";   tiles[i].unit = "Volt";  tiles[i].decimals = 1; break;
    case SENS_MAF:         tiles[i].title = "MAF";     tiles[i].unit = "g/s";   tiles[i].decimals = 1; break;
    case SENS_OIL_TEMP:    tiles[i].title = "OEL";     tiles[i].unit = "Grad";  tiles[i].decimals = 0; break;
    case SENS_THROTTLE:    tiles[i].title = "DROSS.";  tiles[i].unit = "%";     tiles[i].decimals = 0; break;
    default: break;
  }
}

// --- Gespeicherte Kachel-Belegung aus dem Flash laden ---
void loadTileConfigs() {
  prefs.begin("w169_obd", true); // Nur lesen
  for (int i = 0; i < 8; i++) {
    char key[8];
    sprintf(key, "tile_%d", i);
    int savedSensor = prefs.getInt(key, (int)DEFAULT_TILE_SENSORS[i]);
    if (savedSensor < 0 || savedSensor >= SENSOR_COUNT) {
      savedSensor = (int)DEFAULT_TILE_SENSORS[i];
    }
    tiles[i].sensor = (SensorType)savedSensor;
    applySensorMetadata(i);
  }
  prefs.end();
}

// --- Neue Sensorwahl einer Kachel dauerhaft speichern ---
void saveTileSensor(int index, SensorType sensor) {
  prefs.begin("w169_obd", false); // Lesen & Schreiben
  char key[8];
  sprintf(key, "tile_%d", index);
  prefs.putInt(key, (int)sensor);
  prefs.end();
}

// --- Einzelne Kachel komplett neu zeichnen (bei Touch-Wechsel) ---
void drawSingleTileFrame(int i) {
  gfx->fillRect(tiles[i].x, tiles[i].y, tiles[i].w, tiles[i].h, BLACK);
  gfx->drawRoundRect(tiles[i].x, tiles[i].y, tiles[i].w, tiles[i].h, 5, DARKGREY);
  gfx->drawFastHLine(tiles[i].x, tiles[i].y + 20, tiles[i].w, DARKGREY);

  gfx->setTextSize(1);
  gfx->setTextColor(CYAN);
  gfx->setCursor(tiles[i].x + 6, tiles[i].y + 6);
  gfx->print(tiles[i].title);

  gfx->setTextColor(LIGHTGREY);
  gfx->setCursor(tiles[i].x + 6, tiles[i].y + tiles[i].h - 14);
  gfx->print(tiles[i].unit);

  gfx->setCursor(tiles[i].x + 7, tiles[i].y + 44);
  gfx->setTextSize(2);
  gfx->setTextColor(DARKGREY);
  gfx->print("---");
}

void drawDashboardLayout() {
  gfx->fillScreen(BLACK);
  for (int i = 0; i < 8; i++) {
    drawSingleTileFrame(i);
  }
}

void updateTile(int index, float val, uint16_t color) {
  if (tiles[index].decimals == 0 && (int)val == (int)tiles[index].lastValue) return;
  if (tiles[index].decimals > 0 && abs(val - tiles[index].lastValue) < 0.09) return;

  tiles[index].lastValue = val;

  int boxX = tiles[index].x + 3;
  int boxY = tiles[index].y + 32;
  int boxW = tiles[index].w - 6;
  int boxH = 45;

  gfx->fillRect(boxX, boxY, boxW, boxH, BLACK);

  gfx->setCursor(boxX + 4, boxY + 12);
  gfx->setTextSize(2);
  gfx->setTextColor(color);

  if (tiles[index].decimals == 0) {
    gfx->print((int)val);
  } else {
    gfx->print(val, tiles[index].decimals);
  }
}

// --- Touchscreen abfragen und angetippte Kachel umschalten ---
void handleTouch() {
  if (ts.tirqTouched() && ts.touched()) {
    if (millis() - lastTouchTime < 300) return;
    lastTouchTime = millis();

    TS_Point p = ts.getPoint();

    int touchX = map(p.x, 200, 3800, 0, 320);
    int touchY = map(p.y, 240, 3800, 0, 240);

    for (int i = 0; i < 8; i++) {
      if (touchX >= tiles[i].x && touchX <= (tiles[i].x + tiles[i].w) &&
          touchY >= tiles[i].y && touchY <= (tiles[i].y + tiles[i].h)) {
        
        int nextSensor = ((int)tiles[i].sensor + 1) % SENSOR_COUNT;
        tiles[i].sensor = (SensorType)nextSensor;
        
        applySensorMetadata(i);
        saveTileSensor(i, tiles[i].sensor);
        drawSingleTileFrame(i);

        gfx->drawRoundRect(tiles[i].x, tiles[i].y, tiles[i].w, tiles[i].h, 5, WHITE);
        delay(80);
        gfx->drawRoundRect(tiles[i].x, tiles[i].y, tiles[i].w, tiles[i].h, 5, DARKGREY);
        break;
      }
    }
  }
}

bool pollSensorForTile(int index) {
  float raw = 0;
  float finalVal = 0;
  uint16_t color = WHITE;

  switch (tiles[index].sensor) {
    case SENS_RPM:
      raw = myELM327.rpm();
      finalVal = raw;
      color = (finalVal > WARN_RPM_MAX) ? RED : GREEN;
      break;
    case SENS_SPEED:
      raw = myELM327.kph();
      finalVal = raw;
      break;
    case SENS_COOLANT:
      raw = myELM327.engineCoolantTemp();
      finalVal = raw;
      color = (finalVal > WARN_COOLANT_MAX) ? RED : ORANGE;
      break;
    case SENS_LOAD:
      raw = myELM327.engineLoad();
      finalVal = raw;
      color = (finalVal > WARN_LOAD_MAX) ? YELLOW : WHITE;
      break;
    case SENS_BOOST_BAR:
      raw = myELM327.manifoldPressure();
      finalVal = (raw - ATMOSPHERIC_KPA) / 100.0;
      if (finalVal < 0.0) finalVal = 0.0;
      color = (finalVal > WARN_BOOST_HIGH) ? CYAN : WHITE;
      break;
    case SENS_MAP_KPA:
      raw = myELM327.manifoldPressure();
      finalVal = raw;
      break;
    case SENS_INTAKE_TEMP:
      raw = myELM327.intakeAirTemp();
      finalVal = raw;
      break;
    case SENS_RAIL_BAR:
      raw = myELM327.fuelRailGuagePressure();
      finalVal = raw / 100.0;
      color = (finalVal > WARN_RAIL_HIGH) ? YELLOW : WHITE;
      break;
    case SENS_BATTERY:
      raw = myELM327.batteryVoltage();
      finalVal = raw;
      color = (finalVal < WARN_BATT_MIN) ? RED : GREEN;
      break;
    case SENS_MAF:
      raw = myELM327.mafRate();
      finalVal = raw;
      break;
    case SENS_OIL_TEMP:
      raw = myELM327.oilTemp();
      finalVal = raw;
      color = (finalVal > WARN_OIL_MAX) ? RED : ORANGE;
      break;
    case SENS_THROTTLE:
      raw = myELM327.throttle();
      finalVal = raw;
      break;
    default:
      return true;
  }

  if (myELM327.nb_rx_state == ELM_SUCCESS) {
    updateTile(index, finalVal, color);
    return true;
  } else if (myELM327.nb_rx_state != ELM_GETTING_MSG) {
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  touchSPI.begin(TOUCH_SCK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSPI);
  ts.setRotation(TFT_ROTATION);

  loadTileConfigs();

  gfx->begin();
  gfx->fillScreen(BLACK);
  gfx->setTextSize(2);
  gfx->setTextColor(WHITE);
  gfx->setCursor(15, 30);
  gfx->println("Suche ELM327 BT...");

  SerialBT.begin(ESP_DEVICE_NAME, true);
  SerialBT.setPin(ELM_BT_PIN, 4);

  if (!SerialBT.connect(ELM_BT_NAME)) {
    gfx->setTextColor(RED);
    gfx->setCursor(15, 80);
    gfx->println("BT-Fehler!");
    while (1) delay(100);
  }

  gfx->setCursor(15, 80);
  gfx->println("BT OK! W169 CAN...");

  if (!myELM327.begin(SerialBT, false, OBD_TIMEOUT_MS, OBD_PROTOCOL)) {
    gfx->setTextColor(RED);
    gfx->setCursor(15, 130);
    gfx->println("ELM327 antwortet nicht!");
    while (1) delay(100);
  }

  drawDashboardLayout();
}

void loop() {
  handleTouch();

  if (pollSensorForTile(activeTileIndex)) {
    activeTileIndex++;
    if (activeTileIndex >= 8) {
      activeTileIndex = 0;
    }
  }
}
