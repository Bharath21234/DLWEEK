#include <WiFi.h>

// 1. Credentials
const char* ssid = "AndroidOP";
const char* password = "Bharath123";
#define LED_PIN 8 // Pin 8 is the built-in LED on the ESP32-C3 Super Mini

// 2. Radar Settings (Adjust noiseThreshold if too sensitive)
const int SAMPLE_SIZE = 15;
int rssiSamples[SAMPLE_SIZE];
int currentIndex = 0;
float noiseThreshold = 1.5; 
bool isOccupied = false;

void WiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    Serial.print("\n[WIFI ERROR] Disconnected. Reason Code: ");
    Serial.println(info.wifi_sta_disconnected.reason);
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT); 
  Serial.begin(115200);
  
  // Wait for serial monitor to connect (useful for C3 Super Mini USB CDC)
  delay(2000); 
  
  Serial.println("--- SUTD Smart Shower Starting ---");
  
  WiFi.mode(WIFI_STA);
  WiFi.onEvent(WiFiEvent);
  
  // Fix for Reason 2 & 4 on mobile hotspots
  WiFi.setTxPower(WIFI_POWER_8_5dBm); // Lower power to prevent antenna noise distortion
  WiFi.begin(ssid, password, 0, NULL, true); // The 'true' forces a clean connect

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, LOW); // LED ON
    delay(100); 
    digitalWrite(LED_PIN, HIGH); // LED OFF
    delay(100); 
    Serial.print(".");
  }

  digitalWrite(LED_PIN, LOW); // Turn on LED to show WiFi is connected
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.println("\n=== SMART SHOWER MONITOR ===");
  Serial.println("Cubicle 1: FREE (Waiting for movement...)");
  Serial.println("============================");
}

// Radar variance calculation
void getNoiseLevel() { 
  float sum = 0, mean, variance = 0;
  for (int i = 0; i < SAMPLE_SIZE; i++) sum += rssiSamples[i];
  mean = sum / SAMPLE_SIZE;
  for (int i = 0; i < SAMPLE_SIZE; i++) variance += pow(rssiSamples[i] - mean, 2);
  float noise = sqrt(variance / SAMPLE_SIZE);

  // Print raw values for tuning
  Serial.print("Current Noise Level (Variance): ");
  Serial.println(noise);

  // Auto-Detection Alerts
  if (noise > noiseThreshold && !isOccupied) {
    isOccupied = true;
    Serial.println("\n[ALERT] 🔴 Cubicle 1 is now OCCUPIED (Movement detected)");
    digitalWrite(LED_PIN, HIGH); // LED OFF when occupied
  } 
  else if (noise < (noiseThreshold - 0.4) && isOccupied) {
    isOccupied = false;
    Serial.println("\n[ALERT] 🟢 Cubicle 1 is now FREE (No movement)");
    digitalWrite(LED_PIN, LOW); // LED ON when free
  }
}

void loop() {
  // Radar Logic: Sample RSSI continuously
  int currentRSSI = WiFi.RSSI(); 
  if (currentRSSI != 0) {
    rssiSamples[currentIndex] = currentRSSI;
    currentIndex = (currentIndex + 1) % SAMPLE_SIZE;
  }
  
  // Only calculate noise if we have a full buffer
  if (currentIndex == 0) {
      getNoiseLevel();
  }

  delay(100); // Fast polling is required for movement detection (10x a second)
}
