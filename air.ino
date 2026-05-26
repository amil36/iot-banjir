#include <WiFi.h>
#include <PubSubClient.h>

// ======================
// WIFI
// ======================

const char* ssid = "nama wifi";
const char* password = "password";

// ======================
// MQTT
// ======================

const char* mqtt_server = "broker.hivemq.com";

WiFiClient espClient;
PubSubClient client(espClient);

// ======================
// PIN
// ======================

#define TRIG_PIN 5
#define ECHO_PIN 18

#define LED_HIJAU 12
#define LED_KUNING 13
#define LED_MERAH 14

#define BUZZER 27
#define BUTTON 26

// ======================
// GLOBAL
// ======================

bool alarmAktif = false;
bool sudahBahaya = false;

// ======================
// WIFI CONNECT
// ======================

void setup_wifi() {

 delay(10);

 Serial.println();
 Serial.print("Connecting to ");
 Serial.println(ssid);

 WiFi.begin(ssid, password);

 while (WiFi.status() != WL_CONNECTED) {

  delay(500);
  Serial.print(".");
 }

 Serial.println("");
 Serial.println("WiFi Connected!");
}

// ======================
// MQTT RECONNECT
// ======================

void reconnect_mqtt() {

 while (!client.connected()) {

  Serial.print("Connecting MQTT...");

  String clientId = "ESP32Client-";
  clientId += String(random(0xffff), HEX);

  if (client.connect(clientId.c_str())) {

   Serial.println("connected");

  } else {

   Serial.print("failed, rc=");
   Serial.print(client.state());

   delay(2000);
  }
 }
}

// ======================
// ULTRASONIC
// ======================

float getDistance() {

 digitalWrite(TRIG_PIN, LOW);
 delayMicroseconds(2);

 digitalWrite(TRIG_PIN, HIGH);
 delayMicroseconds(10);

 digitalWrite(TRIG_PIN, LOW);

 long duration = pulseIn(ECHO_PIN, HIGH);

 float distance = duration * 0.034 / 2;

 return distance;
}

// ======================
// SETUP
// ======================

void setup() {

 Serial.begin(115200);

 pinMode(TRIG_PIN, OUTPUT);
 pinMode(ECHO_PIN, INPUT);

 pinMode(LED_HIJAU, OUTPUT);
 pinMode(LED_KUNING, OUTPUT);
 pinMode(LED_MERAH, OUTPUT);

 pinMode(BUZZER, OUTPUT);

 pinMode(BUTTON, INPUT_PULLUP);

 setup_wifi();

 client.setServer(mqtt_server, 1883);
}

// ======================
// LOOP
// ======================

void loop() {

 if (!client.connected()) {
  reconnect_mqtt();
 }

 client.loop();

 float distance = getDistance();

 String statusAir = "AMAN";

 // RESET LED
 digitalWrite(LED_HIJAU, LOW);
 digitalWrite(LED_KUNING, LOW);
 digitalWrite(LED_MERAH, LOW);

 // ======================
 // STATUS LOGIC
 // ======================

 // AMAN
 if (distance > 20) {

  digitalWrite(LED_HIJAU, HIGH);

  statusAir = "AMAN";

  alarmAktif = false;
 }

 // SIAGA
 else if (distance > 15) {

  digitalWrite(LED_KUNING, HIGH);

  statusAir = "SIAGA";

  alarmAktif = false;
 }

 // BAHAYA
 else {

  digitalWrite(LED_MERAH, HIGH);

  statusAir = "BAHAYA";

  if (!sudahBahaya) {

   alarmAktif = true;
   sudahBahaya = true;
  }
 }

 // RESET STATUS BAHAYA
 if (distance > 15) {

  sudahBahaya = false;
 }

 // BUTTON RESET
 if (digitalRead(BUTTON) == LOW) {

  Serial.println("Alarm Reset");

  alarmAktif = false;

  noTone(BUZZER);
 }

 // ======================
 // BUZZER
 // ======================

 if (alarmAktif) {

  tone(BUZZER, 4000);

 } else {

  noTone(BUZZER);
 }

 // ======================
 // SERIAL MONITOR
 // ======================

 Serial.print("Jarak Air: ");
 Serial.print(distance);
 Serial.print(" cm | Status: ");
 Serial.println(statusAir);

 // ======================
 // MQTT SEND
 // ======================

 String payload = "{";
 payload += "\"jarak\":";
 payload += String(distance);
 payload += ",";
 payload += "\"status\":\"";
 payload += statusAir;
 payload += "\"}";

 client.publish("banjir/data", payload.c_str());

 delay(2000);
}