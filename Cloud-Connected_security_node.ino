#include <WiFi.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"
#include "secrets.h"

// --------------------
// HC-SR04
// --------------------
#define TRIG_PIN 5
#define ECHO_PIN 18

// --------------------
// Adafruit IO Server
// --------------------
#define AIO_SERVER "io.adafruit.com"
#define AIO_SERVERPORT 1883

// --------------------
// MQTT
// --------------------
WiFiClient client;

Adafruit_MQTT_Client mqtt(
  &client,
  AIO_SERVER,
  AIO_SERVERPORT,
  AIO_USERNAME,
  AIO_KEY
);

// --------------------
// Adafruit IO Feed
// --------------------
Adafruit_MQTT_Publish distanceFeed =
  Adafruit_MQTT_Publish(
    &mqtt,
    AIO_USERNAME "/feeds/distance"
  );

// --------------------
// Timing
// --------------------
unsigned long previousMillis = 0;
const unsigned long interval = 2000;


// ==================================================
// Connect to WiFi
// ==================================================
void connectWiFi() {

  Serial.print("Connecting to WiFi");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}


// ==================================================
// Connect to Adafruit IO MQTT
// ==================================================
void connectMQTT() {

  while (!mqtt.connected()) {

    Serial.print("Connecting to Adafruit IO... ");

    int8_t status = mqtt.connect();

    if (status == 0) {

      Serial.println("Connected!");

    }
    else {

      Serial.print("Failed, status = ");
      Serial.println(status);

      mqtt.disconnect();

      Serial.println("Retrying in 2 seconds...");

      delay(2000);
    }
  }
}


// ==================================================
// Read Distance from HC-SR04
// ==================================================
float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  // No echo received
  if (duration == 0) {

    return -1;
  }

  float distance = (duration / 2.0) * 0.0343;

  return distance;
}


// ==================================================
// Setup
// ==================================================
void setup() {

  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  Serial.println();
  Serial.println("================================");
  Serial.println("Project 3 - Cloud Security Node");
  Serial.println("================================");
  Serial.println();

  // Connect WiFi
  connectWiFi();

  // Connect MQTT
  connectMQTT();
}


// ==================================================
// Main Loop
// ==================================================
void loop() {

  // Reconnect WiFi if disconnected
  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("WiFi disconnected!");
    connectWiFi();
  }

  // Reconnect MQTT if disconnected
  if (!mqtt.connected()) {

    Serial.println("MQTT disconnected!");
    connectMQTT();
  }

  // Process MQTT packets
  mqtt.processPackets(100);

  unsigned long currentMillis = millis();

  // Send data every 2 seconds
  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    // Read ultrasonic distance
    float distance = readDistance();

    if (distance < 0) {

      Serial.println("No object detected");
      Serial.println("------------------------");

      return;
    }

    // Display distance
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    // Publish distance to Adafruit IO
    if (distanceFeed.publish(distance)) {

      Serial.println("Data sent to Adafruit IO");

    }
    else {

      Serial.println("Failed to send data");
    }

    Serial.println("------------------------");
  }
}