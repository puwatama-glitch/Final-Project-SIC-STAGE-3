#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===== OLED Configuration =====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ===== DHT Configuration =====
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ===== Sensor dan Aktuator =====
#define PIRPIN 14
#define BUZZERPIN 13
#define LED_PIN 2

// ===== WiFi Configuration =====
const char* ssid = "DHD";
const char* password = "hesa1305";

// ===== MQTT Configuration =====
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* topic_data = "sic/dibimbing/DEVA/Alvaro/pub/dht";
const char* topic_led  = "sic/dibimbing/DEVA/Alvaro/sub/led";
const char* topic_buzzer = "sic/dibimbing/DEVA/Alvaro/sub/buzzer"; // ✅ Tambahan untuk kontrol buzzer

String clientId = "ESP32Client-" + String((uint32_t)ESP.getEfuseMac(), HEX);

WiFiClient espClient;
PubSubClient client(espClient);

// ===== Status Buzzer =====
bool buzzerOverride = false;  // Jika mau kontrol manual nanti

// ===== Fungsi koneksi WiFi =====
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi terhubung");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// ===== Callback MQTT =====
void callback(char* topic, byte* message, unsigned int length) {
  Serial.print("Pesan diterima di topik: ");
  Serial.println(topic);

  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)message[i];
  }
  Serial.print("Pesan: ");
  Serial.println(msg);

  // ----------------------
  // Kontrol LED via MQTT
  // ----------------------
  if (String(topic) == topic_led) {
    if (msg == "ON" || msg == "on") {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED HIDUP");
    } else if (msg == "OFF" || msg == "off") {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED MATI");
    }
  }

  // ----------------------
  // Kontrol BUZZER via MQTT
  // ----------------------
  if (String(topic) == topic_buzzer) {
    if (msg == "ON" || msg == "on") {
      digitalWrite(BUZZERPIN, HIGH);
      Serial.println("Buzzer HIDUP via MQTT");
    } else if (msg == "OFF" || msg == "off") {
      digitalWrite(BUZZERPIN, LOW);
      Serial.println("Buzzer MATI via MQTT");
    }
  }
} // ✅ Penutup fungsi callback wajib ada di sini!

// ===== Reconnect MQTT =====
void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke broker MQTT...");
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung ke MQTT!");
      client.subscribe(topic_led);
      client.subscribe(topic_buzzer);  // ✅ Langganan topik buzzer juga
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" Coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  pinMode(PIRPIN, INPUT);
  pinMode(BUZZERPIN, OUTPUT);
  digitalWrite(BUZZERPIN, LOW);

  dht.begin();
  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  // OLED Init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED tidak ditemukan"));
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Memulai...");
  display.display();
  delay(2000);
}

// ===== Loop =====
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Baca sensor DHT11
  float suhu = dht.readTemperature();
  float kelembapan = dht.readHumidity();
  int gerakan = digitalRead(PIRPIN);

  if (isnan(suhu) || isnan(kelembapan)) {
    Serial.println("Gagal membaca sensor DHT11!");
  } else {
    // Kirim data ke MQTT (tambahkan gerakan)
    char payload[150];
    snprintf(payload, sizeof(payload),
             "{\"suhu\": %.2f, \"kelembapan\": %.2f, \"gerakan\": %d}",
             suhu, kelembapan, gerakan);

    client.publish(topic_data, payload);
    Serial.print("Data terkirim ke MQTT: ");
    Serial.println(payload);
  }

  // ==== OLED Display ====
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Gerakan: ");
  display.println(gerakan == HIGH ? "Ya" : "Tidak");

  if (isnan(suhu) || isnan(kelembapan)) {
    display.setCursor(0, 20);
    display.println("Sensor Error!");
    digitalWrite(BUZZERPIN, LOW);
  } else {
    display.setCursor(0, 20);
    display.print("Suhu: ");
    display.print(suhu, 1);
    display.println(" C");

    display.setCursor(0, 35);
    display.print("Lembab: ");
    display.print(kelembapan, 0);
    display.println(" %");

    display.setCursor(0, 50);
    display.println("Buzzer: Auto");

    // ==== Buzzer Logic Lokal (jika tidak override) ====
    if ((suhu > 35.0 || gerakan == HIGH) && !buzzerOverride) {
      digitalWrite(BUZZERPIN, HIGH);
    } else {
      digitalWrite(BUZZERPIN, LOW);
    }
  }

  display.display();
  delay(5000); // Kirim data setiap 5 detik
}
