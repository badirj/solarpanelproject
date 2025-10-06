#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <LiquidCrystal_I2C.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

// WiFi bilgileri
#define WIFI_SSID "Badirinphone"
#define WIFI_PASSWORD "Badir8186"

// Firebase bilgileri - WEB API KEY kullanın
#define API_KEY "AIzaSyA8VIBnftmFBZSsrv4n3pabN9D6kN9hGU0"  // Bu WEB API KEY olmalı
#define DATABASE_URL "https://solarenergy-63f28-default-rtdb.europe-west1.firebasedatabase.app"
#define USER_EMAIL "gurbuzbahadir2@gmail.com"
#define USER_PASSWORD "Badir8186-?"

// Pin tanımlamaları
#define BATTERY_VOLTAGE_PIN 36  // GPIO36 (A0)
#define SYSTEM_POWER_PIN 2      // Sistem güç kontrolü

// LCD (I2C)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Firebase nesneleri
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Değişkenler
bool systemEnabled = true;
unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 5000; // 5 saniye

float solarVoltage = 6.0;    // Simülasyon için sabit değer
float batteryVoltage = 0;
float chargeCurrent = 50.0;  // Simülasyon için sabit değer
int chargePercentage = 0;
String serialCommand = "";

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("=== SOLAR ENERGY PROJECT ===");
  
  // Pin modları
  pinMode(SYSTEM_POWER_PIN, OUTPUT);
  digitalWrite(SYSTEM_POWER_PIN, HIGH);
  
  // LCD başlat
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Solar Energy");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);
  
  // WiFi bağlantısı
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("WiFi'ye baglaniliyor");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");
  
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  
  Serial.println();
  Serial.println("WiFi BAGLANDI!");
  Serial.print("IP Adresi: ");
  Serial.println(WiFi.localIP());
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(2000);
  
  // Firebase konfigürasyonu
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  
  // Kullanıcı kimlik doğrulama
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  
  // Token durumu callback (GEREKLİ DEĞİL - kaldırdık)
  config.token_status_callback = NULL;
  
  Serial.println("Firebase baslatiiliyor...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Firebase");
  lcd.setCursor(0, 1);
  lcd.print("Connecting...");
  
  // Firebase başlat
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  // İlk bağlantıyı bekle
  Serial.println("Firebase baglantisi bekleniyor...");
  delay(3000);
  
  if (Firebase.ready()) {
    Serial.println("Firebase BAGLANDI!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Firebase Ready");
    
    // İlk test verisi gönder
    testFirebaseConnection();
  } else {
    Serial.println("Firebase baglanti hatasi!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Firebase Error");
  }
  
  delay(2000);
  Serial.println("Sistem hazir!");
  Serial.println("Komutlar: 'on' veya 'off'");
}

void loop() {
  // Serial komut kontrolü
  checkSerialCommand();
  
  if (systemEnabled) {
    // Sensör okuma
    readSensors();
    
    // LCD güncelle
    updateLCD();
    
    // Firebase güncelle
    if (millis() - lastUpdate > UPDATE_INTERVAL) {
      updateFirebase();
      lastUpdate = millis();
    }
  } else {
    // Sistem kapalı
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("System OFF");
    lcd.setCursor(0, 1);
    lcd.print("Type 'on'");
    delay(1000);
  }
  
  delay(100);
}

void checkSerialCommand() {
  if (Serial.available() > 0) {
    serialCommand = Serial.readString();
    serialCommand.trim();
    serialCommand.toLowerCase();
    
    if (serialCommand == "on") {
      systemEnabled = true;
      digitalWrite(SYSTEM_POWER_PIN, HIGH);
      Serial.println("Sistem ACILDI");
    } else if (serialCommand == "off") {
      systemEnabled = false;
      digitalWrite(SYSTEM_POWER_PIN, LOW);
      Serial.println("Sistem KAPANDI");
    }
  }
}

void readSensors() {
  // Gerçek pil voltajını oku
  int batteryRaw = analogRead(BATTERY_VOLTAGE_PIN);
  batteryVoltage = (batteryRaw * 3.3 / 4095.0);
  
  // Pil yüzdesini hesapla (3.7V Li-ion için)
  chargePercentage = map(batteryVoltage * 100, 300, 420, 0, 100);
  if (chargePercentage < 0) chargePercentage = 0;
  if (chargePercentage > 100) chargePercentage = 100;
  
  Serial.println("--- SENSOR READINGS ---");
  Serial.println("Solar: " + String(solarVoltage, 1) + "V");
  Serial.println("Battery: " + String(batteryVoltage, 2) + "V");
  Serial.println("Current: " + String(chargeCurrent, 0) + "mA");
  Serial.println("Charge: " + String(chargePercentage) + "%");
}

void updateLCD() {
  lcd.clear();
  
  // İlk satır: Solar ve Battery voltajı
  lcd.setCursor(0, 0);
  lcd.print("S:");
  lcd.print(solarVoltage, 1);
  lcd.print("V B:");
  lcd.print(batteryVoltage, 1);
  lcd.print("V");
  
  // İkinci satır: Akım ve yüzde
  lcd.setCursor(0, 1);
  lcd.print(chargeCurrent, 0);
  lcd.print("mA ");
  lcd.print(chargePercentage);
  lcd.print("%");
  
  // Şarj durumu göstergesi
  if (systemEnabled) {
    lcd.setCursor(14, 1);
    lcd.print("ON");
  } else {
    lcd.setCursor(13, 1);
    lcd.print("OFF");
  }
}

void testFirebaseConnection() {
  Serial.println("Firebase baglanti testi yapiliyor...");
  
  FirebaseJson json;
  json.set("test", "connection_ok");
  json.set("timestamp", String(millis()));
  
  if (Firebase.RTDB.setJSON(&fbdo, "/test", &json)) {
    Serial.println("Firebase TEST BASARILI!");
  } else {
    Serial.println("Firebase test hatasi: " + fbdo.errorReason());
  }
}

void updateFirebase() {
  if (Firebase.ready()) {
    Serial.println("Firebase'e veri gonderiliyor...");
    
    // Ana veri yapısı
    FirebaseJson json;
    json.set("solar_voltage", solarVoltage);
    json.set("battery_voltage", batteryVoltage);
    json.set("charge_current", chargeCurrent);
    json.set("charge_percentage", chargePercentage);
    json.set("system_status", systemEnabled ? "ON" : "OFF");
    json.set("timestamp", String(millis()));
    json.set("wifi_signal", WiFi.RSSI());
    
    // Firebase'e gönder
    if (Firebase.RTDB.setJSON(&fbdo, "/solar_data/current", &json)) {
      Serial.println("Firebase GUNCELLENDI!");
      
      // Geçmiş verileri kaydet
      String historyPath = "/solar_data/history/" + String(millis());
      Firebase.RTDB.setJSON(&fbdo, historyPath.c_str(), &json);
      
    } else {
      Serial.println("Firebase hatasi: " + fbdo.errorReason());
    }
    
    // Sistem durumunu ayrıca kaydet
    Firebase.RTDB.setBool(&fbdo, "/solar_data/system_enabled", systemEnabled);
    
  } else {
    Serial.println("Firebase hazir degil!");
  }
}