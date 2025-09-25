#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ---------------- Pin Configuration ----------------
#define SS_PIN 5       // RFID SDA/SS
#define RST_PIN 4      // RFID RST
#define BUZZER_PIN 17  // Buzzer
#define LED_PIN 2      // Onboard LED
#define RED_PIN 26     // RGB LED - Red
#define GREEN_PIN 25   // RGB LED - Green
#define BLUE_PIN 33    // RGB LED - Blue

// ---------------- LCD Configuration ----------------
#define LCD_ADDRESS 0x27
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

// ---------------- RFID Configuration ----------------
MFRC522 rfid(SS_PIN, RST_PIN);

// ---------------- Server Configuration ----------------
#define SERVER_GET_URL "https://presensi.smkn1margasekampung.sch.id/esp32/api/pengaturan"
#define SERVER_POST_URL "https://presensi.smkn1margasekampung.sch.id/esp32/api/simpan"

// ---------------- WiFi Configuration ----------------
#define WIFI_SSID "xxxx"
#define WIFI_PASSWORD "1234"

// ---------------- Global Variables ----------------
String apikey = "xxxxxxxxxxxxxxxxx";
String perangkat = "1";

unsigned long previousMillis = 0;
const long interval = 1000;
bool ledState = LOW;

unsigned long lastTapMillis = 0;        // waktu terakhir tap RFID
const unsigned long resetDelay = 60000; // 1 menit
bool isShowingUser = false;             // status tampilan LCD user

// ---------------- Utility Functions ----------------
void setColor(int red, int green, int blue) {
  analogWrite(RED_PIN, red);
  analogWrite(GREEN_PIN, green);
  analogWrite(BLUE_PIN, blue);
}

void setLEDGreen() { setColor(0, 255, 0); }
void setLEDBlue() { setColor(0, 0, 255); }
void setLEDRed() { setColor(255, 0, 0); }
void turnOffLED() { setColor(0, 0, 0); }

void blinkLEDAndBuzzer(int times, int delayMs) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(delayMs);
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    delay(delayMs);
  }
}

void triggerErrorBuzzer() {
  setLEDRed();
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000);
  digitalWrite(BUZZER_PIN, LOW);
}

// ---------------- LCD Functions ----------------
void displayMessageQuick(String line1, String line2, int ms = 1000) {
  lcd.clear();
  if (line1.length() > 16) line1 = line1.substring(0, 16);
  if (line2.length() > 16) line2 = line2.substring(0, 16);

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);

  delay(ms);
}

// ---------------- WiFi Functions ----------------
bool checkInternetConnection() {
  HTTPClient http;
  http.begin("http://www.google.com");
  int httpCode = http.GET();
  http.end();
  return (httpCode > 0);
}

bool connectToWiFi(const char* ssid, const char* password, int maxAttempts) {
  int attempts = 0;
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    attempts++;
    displayMessageQuick("Menghubungkan WiFi", "Tunggu Sebentar...", 500);
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Gagal konek Wi-Fi");
    triggerErrorBuzzer();
    displayMessageQuick("Koneksi WiFi", "Gagal!", 2000);
    return false;
  }

  Serial.println("Connected to Wi-Fi");
  displayMessageQuick("Koneksi WiFi", "Tersambung", 2000);

  String ipAddress = WiFi.localIP().toString();
  Serial.println("ESP32 IP Address: " + ipAddress);
  displayMessageQuick("Alamat Perangkat", ipAddress, 4000);

  return true;
}

void reconnectWiFi(int maxAttempts) {
  int attempts = 0;
  while (!checkInternetConnection()) {
    displayMessageQuick("Reconnecting...", "to the internet", 2000);
    delay(5000);
    WiFi.reconnect();
    attempts++;
    if (attempts >= maxAttempts) break;
  }
  if (!checkInternetConnection()) {
    triggerErrorBuzzer();
    displayMessageQuick("No internet", "Check network", 0);
    while (true) delay(10000);
  }
}

// ---------------- Server Functions ----------------
String getServerSettings(const char* url, const String& apikey, const String& perangkat) {
  String fullUrl = String(url) + "/" + apikey;
  Serial.println(fullUrl);

  HTTPClient http;
  http.begin(fullUrl);
  int httpCode = http.GET();
  String payload = "";

  if (httpCode == 200) {
    payload = http.getString();
  } else {
    triggerErrorBuzzer();
    Serial.println("Gagal ambil pengaturan");
  }

  http.end();
  return payload;
}

void postUIDToServer(const char* url, const String& uid, const String& apikey, const String& perangkat) {
  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String postData = "uid=" + uid + "&apikey=" + apikey;
  Serial.println(url);
  Serial.println(postData);

  int httpCode = http.POST(postData);
  if (httpCode == 200) {
    String response = http.getString();
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, response);

    String status = doc["status"].as<String>();
    String message = doc["message"].as<String>();
    String name = doc["fullname"].as<String>();

    if (status == "success") {
      if (name == "" || name == "null") name = "Berhasil";
      setLEDGreen();
      displayMessageQuick(name, message, 500);
    } else if (status == "error") {
      triggerErrorBuzzer();
      displayMessageQuick("Gagal", message, 500);
    } else {
      displayMessageQuick("System in", "Maintenance", 2000);
    }
  } else {
    triggerErrorBuzzer();
    displayMessageQuick("Gagal", "Cek koneksi/server", 500);
  }

  http.end();
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);

  // Init RFID
  SPI.begin();
  rfid.PCD_Init();

  // Init GPIO
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  turnOffLED();

  // Init LCD
  lcd.init();
  lcd.backlight();

  // Startup feedback
  blinkLEDAndBuzzer(1, 500);
  displayMessageQuick("Menghidupkan...", "", 2000);
  displayMessageQuick("Perangkat", "Perangkat Siap...", 1000);

  // WiFi connect
  while (!connectToWiFi(WIFI_SSID, WIFI_PASSWORD, 20)) {
    displayMessageQuick("Tidak Konek WiFi", "Periksa WiFi...", 2000);
  }
  reconnectWiFi(5);

  // Get server settings
  String payload = getServerSettings(SERVER_GET_URL, apikey, perangkat);
  if (!payload.isEmpty()) {
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, payload);

    setLEDBlue();
    displayMessageQuick("Selamat Datang", "Tap Kartu...", 2000);
  }
}

// ---------------- Loop ----------------
void loop() {
  // Cek kartu RFID
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    String uidString = "";
    for (byte i = 0; i < rfid.uid.size; i++) {
      if (rfid.uid.uidByte[i] < 0x10) uidString += "0";
      uidString += String(rfid.uid.uidByte[i], HEX);
    }

    Serial.println("UID: " + uidString);

    // Feedback cepat
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);

    // Tampilkan loading
    displayMessageQuick("Kirim data...", uidString.c_str(), 500);

    // Kirim ke server
    postUIDToServer(SERVER_POST_URL, uidString, apikey, perangkat);

    // Simpan waktu tap
    lastTapMillis = millis();
    isShowingUser = true;

    // Hentikan baca kartu
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
  }

  // Reset tampilan jika sudah lebih dari 1 menit tidak ada tap
  if (isShowingUser && (millis() - lastTapMillis >= resetDelay)) {
    setLEDBlue();
    displayMessageQuick("Selamat Datang", "Tap Kartu...", 2000);
    isShowingUser = false;
  }
}
