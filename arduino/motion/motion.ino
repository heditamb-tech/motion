/*
  Motion - stap 4
  Leest de ultrasoon en de thermistor uit zonder delay(),
  telt push-ups, meet de plank-tijd
  en stuurt alles als JSON naar de computer.
  (De DHT11 werkte niet en is vervangen door de thermistor.)
*/

// ---------- Pinnen ----------
#define TRIG_PIN 5
#define ECHO_PIN 6
#define THERM_PIN A0

// ---------- Thermistor-instellingen ----------
const float R_FIXED   = 10000.0;  // de vaste weerstand van 10 kOhm
const float R_NOMINAL = 10000.0;  // weerstand van de thermistor bij 25 graden
const float T_NOMINAL = 25.0;     // die 25 graden
const float B_COEFF   = 3950.0;   // B-waarde: hoe sterk de thermistor reageert

// ---------- Timing met millis() ----------
const unsigned long DIST_INTERVAL  = 100;   // afstand elke 0,1 s meten
const unsigned long THERM_INTERVAL = 1000;  // temperatuur elke seconde
const unsigned long SEND_INTERVAL  = 500;   // elke 0,5 s JSON versturen

unsigned long lastDistTime  = 0;
unsigned long lastThermTime = 0;
unsigned long lastSendTime  = 0;

// ---------- Laatste metingen ----------
long distanceCm = 0;
int thermRaw = 0;         // ruwe waarde van A0 (0-1023)
float temperature = 0;    // omgezet naar graden Celsius

// ---------- Modus ----------
// 0 = push-ups, 1 = plank, 2 = eigen oefening
int mode = 0;

// ---------- Grenzen (in cm) ----------
int pushLow  = 10;
int pushHigh = 25;
int customLow  = 15;
int customHigh = 40;
int plankMax = 50;
int sagLimit = 15;

// ---------- Reps ----------
int reps = 0;
bool isDown = false;

// ---------- Plank ----------
bool planking = false;
unsigned long plankStart = 0;
unsigned long plankSeconds = 0;
bool hipsSag = false;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(THERM_PIN, INPUT);
  readThermistor();   // meteen een eerste meting
}

void loop() {
  unsigned long now = millis();

  if (now - lastDistTime >= DIST_INTERVAL) {
    lastDistTime = now;
    distanceCm = readDistance();
    updateExercise(now);
  }

  if (now - lastThermTime >= THERM_INTERVAL) {
    lastThermTime = now;
    readThermistor();
  }

  if (now - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = now;
    sendJson();
  }
}

// Meet de afstand in cm met de ultrasoon
long readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return -1;
  }
  return (duration / 2) / 29.4;
}

// Leest de thermistor en zet de waarde om naar graden Celsius
void readThermistor() {
  thermRaw = analogRead(THERM_PIN);   // stap 1: ruwe waarde 0-1023

  if (thermRaw <= 0 || thermRaw >= 1023) {
    return;   // 0 of 1023 = draad los: meting overslaan
  }

  // stap 2: ruwe waarde -> weerstand van de thermistor (in Ohm)
  float rTherm = R_FIXED * (1023.0 / thermRaw - 1.0);

  // stap 3: weerstand -> temperatuur (B-formule), eerst in Kelvin
  float tempK = 1.0 / (1.0 / (T_NOMINAL + 273.15) + log(rTherm / R_NOMINAL) / B_COEFF);
  temperature = tempK - 273.15;   // Kelvin -> Celsius
}

// Kiest welke oefening gecontroleerd wordt
void updateExercise(unsigned long now) {
  if (distanceCm < 0) {
    return;
  }
  if (mode == 0) {
    countReps(pushLow, pushHigh);
  } else if (mode == 1) {
    updatePlank(now);
  } else if (mode == 2) {
    countReps(customLow, customHigh);
  }
}

// Telt een rep als je eerst laag en daarna weer hoog bent
void countReps(int low, int high) {
  if (!isDown && distanceCm <= low) {
    isDown = true;
  } else if (isDown && distanceCm >= high) {
    isDown = false;
    reps++;
  }
}

// Meet hoe lang je in plank ligt en of je heupen zakken
void updatePlank(unsigned long now) {
  if (distanceCm <= plankMax) {
    if (!planking) {
      planking = true;
      plankStart = now;
    }
    plankSeconds = (now - plankStart) / 1000;
    hipsSag = distanceCm < sagLimit;
  } else {
    planking = false;
    hipsSag = false;
  }
}

// Stuurt één JSON-lijn, bv.
// {"dist":23,"raw":520,"temp":21.5,"mode":0,"reps":5,"plank":0,"sag":0}
void sendJson() {
  if (distanceCm < 0) {
    return;
  }
  Serial.print("{\"dist\":");
  Serial.print(distanceCm);
  Serial.print(",\"raw\":");
  Serial.print(thermRaw);
  Serial.print(",\"temp\":");
  Serial.print(temperature, 1);
  Serial.print(",\"mode\":");
  Serial.print(mode);
  Serial.print(",\"reps\":");
  Serial.print(reps);
  Serial.print(",\"plank\":");
  Serial.print(plankSeconds);
  Serial.print(",\"sag\":");
  Serial.print(hipsSag ? 1 : 0);
  Serial.println("}");
}