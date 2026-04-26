#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define VPIN_MAIN_FLOW    V0
#define VPIN_BRANCH1_FLOW V1
#define VPIN_BRANCH2_FLOW V2
#define VPIN_LEAK_LED     V3

const int sensor1Pin = 32;
const int sensor2Pin = 33;
const int sensor3Pin = 27;
const int pressurePin = 34;

const float factor1 = 711.0;
const float factor2 = 1351.2;
const float factor3 = 644.0;
const float V_OFFSET = 0.33;       
const float P_MULTIPLIER = 400.0;  
const float PRESSURE_DROP_ALARM = 15.0;

volatile unsigned long pulseCount1 = 0;
volatile unsigned long pulseCount2 = 0;
volatile unsigned long pulseCount3 = 0;

int globalLeakState = 0;
int lastLeakState = -1;

float baselinePressure = 0.0;
bool baselineSet = false;

#define BLYNK_INTERVAL_MS 5000
unsigned long lastBlynkTime = 0;
unsigned long lastSerialTime = 0; 

void IRAM_ATTR countPulse1() { pulseCount1++; }
void IRAM_ATTR countPulse2() { pulseCount2++; }
void IRAM_ATTR countPulse3() { pulseCount3++; }

void handleNotifications(int leakStatus) {
  if (leakStatus == 1 && lastLeakState != 1) {
    Blynk.logEvent("leak_detected", "WARNING: Water leak detected!");
    Serial.println("Blynk notification sent: Leak detected.");
  }
  if (leakStatus == 0 && lastLeakState == 1) {
    Blynk.logEvent("leak_resolved", "Leak resolved. Flow is normal.");
    Serial.println("Blynk notification sent: Leak resolved.");
  }
  lastLeakState = leakStatus;
}

void setup() {
  Serial.begin(115200);

  pinMode(sensor1Pin, INPUT_PULLUP);
  pinMode(sensor2Pin, INPUT_PULLUP);
  pinMode(sensor3Pin, INPUT_PULLUP);
  pinMode(pressurePin, INPUT);

  attachInterrupt(digitalPinToInterrupt(sensor1Pin), countPulse1, FALLING);
  attachInterrupt(digitalPinToInterrupt(sensor2Pin), countPulse2, FALLING);
  attachInterrupt(digitalPinToInterrupt(sensor3Pin), countPulse3, FALLING);

  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);

  delay(1000);
  Serial.println("System Booting...");
  delay(1000);
}

void loop() {
  Blynk.run();

  noInterrupts();
  unsigned long p1 = pulseCount1;
  unsigned long p2 = pulseCount2;
  unsigned long p3 = pulseCount3;
  interrupts();

  float vol1 = p1 / factor1;
  float vol2 = p2 / factor2; 
  float vol3 = p3 / factor3;

  float sumBranches = vol2 + vol3;
  float difference  = vol1 - sumBranches;

  int rawADC = analogRead(pressurePin);
  float display_voltage = (rawADC / 4095.0) * 3.3; 
  float pressureKPa = (display_voltage - V_OFFSET) * P_MULTIPLIER;
  if (pressureKPa < 0) pressureKPa = 0.0;

  unsigned long currentTime = millis();

  if (vol1 > 0.1 && !baselineSet) {
    baselinePressure = pressureKPa;
    baselineSet = true;
  }

  if (baselineSet) {
    float pressureDrop = baselinePressure - pressureKPa;
    if (pressureDrop > PRESSURE_DROP_ALARM) {
      globalLeakState = 1;
    } else {
      globalLeakState = 0;
    }
  }

  if (currentTime - lastSerialTime >= 2000) {
    lastSerialTime = currentTime;

    Serial.println("\n\n\n\n");
    Serial.println("=========================================");
    Serial.println("  SMART WATER DISTRIBUTION DASHBOARD     ");
    Serial.println("=========================================");
    Serial.print("  PRESSURE   : "); Serial.print(pressureKPa, 1); Serial.println(" kPa");
    Serial.println("-----------------------------------------");
    Serial.print("  Main Pipe  (V1)       : "); Serial.print(vol1, 3);       Serial.println(" L");
    Serial.print("  Branch L   (V2) : "); Serial.print(vol2, 3); Serial.println(" L");
    Serial.print("  Branch R   (V3)       : "); Serial.print(vol3, 3);       Serial.println(" L");
    Serial.println("-----------------------------------------");
    Serial.print("  Sum (V2+V3)      : "); Serial.print(sumBranches, 3); Serial.println(" L");
    Serial.print("  Diff / Lost           : "); Serial.print(difference, 3);  Serial.println(" L");
    Serial.println("-----------------------------------------");

    if (globalLeakState == 1) {
      Serial.println("  STATUS: <<< WARNING: LEAK DETECTED >>> ");
      Serial.println("          [SYSTEM PRESSURE DROPPED]      ");
    } else {
      Serial.println("  STATUS: System Operating Normally.     ");
    }
    Serial.println("=========================================");
  }

  if (currentTime - lastBlynkTime >= BLYNK_INTERVAL_MS) {
    lastBlynkTime = currentTime;

    Blynk.virtualWrite(VPIN_MAIN_FLOW,    vol1);
    Blynk.virtualWrite(VPIN_BRANCH1_FLOW, vol2);  
    Blynk.virtualWrite(VPIN_BRANCH2_FLOW, vol3);
    Blynk.virtualWrite(VPIN_LEAK_LED,     globalLeakState ? 255 : 0);

    handleNotifications(globalLeakState);
  }
}