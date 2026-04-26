#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define VPIN_TANK_LEVEL   V4

const int pinLevel1 = 32;
const int pinLevel2 = 33;
const int pinLevel3 = 34;
const int pinLevel4 = 35;

const int threshL1 = 2400;
const int threshL2 = 3400;
const int threshL3 = 3400;
const int threshL4 = 3000;

int lastLowLevelState = -1;

#define BLYNK_INTERVAL_MS 5000
unsigned long lastBlynkTime = 0;
unsigned long lastSerialTime = 0; 

void handleTankNotifications(const String& tankLevel) {
  int isLow = (tankLevel == "Critical (Very Low)") ? 1 : 0;

  if (isLow == 1 && lastLowLevelState != 1) {
    Blynk.logEvent("low_tank", "ALERT: Tank level is CRITICAL (Very Low)!");
    Serial.println(">> Blynk notification sent: Tank LOW.");
  }
  if (isLow == 0 && lastLowLevelState == 1) {
    Blynk.logEvent("tank_refilled", "Tank level is no longer critical.");
    Serial.println(">> Blynk notification sent: Tank refilled.");
  }

  lastLowLevelState = isLow;
}

void setup() {
  Serial.begin(115200);
  
  pinMode(pinLevel1, INPUT);
  pinMode(pinLevel2, INPUT);
  pinMode(pinLevel3, INPUT);
  pinMode(pinLevel4, INPUT);

  Serial.println("System Booting...");
  Serial.println("Strict Bottom-Up Monitoring Initialized...");
  Serial.println("Connecting to WiFi and Blynk...");

  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);
  
  delay(1000);
  Serial.println("Connected! Running Tank Level Monitor.");
}

void loop() {
  Blynk.run();

  int valL1 = analogRead(pinLevel1);
  int valL2 = analogRead(pinLevel2);
  int valL3 = analogRead(pinLevel3);
  int valL4 = analogRead(pinLevel4);

  String tankLevelStr = "";
  
  if (valL1 >= threshL1 && valL2 >= threshL2 && valL3 >= threshL3 && valL4 >= threshL4) {
    tankLevelStr = "Very High (100%)";
  } 
  else if (valL1 >= threshL1 && valL2 >= threshL2 && valL3 >= threshL3) {
    tankLevelStr = "High (75%)";
  } 
  else if (valL1 >= threshL1 && valL2 >= threshL2) {
    tankLevelStr = "Medium (50%)";
  } 
  else if (valL1 >= threshL1) {
    tankLevelStr = "Low (25%)";
  } 
  else {
    tankLevelStr = "Critical (Very Low)";
  }

  unsigned long currentTime = millis();

  if (currentTime - lastSerialTime >= 2000) {
    lastSerialTime = currentTime;

    Serial.println("--------------------------------------------------");
    Serial.print("ADC -> L1(Bot): "); Serial.print(valL1);
    Serial.print(" | L2: ");          Serial.print(valL2);
    Serial.print(" | L3: ");          Serial.print(valL3);
    Serial.print(" | L4(Top): ");     Serial.println(valL4);
    
    Serial.print("Water Level: ");    Serial.println(tankLevelStr);
    Serial.println("--------------------------------------------------");
  }

  if (currentTime - lastBlynkTime >= BLYNK_INTERVAL_MS) {
    lastBlynkTime = currentTime;

    Blynk.virtualWrite(VPIN_TANK_LEVEL, tankLevelStr);

    handleTankNotifications(tankLevelStr);
  }
}