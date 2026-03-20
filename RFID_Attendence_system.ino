#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFiClientSecure.h>

#define SS_PIN D4
#define RST_PIN D0
#define BUZZER D8   // 🔊 buzzer pin

MFRC522 mfrc522(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const char* ssid = "Durga electronic";
const char* password = "anuradha786";

String scriptURL = "https://script.google.com/macros/s/AKfycbxAaXZ_cDhqdqlDwK3WYDo5-O0Nxk1m0QXGTv_VhaA2gyFUiWMx9fFTeZ3dyK-hD8Bj0Q/exec";

String lastUID = "";
bool isIn = true;

// 🔊 Beep function
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);
    delay(200);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  SPI.begin();
  mfrc522.PCD_Init();

  Wire.begin(D2, D1);

  lcd.init();
  lcd.backlight();

  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(2000);

  lcd.clear();
  lcd.print("Scan Card...");
}

void loop() {

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uid += String(mfrc522.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  Serial.println("UID: " + uid);

  String name = "";
  String id = "";
  bool valid = false;

  // ✅ VALID CARDS ONLY
  if (uid == "A384FE30")      { name="SHADAB ALAM "; id="E23113855500009"; valid=true; }
  else if (uid == "531728DA") { name="DHARMANSHU"; id="E23113855500003"; valid=true; }
  else if (uid == "F3687431") { name="SRTHAK"; id="E23113855500005"; valid=true; }
  else if (uid == "131FEE30") { name="LAKKI"; id="E23113855500022"; valid=true; }
  else if (uid == "A3B9F7E3") { name="JITU"; id="E23113855500002"; valid=true; }

  lcd.clear();

  // ❌ WRONG CARD
  if (!valid) {
    lcd.print("Wrong Card");
    beep(3);
    delay(2000);
    lcd.clear();
    lcd.print("Scan Card...");
    return;
  }

  // ✅ IN/OUT logic
  String status;

  if (uid == lastUID) {
    isIn = !isIn;
  } else {
    isIn = true;
  }

  lastUID = uid;

  if (isIn) status = "IN";
  else status = "OUT";

  // ✅ LCD
  lcd.setCursor(0,0);
  lcd.print(name);
  lcd.setCursor(0,1);
  lcd.print(id + " " + status);

  beep(1); // 🔊 valid beep

  // ✅ GOOGLE SHEET SEND
  // ✅ GOOGLE SHEET SEND
if (WiFi.status() == WL_CONNECTED) {

  WiFiClientSecure client;   // ✅ सही
  client.setInsecure();      // 🔥 VERY IMPORTANT

  HTTPClient http;
  name.replace(" ", "%20");
  String url = scriptURL + "/exec?uid=" + id + "&name=" + name + "&status=" + status;

  Serial.println(url);

  http.begin(client, url);
  int httpCode = http.GET();

  Serial.print("HTTP Response: ");
  Serial.println(httpCode);

  http.end();
}
delay(3000);

  lcd.clear();
  lcd.print("Scan Card...");
}
