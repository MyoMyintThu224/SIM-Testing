#include <Wire.h>
#include <BH1750.h>
#include <HardwareSerial.h>
#include <TinyGPS++.h>

// ---------------- CONFIG ----------------
const char* API_KEY = "64W4R6BF08M3CDS3"; // သင်၏ Write API Key
const char* APN = "internet";

// ---------------- MODULES ----------------
BH1750 lightMeter;
TinyGPSPlus gps;
HardwareSerial sim900(2);   // SIM900: TX=17, RX=18
HardwareSerial gpsSerial(1); // GPS: TX=5, RX=4 (GPS TX pin -> ESP32 Pin 4)

void setup() {
  Serial.begin(115200);
  sim900.begin(38400, SERIAL_8N1, 17, 18);
  gpsSerial.begin(9600, SERIAL_8N1, 4, 5); 
  
  Wire.begin(8, 9); // ESP32-S3 I2C pins
  lightMeter.begin();
  
  Serial.println("System Booting with GPS...");
  delay(5000);
  setupGPRS();
}

void loop() {
  // GPS ဒေတာဖတ်ခြင်း (အဆက်မပြတ်ဖတ်ရန်လိုသည်)
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // ၂၀ စက္ကန့်တစ်ခါ ဒေတာပို့မည်
  static unsigned long lastSendTime = 0;
  if (millis() - lastSendTime > 20000) {
    float lux = lightMeter.readLightLevel();
    double lat = gps.location.isValid() ? gps.location.lat() : 0.0;
    double lng = gps.location.isValid() ? gps.location.lng() : 0.0;

    Serial.print("Lux: "); Serial.print(lux);
    Serial.print(" Lat: "); Serial.print(lat, 6);
    Serial.print(" Lng: "); Serial.println(lng, 6);

    if (!checkNetwork()) {
      setupGPRS();
    }
    
    sendToCloud(lux, lat, lng);
    lastSendTime = millis();
  }
  yield();
}

bool checkNetwork() {
  sim900.println("AT+SAPBR=2,1");
  unsigned long s = millis();
  while (millis() - s < 3000) {
    if (sim900.available()) {
      String r = sim900.readString();
      if (r.indexOf("+SAPBR: 1,1") != -1 && r.indexOf("0.0.0.0") == -1) return true;
    }
    yield();
  }
  return false;
}

void setupGPRS() {
  sim900.println("AT+SAPBR=0,1"); delay(2000);
  sim900.println("AT+SAPBR=3,1,\"Contype\",\"GPRS\""); delay(1000);
  sim900.println("AT+SAPBR=3,1,\"APN\",\"internet\""); delay(1000);
  sim900.println("AT+SAPBR=1,1"); delay(4000);
}

void sendToCloud(float lux, double lat, double lng) {
  sim900.println("AT+HTTPINIT"); delay(500);
  sim900.println("AT+HTTPPARA=\"CID\",1"); delay(500);
  
  // Field 1=Lux, Field 2=Lat, Field 3=Lng
  String url = "http://api.thingspeak.com/update?api_key=" + String(API_KEY);
  url += "&field1=" + String(lux);
  url += "&field2=" + String(lat, 6);
  url += "&field3=" + String(lng, 6);

  sim900.print("AT+HTTPPARA=\"URL\",\""); sim900.print(url); sim900.println("\"");
  delay(500);
  sim900.println("AT+HTTPACTION=1");
  delay(3000);
  sim900.println("AT+HTTPTERM"); delay(500);
}