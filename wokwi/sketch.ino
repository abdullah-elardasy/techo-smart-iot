/*
 * TECHO SMART - ESP32 IoT Electric Kettle Controller
 * Firmware untuk Wokwi Simulator dengan MQTT
 * 
 * Hardware:
 * - ESP32 DevKit V1
 * - DS18B20 Temperature Sensor (GPIO 4)
 * - Relay Module (GPIO 23)
 * - Buzzer (GPIO 12)
 * - LED Merah (GPIO 25) - Heating indicator
 * - LED Hijau (GPIO 26) - Ready indicator
 * - LCD 16x2 I2C (Address 0x27)
 * 
 * MQTT Topics:
 * Subscribe:
 *   - techosmart/kelompok5/kontrol/setpoint (target temperature)
 *   - techosmart/kelompok5/kontrol/power (ON/OFF command)
 * 
 * Publish:
 *   - techosmart/kelompok5/telemetri/suhu (temperature data)
 *   - techosmart/kelompok5/status/alat (device status)
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// Pin Definitions
#define DS18B20_PIN   4
#define RELAY_PIN     23
#define BUZZER_PIN    12
#define LED_RED_PIN   25  // Heating indicator
#define LED_GREEN_PIN 26  // Ready indicator

// WiFi Configuration (Wokwi)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// MQTT Configuration
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_client_id = "ESP32_TECHO_01";

// MQTT Topics
const char* TOPIC_TELEMETRI = "techosmart/kelompok5/telemetri/suhu";
const char* TOPIC_STATUS = "techosmart/kelompok5/status/alat";
const char* TOPIC_SETPOINT = "techosmart/kelompok5/kontrol/setpoint";
const char* TOPIC_POWER = "techosmart/kelompok5/kontrol/power";

// Objects
WiFiClient espClient;
PubSubClient client(espClient);
OneWire oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Global Variables
float currentTemp = 28.0;
int setPoint = 90;
bool relayState = false;
bool autoCutOff = true;
unsigned long lastTelemetry = 0;
unsigned long lastStatusCheck = 0;
const long telemetryInterval = 2000; // Send telemetry every 2 seconds
const long statusCheckInterval = 500; // Check status every 0.5 seconds

String deviceStatus = "STANDBY"; // STANDBY, HEATING, READY

// Function Prototypes
void setup_wifi();
void reconnect_mqtt();
void callback(char* topic, byte* payload, unsigned int length);
void publishTelemetry();
void publishStatus();
void updateLCD();
void checkTemperature();
void activateBuzzer();
void updateLEDs();

void setup() {
  Serial.begin(115200);
  Serial.println("Techo Smart IoT - Initializing...");
  
  // Initialize Pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Techo Smart v2");
  lcd.setCursor(0, 1);
  lcd.print("Booting...");
  delay(2000);
  
  // Initialize DS18B20
  sensors.begin();
  Serial.println("DS18B20 initialized");
  
  // Connect WiFi
  setup_wifi();
  
  // Setup MQTT
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  
  Serial.println("Setup complete!");
  updateLCD();
}

void loop() {
  // Maintain MQTT connection
  if (!client.connected()) {
    reconnect_mqtt();
  }
  client.loop();
  
  unsigned long now = millis();
  
  // Read temperature and check auto cut-off
  if (now - lastStatusCheck >= statusCheckInterval) {
    lastStatusCheck = now;
    checkTemperature();
    updateLEDs();
    updateLCD();
  }
  
  // Publish telemetry data
  if (now - lastTelemetry >= telemetryInterval) {
    lastTelemetry = now;
    publishTelemetry();
  }
}

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connect...");
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    
    lcd.setCursor(0, 1);
    lcd.print("WiFi OK!");
    delay(1000);
  } else {
    Serial.println("\nWiFi connection failed!");
    lcd.setCursor(0, 1);
    lcd.print("WiFi Failed!");
  }
}

void reconnect_mqtt() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT broker...");
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("MQTT Connect...");
    
    if (client.connect(mqtt_client_id)) {
      Serial.println("connected!");
      
      // Subscribe to control topics
      client.subscribe(TOPIC_SETPOINT);
      client.subscribe(TOPIC_POWER);
      
      Serial.println("Subscribed to control topics");
      
      lcd.setCursor(0, 1);
      lcd.print("MQTT OK!");
      delay(1000);
      
      // Publish initial status
      publishStatus();
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 5 seconds");
      
      lcd.setCursor(0, 1);
      lcd.print("MQTT Failed!");
      delay(5000);
    }
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);
  
  // Handle setpoint control
  if (String(topic) == TOPIC_SETPOINT) {
    int newSetPoint = message.toInt();
    if (newSetPoint >= 40 && newSetPoint <= 100) {
      setPoint = newSetPoint;
      Serial.print("Set-Point updated to: ");
      Serial.println(setPoint);
      publishStatus(); // Confirm change
    }
  }
  
  // Handle power control
  else if (String(topic) == TOPIC_POWER) {
    if (message == "ON") {
      relayState = true;
      digitalWrite(RELAY_PIN, HIGH);
      deviceStatus = "HEATING";
      Serial.println("Relay ON - Heating started");
      publishStatus();
    } 
    else if (message == "OFF") {
      relayState = false;
      digitalWrite(RELAY_PIN, LOW);
      deviceStatus = "STANDBY";
      Serial.println("Relay OFF - Heating stopped");
      publishStatus();
    }
  }
}

void checkTemperature() {
  sensors.requestTemperatures();
  currentTemp = sensors.getTempCByIndex(0);
  
  // Validate reading
  if (currentTemp == -127.0 || currentTemp == 85.0) {
    Serial.println("Error reading temperature!");
    return;
  }
  
  // Auto Cut-Off Logic
  if (autoCutOff && relayState && currentTemp >= setPoint) {
    relayState = false;
    digitalWrite(RELAY_PIN, LOW);
    deviceStatus = "READY";
    
    activateBuzzer(); // Alert user
    
    Serial.println("AUTO CUT-OFF: Target temperature reached!");
    publishStatus();
  }
  
  // Update status based on temperature
  if (!relayState) {
    if (currentTemp >= setPoint) {
      deviceStatus = "READY";
    } else {
      deviceStatus = "STANDBY";
    }
  } else {
    deviceStatus = "HEATING";
  }
}

void publishTelemetry() {
  StaticJsonDocument<128> doc;
  doc["temperature"] = round(currentTemp * 10) / 10.0; // 1 decimal
  doc["setpoint"] = setPoint;
  
  char buffer[128];
  serializeJson(doc, buffer);
  
  client.publish(TOPIC_TELEMETRI, buffer);
  
  Serial.print("Published telemetry: ");
  Serial.println(buffer);
}

void publishStatus() {
  StaticJsonDocument<64> doc;
  doc["status"] = deviceStatus;
  
  char buffer[64];
  serializeJson(doc, buffer);
  
  client.publish(TOPIC_STATUS, buffer);
  
  Serial.print("Published status: ");
  Serial.println(buffer);
}

void updateLCD() {
  lcd.clear();
  
  // Line 1: Temperature
  lcd.setCursor(0, 0);
  lcd.print("Suhu:");
  lcd.print(currentTemp, 1);
  lcd.print(" C");
  
  // Line 2: Setpoint & Status
  lcd.setCursor(0, 1);
  lcd.print("Set:");
  lcd.print(setPoint);
  lcd.print("C ");
  
  if (deviceStatus == "HEATING") {
    lcd.print("ON");
  } else if (deviceStatus == "READY") {
    lcd.print("RDY");
  } else {
    lcd.print("OFF");
  }
}

void updateLEDs() {
  if (deviceStatus == "HEATING") {
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_GREEN_PIN, LOW);
  } 
  else if (deviceStatus == "READY") {
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, HIGH);
  } 
  else { // STANDBY
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, LOW);
  }
}

void activateBuzzer() {
  // Beep 3 times to alert user
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(150);
    digitalWrite(BUZZER_PIN, LOW);
    delay(150);
  }
}
