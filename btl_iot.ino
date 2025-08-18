#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

const char* ssid = "Hoi Thuy";
const char* password = "26051981";

String apiKey = "B41KLIU7R2XEC1E8";
const char* server = "http://api.thingspeak.com/update";

String botToken = "7998288198:AAE8xK1KDivBNBWoPVVX6HsBMCl0n23PWw8";
String chatId = "6543678305";
bool Gui_nhiet_do = false;
bool Gui_mq2 = false;
bool Gui_lua = false;

#define DHTPIN 5
#define DHTTYPE DHT11
#define MQ2PIN 34
#define FLAMEPIN 35
#define BUZZER_PIN 21
#define LED_PIN 22

#define nguong_nhiet 45      
#define nguong_gas 300      
#define nguong_lua 4000  
DHT dht(DHTPIN, DHTTYPE);

void sendTelegramAlert(String message) {
  HTTPClient http;
  String url = "https://api.telegram.org/bot" + botToken + "/sendMessage?chat_id=" + chatId + "&text=" + message;

  http.begin(url);
  int httpCode = http.GET();
  if (httpCode > 0) {
    Serial.println("Đã gửi Telegram: " + message);
  } else {
    Serial.println("Lỗi gửi Telegram: " + String(httpCode));
  }
  http.end();
}

void setup() {
  Serial.begin(115200);

  dht.begin();
  pinMode(MQ2PIN, INPUT);
  pinMode(FLAMEPIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Đang kết nối WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi đã kết nối");
}

void loop() {
  float nhiet_do = dht.readTemperature();
  int mq2 = analogRead(MQ2PIN);
  int lua = analogRead(FLAMEPIN);

  Serial.print("Nhiệt độ: "); Serial.println(nhiet_do);
  Serial.print("MQ-2: "); Serial.println(mq2);
  Serial.print("Lửa: "); Serial.println(lua);

  bool qua_nhiet = nhiet_do > nguong_nhiet;
  bool qua_gas = mq2 > nguong_gas;
  bool qua_lua = lua < nguong_lua;

  bool thong_bao = qua_nhiet || qua_gas || qua_lua;

  digitalWrite(BUZZER_PIN, thong_bao ? HIGH : LOW);
  digitalWrite(LED_PIN, thong_bao ? HIGH : LOW);
  int trang_thai = thong_bao ? 1 : 0;

  if (qua_nhiet && !Gui_nhiet_do) {
    sendTelegramAlert("Cảnh báo: Nhiệt độ cao! Giá trị: " + String(nhiet_do) + "°C");
    Gui_nhiet_do = true;
  }
  if (qua_gas && !Gui_mq2) {
    sendTelegramAlert("Cảnh báo: Phát hiện khí gas! Giá trị MQ-2: " + String(mq2));
    Gui_mq2 = true;
  }
  if (qua_lua && !Gui_lua) {
    sendTelegramAlert("Cảnh báo: Phát hiện lửa! Giá trị cảm biến: " + String(lua));
    Gui_lua = true;
  }

  if (!qua_nhiet) Gui_nhiet_do = false;
  if (!qua_gas) Gui_mq2 = false;
  if (!qua_lua) Gui_lua = false;

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = server;
    url += "?api_key=" + apiKey;
    url += "&field1=" + String(nhiet_do);
    url += "&field2=" + String(mq2);
    url += "&field3=" + String(lua);
    url += "&field4=" + String(trang_thai);

    http.begin(url);
    int httpResponseCode = http.GET();
    if (httpResponseCode > 0) {
      Serial.println("Đã gửi dữ liệu: " + String(httpResponseCode));
    } else {
      Serial.println("Lỗi gửi: " + http.errorToString(httpResponseCode));
    }
    http.end();
  } else {
    Serial.println("WiFi mất kết nối.");
  }

  delay(15000);
}
