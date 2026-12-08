#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==========================================
// 1. PIN DEFINITIONS & SAFETY SETTINGS
// ==========================================
#define PUMP_RELAY_PIN      23      // Via 1kΩ resistor to 2N2222A Base
#define SUMP_FLOAT_PIN      14      // Float switch at submerged motor (LOW = dry/empty)
#define BUZZER_PIN          25      // Active 5V/3.3V piezo buzzer (+)
#define STATUS_LED_PIN      2       // Onboard blue LED

#define OLED_SDA_PIN        21
#define OLED_SCL_PIN        22
#define SCREEN_WIDTH        128
#define SCREEN_HEIGHT       64
#define OLED_ADDRESS        0x3C    // Change to 0x3D if screen stays blank

#define SIGNAL_TIMEOUT_MS   5000    // 5s wireless heartbeat cutoff
#define MAX_PUMP_RUN_MS     20000   // 20s max continuous fill for demo bottle
#define FAULT_COOLDOWN_MS   30000   // Auto-clear runtime watchdog after 30s

// Verified Tank ESP32 (#1) MAC Address
uint8_t transmitterMAC[] = {0x4C, 0xC3, 0x82, 0xEC, 0xC9, 0x70};

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

typedef struct __attribute__((packed)) {
  bool low;       // HIGH = lifted (water present), LOW = dropped (dry)
  bool high;      // HIGH = lifted (water present), LOW = dropped (dry)
  uint32_t heartbeat;
} WaterData;

WaterData receivedData;
WaterData latestData;

bool newDataAvailable = false;
bool haveData = false;
unsigned long lastPacketTime = 0;

bool pumpRunning = false;
bool watchdogTripped = false;
unsigned long pumpStartTime = 0;
unsigned long faultTrippedTime = 0;

String oledLevelText = "WAITING...";
String oledSubText   = "Syncing Tank Node";

portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;

// ==========================================
// 2. BUZZER ALERT PATTERNS
// ==========================================
void triggerBuzzerPattern(int beeps, int onMs, int offMs) {
  for (int i = 0; i < beeps; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(onMs);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < beeps - 1) delay(offMs);
  }
}

// ==========================================
// 3. OLED DISPLAY RENDERER (MATCHES UPLOADED UI)
// ==========================================
void updateOLED() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Outer frame & section dividers
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  display.drawFastHLine(0, 14, 128, SSD1306_WHITE);
  display.drawFastHLine(0, 49, 128, SSD1306_WHITE);

  // Top Header: SMART WATER SYSTEM
  display.setTextSize(1);
  display.setCursor(10, 4);
  display.print("SMART WATER SYSTEM");

  // Middle Section: WATER LEVEL + Big Status + Sub-status
  display.setCursor(31, 17);
  display.print("WATER LEVEL");

  // Center main status text
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(1);
  display.getTextBounds(oledLevelText, 0, 28, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 28);
  display.print(oledLevelText);

  // Center sub-reason text
  display.getTextBounds(oledSubText, 0, 39, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 39);
  display.print(oledSubText);

  // Bottom Footer: MOTOR PUMP: ON / OFF
  String footer = String("MOTOR PUMP: ") + (pumpRunning ? "ON" : "OFF");
  display.getTextBounds(footer, 0, 53, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 53);
  display.print(footer);

  display.display();
}

// ==========================================
// 4. ESP-NOW RECEIVE CALLBACK
// ==========================================
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  if (memcmp(info->src_addr, transmitterMAC, 6) != 0) return;
  if (len != sizeof(WaterData)) return;

  portENTER_CRITICAL(&dataMux);
  memcpy(&receivedData, incomingData, sizeof(WaterData));
  newDataAvailable = true;
  lastPacketTime = millis();
  portEXIT_CRITICAL(&dataMux);
}

void applyPumpOutput() {
  digitalWrite(PUMP_RELAY_PIN, pumpRunning ? HIGH : LOW);
  digitalWrite(STATUS_LED_PIN, pumpRunning ? HIGH : LOW);
}

