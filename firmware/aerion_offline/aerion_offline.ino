#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// AERION - SMART AIR QUALITY MONITOR (OFFLINE)
// ESP32 + PMS5003 + DHT11 + MQ135 + LCD + FAN
// ==========================================

#define DHT_PIN     4
#define DHT_TYPE    DHT11
#define PMS_RX      16
#define PMS_TX      17
#define MQ135_PIN   34
#define GREEN_LED   25
#define YELLOW_LED  26
#define RED_LED     27
#define BUZZER_PIN  18
#define FAN_PIN     23

#define FAN_ON  HIGH
#define FAN_OFF LOW

DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

uint16_t pm1 = 0, pm25 = 0, pm10 = 0;
bool pmsValid = false, dhtValid = false, gasValid = false, fanState = false;
float temperature = NAN, humidity = NAN;
int gasValue = 0, lcdPage = 0;
unsigned long lastPmsFrame = 0, lastDhtRead = 0, lastGasRead = 0, lastLcdUpdate = 0, lastSerialUpdate = 0;

const uint16_t GOOD_LIMIT = 15;
const uint16_t MODERATE_LIMIT = 35;

void readPMS() {
  static uint8_t frame[32], pos = 0;
  while (Serial2.available() > 0) {
    uint8_t b = Serial2.read();
    if (pos == 0) { if (b == 0x42) frame[pos++] = b; continue; }
    if (pos == 1) {
      if (b == 0x4D) frame[pos++] = b;
      else { pos = (b == 0x42) ? 1 : 0; if (pos == 1) frame[0] = 0x42; }
      continue;
    }
    frame[pos++] = b;
    if (pos == 32) {
      uint16_t len = ((uint16_t)frame[2] << 8) | frame[3], sum = 0;
      for (int i = 0; i < 30; i++) sum += frame[i];
      uint16_t rx = ((uint16_t)frame[30] << 8) | frame[31];
      if (len == 28 && sum == rx) {
        pm1  = ((uint16_t)frame[12] << 8) | frame[13];
        pm25 = ((uint16_t)frame[14] << 8) | frame[15];
        pm10 = ((uint16_t)frame[16] << 8) | frame[17];
        pmsValid = true;
        lastPmsFrame = millis();
      }
      pos = 0;
    }
  }
  if (millis() - lastPmsFrame > 5000) pmsValid = false;
}

void readDHT() {
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t) && !isnan(h) && t >= 0 && t <= 50 && h >= 0 && h <= 100) {
    temperature = t; humidity = h; dhtValid = true;
  } else { dhtValid = false; }
}

void readGasSensor() {
  int raw = analogRead(MQ135_PIN);
  if (raw >= 0 && raw <= 4095) { gasValue = raw; gasValid = true; }
  else { gasValid = false; }
}

void updateIndicators() {
  digitalWrite(GREEN_LED, LOW); digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW); digitalWrite(BUZZER_PIN, LOW);
  if (!pmsValid) { fanState = false; digitalWrite(FAN_PIN, FAN_OFF); return; }
  if (pm25 <= GOOD_LIMIT) {
    digitalWrite(GREEN_LED, HIGH); fanState = false; digitalWrite(FAN_PIN, FAN_OFF);
  } else if (pm25 <= MODERATE_LIMIT) {
    digitalWrite(YELLOW_LED, HIGH); fanState = false; digitalWrite(FAN_PIN, FAN_OFF);
  } else {
    digitalWrite(RED_LED, HIGH); digitalWrite(BUZZER_PIN, HIGH);
    fanState = true; digitalWrite(FAN_PIN, FAN_ON);
  }
}

void displayAirQuality() {
  lcd.clear(); lcd.setCursor(0, 0);
  if (pmsValid) { char b[17]; snprintf(b, sizeof(b), "P2.5:%u P10:%u", pm25, pm10); lcd.print(b); }
  else { lcd.print("PMS: No data"); }
  lcd.setCursor(0, 1);
  if (!pmsValid) lcd.print("Check PMS sensor");
  else if (pm25 <= GOOD_LIMIT) lcd.print("Air: GOOD");
  else if (pm25 <= MODERATE_LIMIT) lcd.print("Air: MODERATE");
  else lcd.print("Air: POOR FAN:ON");
}

void displayEnvironment() {
  lcd.clear(); lcd.setCursor(0, 0);
  if (dhtValid) { lcd.print("Temp:"); lcd.print(temperature, 1); lcd.print(" C"); }
  else { lcd.print("Temp: Sensor Err"); }
  lcd.setCursor(0, 1);
  if (dhtValid) { lcd.print("Humidity:"); lcd.print(humidity, 0); lcd.print("%"); }
  else { lcd.print("Humidity: Error"); }
}

void displayGas() {
  lcd.clear(); lcd.setCursor(0, 0); lcd.print("MQ135 GAS LEVEL");
  lcd.setCursor(0, 1);
  if (gasValid) { lcd.print("Gas Value: "); lcd.print(gasValue); }
  else { lcd.print("Gas: Sensor Err"); }
}

void printReadings() {
  Serial.println("\n======= AERION MONITOR =======");
  Serial.print("Temperature: "); if (dhtValid) { Serial.print(temperature); Serial.println(" C"); } else Serial.println("ERROR");
  Serial.print("Humidity: "); if (dhtValid) { Serial.print(humidity); Serial.println(" %"); } else Serial.println("ERROR");
  if (pmsValid) {
    Serial.print("PM1.0: "); Serial.println(pm1);
    Serial.print("PM2.5: "); Serial.println(pm25);
    Serial.print("PM10: "); Serial.println(pm10);
  } else Serial.println("PMS5003: NO DATA");
  Serial.print("MQ135 Gas Value: "); if (gasValid) Serial.println(gasValue); else Serial.println("ERROR");
  Serial.print("Exhaust Fan: "); Serial.println(fanState ? "ON" : "OFF");
  Serial.println("==============================");
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT); digitalWrite(FAN_PIN, FAN_OFF);
  Serial2.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);
  analogReadResolution(12); analogSetPinAttenuation(MQ135_PIN, ADC_11db);
  pinMode(GREEN_LED, OUTPUT); pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT); pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(GREEN_LED, LOW); digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW); digitalWrite(BUZZER_PIN, LOW);
  dht.begin();
  Wire.begin(21, 22); lcd.init(); lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("AERION SYSTEM");
  lcd.setCursor(0, 1); lcd.print("Starting...");
  Serial.println("AERION SMART AIR MONITOR");
  delay(2000);
  readDHT(); readGasSensor();
  lcdPage = 0; displayAirQuality(); lastLcdUpdate = millis();
}

void loop() {
  unsigned long now = millis();
  readPMS();
  if (now - lastDhtRead >= 2500) { lastDhtRead = now; readDHT(); }
  if (now - lastGasRead >= 1000) { lastGasRead = now; readGasSensor(); }
  updateIndicators();
  if (now - lastSerialUpdate >= 2500) { lastSerialUpdate = now; printReadings(); }
  if (now - lastLcdUpdate >= 3000) {
    lastLcdUpdate = now;
    if (++lcdPage > 2) lcdPage = 0;
    if (lcdPage == 0) displayAirQuality();
    else if (lcdPage == 1) displayEnvironment();
    else displayGas();
  }
  delay(10);
}
