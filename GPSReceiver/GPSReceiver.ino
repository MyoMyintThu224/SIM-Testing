#include <U8g2lib.h>
#include <HardwareSerial.h>

U8G2_SH1106_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, 9, 8, U8X8_PIN_NONE);
HardwareSerial sim900(2);

// URL တွင် field အားလုံးရရန် feeds/last.txt ကို သုံးထားသည်
const char* TS_URL = "http://api.thingspeak.com/channels/3209349/feeds/last.txt?api_key=LHM8NFISDIQEGMY5";

void setup() {
  Serial.begin(115200);
  sim900.begin(38400, SERIAL_8N1, 17, 18);
  u8g2.begin();
  updateOLED("---", "SYSTEM READY", "");
  delay(3000);
  setupGPRS();
}

void loop() {
  if (!isGPRSConnected()) {
    setupGPRS();
  }
  fetchAndDisplay();
}

void fetchAndDisplay() {
  Serial.println("\n--- FETCHING ALL DATA ---");
  sim900.println("AT+HTTPINIT"); delay(500);
  sim900.println("AT+HTTPPARA=\"CID\",1"); delay(500);
  sim900.print("AT+HTTPPARA=\"URL\",\""); sim900.print(TS_URL); sim900.println("\"");
  delay(500);
  sim900.println("AT+HTTPACTION=0");

  unsigned long t = millis();
  String action = "";
  while (millis() - t < 10000) {
    while (sim900.available()) { action += (char)sim900.read(); }
    if (action.indexOf("+HTTPACTION: 0,200") != -1) break;
  }

  if (action.indexOf("200") != -1) {
    delay(500);
    sim900.println("AT+HTTPREAD");
    String raw = "";
    unsigned long r = millis();
    while (millis() - r < 6000) {
      while (sim900.available()) { raw += (char)sim900.read(); }
      if (raw.indexOf("OK") != -1) break;
    }

    // CSV Parsing (Format: lux,lat,lng)
    // +HTTPREAD အောက်က ဒေတာလိုင်းကို ရှာသည်
    int firstNL = raw.indexOf('\n');
    int secondNL = raw.indexOf('\n', firstNL + 1);
    String dataLine = raw.substring(firstNL + 1, secondNL);
    dataLine.trim();

    String lux = split(dataLine, ',', 0);
    String lat = split(dataLine, ',', 1);
    String lng = split(dataLine, ',', 2);

    // OLED တွင် ၅ စက္ကန့်စီ တစ်လှည့်စီပြသခြင်း
    if (lux != "") { updateOLED(lux, "LIGHT INTENSITY", "lx"); delay(5000); }
    if (lat != "" && lat != "0.000000") { updateOLED(lat, "LATITUDE", "N"); delay(5000); }
    if (lng != "" && lng != "0.000000") { updateOLED(lng, "LONGITUDE", "E"); delay(5000); }
  }
  sim900.println("AT+HTTPTERM"); delay(500);
}

String split(String data, char separator, int index) {
  int found = 0;
  int strIndex[] = {0, -1};
  int maxIndex = data.length() - 1;
  for (int i = 0; i <= maxIndex && found <= index; i++) {
    if (data.charAt(i) == separator || i == maxIndex) {
      found++;
      strIndex[0] = strIndex[1] + 1;
      strIndex[1] = (i == maxIndex) ? i + 1 : i;
    }
  }
  return found > index ? data.substring(strIndex[0], strIndex[1]) : "";
}

void updateOLED(String val, String title, String unit) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_helvB08_tr);
  u8g2.drawStr((128 - u8g2.getStrWidth(title.c_str())) / 2, 12, title.c_str());
  u8g2.setFont(u8g2_font_logisoso20_tf);
  String disp = val + " " + unit;
  u8g2.drawStr(5, 52, disp.c_str()); // ဘယ်ဘက်ကပ်ပြရန်
  u8g2.sendBuffer();
}

void setupGPRS() {
  sim900.println("AT+SAPBR=0,1"); delay(2000);
  sim900.println("AT+SAPBR=3,1,\"Contype\",\"GPRS\""); delay(1000);
  sim900.println("AT+SAPBR=3,1,\"APN\",\"internet\""); delay(1000);
  sim900.println("AT+SAPBR=1,1"); delay(4000);
}

bool isGPRSConnected() {
  sim900.println("AT+SAPBR=2,1");
  unsigned long t = millis();
  String r = "";
  while (millis() - t < 2000) {
    while (sim900.available()) { r += (char)sim900.read(); }
    if (r.indexOf("+SAPBR: 1,1") != -1 && r.indexOf("0.0.0.0") == -1) return true;
  }
  return false;
}