
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

// ESP32-2 Receiver MAC Address
uint8_t motorReceiverMAC[] = {
  0x4C, 0xC3, 0x82, 0xED, 0x43, 0x3C
};

#define LOW_FLOAT_PIN   18
#define HIGH_FLOAT_PIN  19
#define STATUS_LED_PIN  2

// This structure MUST match the receiver
typedef struct __attribute__((packed)) {
  bool low;
  bool high;
  uint32_t heartbeat;
} WaterData;

WaterData txData;
uint32_t counter = 0;

void OnDataSent(const wifi_tx_info_t *info,
                esp_now_send_status_t status) {
  Serial.println(
    status == ESP_NOW_SEND_SUCCESS
    ? "TX: Delivered"
    : "TX: FAILED"
  );
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(LOW_FLOAT_PIN, INPUT_PULLUP);
  pinMode(HIGH_FLOAT_PIN, INPUT_PULLUP);
  pinMode(STATUS_LED_PIN, OUTPUT);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_err_t channelResult =
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (channelResult != ESP_OK) {
    Serial.println("Channel configuration failed!");
    return;
  }

  Serial.print("Transmitter MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed!");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, motorReceiverMAC, 6);
  peerInfo.channel = 1;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add receiver!");
    return;
  }

  Serial.println("Transmitter Ready!");
}

void loop() {

  // Read the two float switches
  txData.low = (digitalRead(LOW_FLOAT_PIN) == HIGH);
  txData.high = (digitalRead(HIGH_FLOAT_PIN) == HIGH);

  // Increase heartbeat
  txData.heartbeat = ++counter;

  Serial.printf(
    "HB: %lu | LOW: %d | HIGH: %d\n",
    txData.heartbeat,
    txData.low,
    txData.high
  );

  // Transmit information
  esp_err_t result = esp_now_send(
    motorReceiverMAC,
    (uint8_t *)&txData,
    sizeof(txData)
  );

  if (result != ESP_OK) {
    Serial.print("Send request error: ");
    Serial.println(esp_err_to_name(result));
  }

  digitalWrite(STATUS_LED_PIN, HIGH);
  delay(80);
  digitalWrite(STATUS_LED_PIN, LOW);

  delay(920);
}
