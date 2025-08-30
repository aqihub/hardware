// DHT 22  (AM2302), AM2321
#include "DHT.h"
#define DHTTYPE DHT22   
uint8_t DHTPin = 4; 
DHT dht(DHTPin, DHTTYPE);

// SGP30 - TVOC and eCO2 sensor
#include <Wire.h>
#include "Adafruit_SGP30.h"
Adafruit_SGP30 sgp;
#define SDA 2
#define SCL 3

// Baseline variables
uint16_t baselineTVOC = 0;
uint16_t baselineCO2 = 0;
unsigned long lastBaselineUpdate = 0;
const unsigned long baselineUpdateInterval = 60000; // 1 minute
unsigned long lastLEDUpdate = 0;

// Variables for 10-minute averages
float totalTemp = 0;
float totalHumidity = 0;
uint32_t totalTVOC = 0;
uint32_t totalCO2 = 0;
byte readingCount = 0;
unsigned long lastTenMinuteUpdate = 0;

// Constants for demo purposes
float latitude = 12.97247;
float longitude = 77.74626;
const char* deviceId = "WTFxZo";

// Indoor AQI Calculation
float calculateIAQI(float temp, float hum, float tvoc, float eco2) {
  // Sub-index for Temperature (ideal 22°C, max deviation 5°C)
  float subIndexTemp = abs(temp - 22.0) / 5.0 * 500.0;
  if (subIndexTemp > 500.0) subIndexTemp = 500.0;

  // Sub-index for Humidity (ideal 45%, max deviation 25%)
  float subIndexHum = abs(hum - 45.0) / 25.0 * 500.0;
  if (subIndexHum > 500.0) subIndexHum = 500.0;

  // Sub-index for TVOC (ppb)
  float subIndexTVOC = 0.0;
  if (tvoc <= 220.0) {
    subIndexTVOC = 0.0;
  } else if (tvoc <= 660.0) {
    subIndexTVOC = ((tvoc - 220.0) / 440.0) * 500.0;
  } else {
    subIndexTVOC = 500.0;
  }

  // Sub-index for eCO2 (ppm)
  float subIndexECO2 = 0.0;
  if (eco2 <= 600.0) {
    subIndexECO2 = 0.0;
  } else if (eco2 <= 1000.0) {
    subIndexECO2 = ((eco2 - 600.0) / 400.0) * 500.0;
  } else {
    subIndexECO2 = 500.0;
  }

  // Weighted sum to calculate IAQI
  float IAQI = 0.15 * subIndexTemp + 0.15 * subIndexHum + 0.35 * subIndexTVOC + 0.35 * subIndexECO2;

  return IAQI;
}

// JSON Payload constructor
String createJSONPayload(float latitude, float longitude, unsigned long timestamp, float temperature, float humidity, float tvoc, float eqco2, float iaqi) {
  String payload = "{"
                  "\"device_id\":\"" + String(deviceId) + "\","
                  "\"gps_lat\":" + String(latitude, 6) + ","
                  "\"gps_lng\":" + String(longitude, 6) + ","
                  "\"timestamp\":" + String(timestamp) + ","
                  "\"temp_cel\":" + String(temperature) + ","
                  "\"humidity\":" + String(humidity) + ","
                  "\"tvoc_ppb\":" + String(tvoc) + ","
                  "\"eco2_ppm\":" + String(eqco2) + ","
                  "\"aqi\":" + String(int(iaqi)) + ","
                  "\"is_public\":true"
                  "}";
  return payload;
}

// WiFi and NTP Setup
#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org");

void setup() {
  Serial.begin(115200);
  delay(100);
  
  // Initialize DHT sensor
  pinMode(DHTPin, INPUT);
  dht.begin();  
  
  // Initialize LED
  pinMode(LED_BUILTIN, OUTPUT);
  
  // Initialize SGP30
  Wire.begin(SDA, SCL);
  if (! sgp.begin()) {
    Serial.println("SGP30 sensor not found :(");
    while (1);
  }
  
  // Initialize baseline
  Serial.println("Initializing SGP30 baseline...");
  if (!sgp.IAQinit()) {
    Serial.println("SGP30 IAQ initialization error");
    while (1);
  }
  
  // Wait for sensors to stabilize
  delay(2000);

  // Initialize WiFi first
  const char* ssid = "SSID";
  const char* password = "PASSWORD";
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  // Initialize NTP client
  timeClient.begin();
  timeClient.setTimeOffset(19800); // UTC+5:30 for Indian Standard Time
}