// ==========================================
// 5. PUMP CONTROL & SUMP DRY-RUN INTERLOCK
// ==========================================
void evaluateSystem(WaterData data, bool sumpEmpty) {
  bool prevPump = pumpRunning;

  // Priority 1: Plausibility check (Top float lifted while bottom float dropped)
  if (data.high == HIGH && data.low == LOW) {
    pumpRunning = false;
    oledLevelText = "SENSOR FAULT";
    oledSubText   = "Check Tank Floats";
    applyPumpOutput();
    if (prevPump) triggerBuzzerPattern(3, 120, 120); // 3 short beeps
    return;
  }

  // Priority 2: Upper Tank is FULL -> Stop normally
  if (data.high == HIGH) {
    pumpRunning = false;
    oledLevelText = "TANK FULL";
    oledSubText   = "Auto Cutoff Active";
    applyPumpOutput();
    return;
  }

  // Priority 3: Tank NOT full, check if lower sump water is below motor level!
  if (sumpEmpty) {
    pumpRunning = false;
    oledLevelText = "SUMP DRY / LOW";
    oledSubText   = "Refill Motor Tank!";
    applyPumpOutput();
    // Sound buzzer if motor was cut off OR if tank is empty and needs water
    if (prevPump || data.low == LOW) {
      triggerBuzzerPattern(2, 250, 150); // Double warning beep
    }
    return;
  }

  // Priority 4: Normal Hysteresis Fill Logic (Sump has water)
  if (data.low == LOW && data.high == LOW) {
    oledLevelText = "LOW WATER";
    if (!watchdogTripped) {
      pumpRunning = true;
      if (!prevPump) pumpStartTime = millis();
      oledSubText = "Tank Empty - Filling";
    } else {
      oledSubText = "Watchdog Cooldown";
    }
  } else {
    // Between LOW (HIGH) and HIGH (LOW)
    oledLevelText = pumpRunning ? "FILLING TANK" : "MEDIUM LEVEL";
    oledSubText   = pumpRunning ? "Pumping Water..." : "Standby Mode";
  }

  applyPumpOutput();
}

// ==========================================
// 6. SETUP & MAIN LOOP
// ==========================================
void setup() {
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(SUMP_FLOAT_PIN, INPUT_PULLUP);

  digitalWrite(PUMP_RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(STATUS_LED_PIN, LOW);

  Serial.begin(115200);
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED allocation failed! Check wiring or 0x3C/0x3D address.");
  } else {
    updateOLED();
  }

  WiFi.mode(WIFI_STA);
  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);

  Serial.print("Motor ESP32 #2 MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed!");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("Motor Receiver + OLED + Sump Guard Ready.");
}

void loop() {
  unsigned long now = millis();
  WaterData currentData;
  bool dataAvailable = false;
  unsigned long lastRxSnapshot = 0;

  portENTER_CRITICAL(&dataMux);
  if (newDataAvailable) {
    memcpy(&currentData, &receivedData, sizeof(WaterData));
    newDataAvailable = false;
    dataAvailable = true;
  }
  lastRxSnapshot = lastPacketTime;
  portEXIT_CRITICAL(&dataMux);

  // Sump float: LOW = dropped down (no water at motor), HIGH = lifted by water
  bool sumpEmpty = (digitalRead(SUMP_FLOAT_PIN) == LOW);

  if (dataAvailable) {
    latestData = currentData;
    haveData = true;
    evaluateSystem(latestData, sumpEmpty);
    updateOLED();
  }

  // Failsafe 1: Cut pump immediately if sump goes dry between wireless packets
  if (pumpRunning && sumpEmpty) {
    pumpRunning = false;
    oledLevelText = "SUMP DRY / LOW";
    oledSubText   = "Motor Cut - No Water";
    applyPumpOutput();
    updateOLED();
    triggerBuzzerPattern(2, 250, 150);
  }

  // Failsafe 2: Cut pump if Tank ESP32 goes offline > 5 seconds
  if (haveData && pumpRunning && (now - lastRxSnapshot > SIGNAL_TIMEOUT_MS)) {
    pumpRunning = false;
    oledLevelText = "SIGNAL LOST";
    oledSubText   = "Tank Node Offline";
    applyPumpOutput();
    updateOLED();
    triggerBuzzerPattern(3, 200, 150); // 3 beeps for signal lost
  }

  // Failsafe 3: Max runtime exceeded (20s)
  if (pumpRunning && (now - pumpStartTime > MAX_PUMP_RUN_MS)) {
    pumpRunning = false;
    watchdogTripped = true;
    faultTrippedTime = now;
    oledLevelText = "MAX RUN TIMEOUT";
    oledSubText   = "Check Pipe / Flow";
    applyPumpOutput();
    updateOLED();
    triggerBuzzerPattern(4, 200, 150); // 4 beeps for max runtime exceeded
  }

  // Auto-clear runtime watchdog after 30s cooldown
  if (watchdogTripped && (now - faultTrippedTime > FAULT_COOLDOWN_MS)) {
    watchdogTripped = false;
  }

  delay(50);
}
