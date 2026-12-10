#include "DHT.h"

#define DHTPIN 2
#define DHTTYPE DHT11
#define TRIG_PIN 5
#define ECHO_PIN 6

DHT dht(DHTPIN, DHTTYPE);

const unsigned long DIST_INTERVAL = 100;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long SEND_INTERVAL = 500;

unsigned long lastDistTime = 0;
unsigned long lastDhtTime = 0;
unsigned long lastSendTime = 0;

long distanceCm = 0;
float temperature = 0;
float humidity = 0;
bool dht0k = false;

void setup() {
    Serial.begin(9600);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    dht.begin();
}

void loop() {
  unsigned long now = millis();

  if (now - lastDistTime >= DIST_INTERVAL) {
    lastDistTime = now;
    distanceCm = readDistance();
  }

  if (now - lastDhtTime >= DHT_INTERVAL) {
    lastDhtTime = now;
    readClimate();
  }

  if (now - lastSendTime >= SEND_INTERVAL){
    lastSendTime = now;
    sendJson();
  }
}


long readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 00) {
    return -1;
  }
  return (duration / 2) / 29.4;
}

void readClimate(){
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) ||isnan(t)) {
    return;
  }
  humidity = h;
  temperature = t;
  dht0k = true;
}

void sendJson() {
  if (!dht0k ||distanceCm < 0) {
    return; 
  }

Serial.print("{\"dist\":");
Serial.print(distanceCm);
Serial.print("{\"temp\":");
Serial.print(temperature, 1);
Serial.print("{\"hum\":");
Serial.print(humidity,0);
Serial.println("}");
}