// Dial NTP and return current Timestamp
unsigned long getCurrentTimestamp() {
  timeClient.update();
  return timeClient.getEpochTime();
}

void loop() {
  // Read temperature and humidity
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  float tvoc = float(sgp.TVOC);
  float eqco2 = float(sgp.eCO2);

  // Check if DHT readings failed
  if(isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    digitalWrite(LED_BUILTIN, HIGH);
    delay(2000);
    digitalWrite(LED_BUILTIN, LOW);
    return;
  }

  // Update SGP30 with current temperature and humidity
  if(!sgp.IAQmeasure()) {
    Serial.println("Could not read values from SGP30!");
    digitalWrite(LED_BUILTIN, HIGH);
    delay(2000);
    digitalWrite(LED_BUILTIN, LOW);
    return;
  }

  // Update baseline every hour
  if(millis() - lastBaselineUpdate >= baselineUpdateInterval) {
    baselineTVOC = tvoc;
    baselineCO2 = eqco2;
    lastBaselineUpdate = millis();
    Serial.print("Baseline updated: TVOC: ");
    Serial.print(baselineTVOC);
    Serial.print(" ppb, CO2: ");
    Serial.println(baselineCO2);
  }

  // Update totals every second
  if(millis() - lastTenMinuteUpdate >= 1000) { // 1 second
    totalTemp += temperature;
    totalHumidity += humidity;
    totalTVOC += tvoc;
    totalCO2 += eqco2;
    
    readingCount++;
    
    // Print real-time data
    Serial.println("\n=== Real-time Sensor Readings ===");
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");
    
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
    
    Serial.print("TVOC: ");
    Serial.print(tvoc);
    Serial.print(" ppb (Baseline: ");
    Serial.print(baselineTVOC);
    Serial.println(" ppb)");
    
    Serial.print("eCO2: ");
    Serial.print(sgp.eCO2);
    Serial.print(" ppm (Baseline: ");
    Serial.print(baselineCO2);
    Serial.println(" ppm)");
    Serial.println(readingCount);

    lastTenMinuteUpdate = millis();
  }

  // Calculate and print 10-minute averages
  if(readingCount >= 60) { // 1 minute worth of readings
    // Calculate averages
    float avgTemp = totalTemp / readingCount;
    float avgHumidity = totalHumidity / readingCount;
    uint32_t avgTVOC = totalTVOC / readingCount;
    uint32_t avgCO2 = totalCO2 / readingCount;

    Serial.println("\n***=== 1-Minute Averages ===***");
    Serial.print("Average Temperature: ");
    Serial.print(avgTemp, 1);
    Serial.println(" °C");
    
    Serial.print("Average Humidity: ");
    Serial.print(avgHumidity, 1);
    Serial.println(" %");
    
    Serial.print("Average TVOC: ");
    Serial.print(avgTVOC);
    Serial.println(" ppb");
    
    Serial.print("Average eCO2: ");
    Serial.print(avgCO2);
    Serial.println(" ppm");
    
    float iaqi = calculateIAQI(avgTemp, avgHumidity, avgTVOC, avgCO2);
    Serial.print("IAQI = ");
    Serial.println(iaqi);

    unsigned long unixTimestamp = getCurrentTimestamp();
    Serial.println(unixTimestamp);
    String payload = createJSONPayload(latitude, longitude, unixTimestamp, avgTemp, avgHumidity, avgTVOC, avgCO2, iaqi);
    Serial.println(payload);
    
    // Send data to API
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin("https://api.aqi.co.in/insert");
      http.addHeader("Content-Type", "application/json");
      
      int httpResponseCode = http.POST(payload);
      
      if (httpResponseCode > 0) {
        String response = http.getString();
        Serial.print("API Response code: ");
        Serial.println(httpResponseCode);
        Serial.print("Response: ");
        Serial.println(response);
      } else {
        Serial.print("Error on sending POST: ");
        Serial.println(httpResponseCode);
      }
      
      http.end();
    } else {
      Serial.println("WiFi not connected, cannot send data to API");
    }
    
    Serial.println("\n***=== 1-Minute Averages END ===***");

    // Reset totals and counter
    totalTemp = 0;
    totalHumidity = 0;
    totalTVOC = 0;
    totalCO2 = 0;
    readingCount = 0;
    lastTenMinuteUpdate = millis();
  }

  // LED toggle
  if(millis() - lastLEDUpdate >= 1000) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    lastLEDUpdate = millis();
  }
}
