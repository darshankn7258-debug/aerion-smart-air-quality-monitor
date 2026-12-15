#define BLYNK_TEMPLATE_ID   "TMPL3iIYgdJ-s"
#define BLYNK_TEMPLATE_NAME "AERION Smart Air Quality Monitor 2"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// AERION - SMART AIR QUALITY MONITOR (BLYNK)
// ESP32 + PMS5003 + DHT11 + MQ135 + LCD + FAN
// ==========================================

char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

// ---------- PIN CONFIGURATION ----------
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

// 2N2222 transistor driving Active-LOW 5V relay:
// HIGH turns transistor ON  -> Relay IN goes LOW  -> Fan ON
// LOW  turns transistor OFF -> Relay IN floats    -> Fan OFF
#define FAN_ON  HIGH
#define FAN_OFF LOW

// ---------- OBJECTS ----------
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Change to 0x3F if LCD stays blank
BlynkTimer timer;

// ---------- SENSOR & STATE VARIABLES ----------
uint16_t pm1 = 0, pm25 = 0, pm10 = 0;
bool pmsValid = false, dhtValid = false, gasValid = false;
bool fanState = false;
bool manualFanOverride = false;
float temperature = NAN, humidity = NAN;
int gasValue = 0, lcdPage = 0;
unsigned long lastPmsFrame = 0;

// ---------- AIR QUALITY THRESHOLDS (PM2.5) ----------
const uint16_t GOOD_LIMIT = 15;
const uint16_t MODERATE_LIMIT = 35;

// Manual Fan Switch on Blynk V5 (1 = Force ON, 0 = Auto mode)
BLYNK_WRITE(V5) {
  manualFanOverride = (param.asInt() == 1);
}

void readPMS() {
  static uint8_t frame[32], pos = 0;
  while (Serial2.available() > 0) {
    uint8_t b = Serial2.read();
    if (pos == 0) {
      if (b == 0x42) frame[pos++] = b;
      continue;
    }
    if (pos == 1) {
      if (b == 0x4D) frame[pos++] = b;
      else {
        pos = (b == 0x42) ? 1 : 0;
        if (pos == 1) frame[0] = 0x42;
      }
      continue;
    }
    frame[pos++] = b;
    if (pos == 32) {
      uint16_t len = ((uint16_t)frame[2] << 8) | frame[3];
      uint16_t sum = 0;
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

void updateAll() {
  // 1. Read DHT11
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t) && !isnan(h) && t >= 0 && t <= 50 && h >= 0 && h <= 100) {
    temperature = t;
    humidity = h;
    dhtValid = true;
  } else {
    dhtValid = false;
  }

  // 2. Read MQ135
  int raw = analogRead(MQ135_PIN);
  gasValid = (raw >= 0 && raw <= 4095);
  if (gasValid) gasValue = raw;

  // 3. Update LEDs, Buzzer, and Exhaust Fan
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  String status = "NO PMS";
  bool autoFan = false;

  if (pmsValid) {
    if (pm25 <= GOOD_LIMIT) {
      digitalWrite(GREEN_LED, HIGH);
      status = "GOOD";
    } else if (pm25 <= MODERATE_LIMIT) {
      digitalWrite(YELLOW_LED, HIGH);
      status = "MODERATE";
    } else {
      digitalWrite(RED_LED, HIGH);
      digitalWrite(BUZZER_PIN, HIGH);
      autoFan = true;
      status = "POOR";
    }
  }

  fanState = autoFan || manualFanOverride;
  digitalWrite(FAN_PIN, fanState ? FAN_ON : FAN_OFF);

  // 4. Send live data to Blynk (matches V0-V5 dashboard)
  if (dhtValid) {
    Blynk.virtualWrite(V0, temperature);
    Blynk.virtualWrite(V1, humidity);
  }
  Blynk.virtualWrite(V2, pmsValid ? pm25 : 0);
  Blynk.virtualWrite(V3, pmsValid ? pm10 : 0);
  if (gasValid) {
    Blynk.virtualWrite(V4, gasValue);
  }
  Blynk.virtualWrite(V5, fanState ? 1 : 0);

  // 5. Serial Monitor output
  Serial.printf("Temp:%.1fC Hum:%.0f%% PM2.5:%u PM10:%u Gas:%d Status:%s Fan:%s\n",
                temperature, humidity, pm25, pm10, gasValue,
                status.c_str(), fanState ? "ON" : "OFF");

  // 6. LCD page cycle
  lcd.clear();
  lcd.setCursor(0, 0);
  if (lcdPage == 0) {
    if (pmsValid) {
      char b[17];
      snprintf(b, sizeof(b), "P2.5:%u P10:%u", pm25, pm10);
      lcd.print(b);
    } else {
      lcd.print("PMS: No data");
    }
    lcd.setCursor(0, 1);
    lcd.print("Air: " + status);
  } else if (lcdPage == 1) {
    if (dhtValid) {
      lcd.print("Temp:");
      lcd.print(temperature, 1);
      lcd.print(" C");
    } else {
      lcd.print("Temp: Sensor Err");
    }
    lcd.setCursor(0, 1);
    if (dhtValid) {
      lcd.print("Humidity:");
      lcd.print(humidity, 0);
      lcd.print("%");
    } else {
      lcd.print("Humidity: Error");
    }
  } else {
    lcd.print("MQ135 GAS LEVEL");
    lcd.setCursor(0, 1);
    if (gasValid) {
      lcd.print("Gas Value: ");
      lcd.print(gasValue);
    } else {
      lcd.print("Gas: Sensor Err");
    }
  }
  if (++lcdPage > 2) lcdPage = 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, FAN_OFF);

  Serial2.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);
  analogReadResolution(12);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("AERION + BLYNK");
  lcd.setCursor(0, 1);
  lcd.print("Connecting...");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2500L, updateAll);
}

void loop() {
  readPMS();
  Blynk.run();
  timer.run();
}
