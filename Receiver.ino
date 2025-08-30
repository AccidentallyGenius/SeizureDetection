#include <esp_now.h>
#include <WiFi.h>

#define LED_PIN 2

typedef struct struct_message {
  bool seizureDetected;
} struct_message;

struct_message incomingData;

void onReceive(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  memcpy(&incomingData, data, sizeof(incomingData));

  if (incomingData.seizureDetected) {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("Seizure alert received! LED ON");
  } else {
    digitalWrite(LED_PIN, LOW);
    Serial.println("All clear. LED OFF");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(LED_PIN, OUTPUT);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);
}

void loop() {
  // Nothing needed here
}
