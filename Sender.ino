#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu; // gyroscope 

#define HEART_RATE_PIN 34
#define GSR_PIN 35

#define ACC_THRESHOLD 10.0       // acceleration threshold for seizure detection
#define HR_THRESHOLD 3300       // heart rate threshold
#define GSR_THRESHOLD 2500      // GSR threshold

uint8_t receiverMac[] = {0x38, 0x18, 0x2B, 0xEA, 0xF6, 0x10}; // Replace with your ESP32B MAC : adress for reciever 

typedef struct struct_message {
  bool seizureDetected;
} struct_message;

struct_message myData;

bool motionDetected = false;
int motionEvents = 0;
int motionToggle = 0;

void onSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Send status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

int readAveraged(uint8_t pin, int samples = 5) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(10);
  }
  return sum / samples;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(27, 14);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found!");
    while (1);
  }

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMac, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  int heartRate = readAveraged(HEART_RATE_PIN);
  int gsr = readAveraged(GSR_PIN);

  float accMag = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  Serial.print("Acc Magnitude: ");
  Serial.println(accMag, 2);

  motionDetected = accMag > ACC_THRESHOLD;
// gyroscope checker 
  if (motionDetected) {
    motionToggle++;  // increment every time motion is detected

    // Increment motionEvents only on every second motion detection
    if (motionToggle % 2 == 0) {
      motionEvents++;
      Serial.print("Motion above threshold. motionEvents = ");
      Serial.println(motionEvents);
    } else {
      Serial.println("Motion detected but not counting this event.");
    }
  } else {
    motionEvents = 0;
    motionToggle = 0; // reset toggle if no motion
    Serial.println("No significant motion. motionEvents reset to 0.");
  }

  bool seizure = false;

  if (motionEvents >= 3) seizure = true;
  if (heartRate > HR_THRESHOLD || heartRate < 200) seizure = true;
  if (gsr > GSR_THRESHOLD) seizure = true;

  myData.seizureDetected = seizure;
  esp_now_send(receiverMac, (uint8_t *)&myData, sizeof(myData));

  if (seizure) {
    Serial.println("🚨7 Seizure detected! Alert sent.");
  } else {
    Serial.println("✅ Everything alright.");
  }

  Serial.print("Heart Rate: ");
  Serial.print(heartRate);
  Serial.print(", GSR: ");
  Serial.print(gsr);
  Serial.print(", AccX: ");
  Serial.print(a.acceleration.x, 2);
  Serial.print(", AccY: ");
  Serial.print(a.acceleration.y, 2);
  Serial.print(", AccZ: ");
  Serial.println(a.acceleration.z, 2);

  Serial.println("────────────────────────────");

  delay(2000);
}

