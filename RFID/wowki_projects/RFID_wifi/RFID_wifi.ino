#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>

// Replace with your network credentials
const char* ssid = "GVCSYS1";        // Your Wi-Fi SSID
const char* password = "GVC3065V";   // Your Wi-Fi password

// MFRC522 RFID
#define SS_PIN 21     // SDA pin on RFID to GPIO 21
#define RST_PIN 22    // RST pin on RFID to GPIO 22
MFRC522 rfid(SS_PIN, RST_PIN);  // Create an instance of the MFRC522

// Web app base URL (without RFID)
String webAppBaseURL = "https://script.google.com/macros/s/AKfycbw4LjSoYcXlXI44lDDo5J0dYPkdeIy1dDtlRYMxAzuTsdbuuWqW_m4yh7weN7gG182fJg/exec?rfid=";

void setup() {
  // Start the Serial monitor
  Serial.begin(115200);

  // Initialize SPI and RFID reader
  SPI.begin();  
  rfid.PCD_Init();  // Initialize MFRC522

  // Connect to Wi-Fi
  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected to Wi-Fi");
}

void loop() {
  // Check if RFID card is available
  if (!rfid.PICC_IsNewCardPresent()) {
    return;  // No new card, return to continue loop
  }

  // Wait until a card is read
  if (!rfid.PICC_ReadCardSerial()) {
    return;  // Card not read properly, return to continue loop
  }

  // Read the RFID tag
  String rfidTag = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    rfidTag += String(rfid.uid.uidByte[i] < 0x10 ? "0" : "");  // Add leading zero for single digits
    rfidTag += String(rfid.uid.uidByte[i], HEX);  // Convert byte to hex
    if (i < rfid.uid.size - 1) rfidTag += " ";   // Add a space between bytes
  }
  rfidTag.toUpperCase();  // Convert RFID tag to uppercase
  Serial.println("RFID Tag: " + rfidTag);

  // Modify the URL with the RFID number
  String webAppURL = webAppBaseURL + rfidTag;
  Serial.println("Sending request to URL: " + webAppURL);

  // Check Wi-Fi connection and send HTTP request
  if (WiFi.status() == WL_CONNECTED) {  // Check if connected to Wi-Fi
    HTTPClient http;

    // Send HTTP GET request
    http.begin(webAppURL);  // Specify the URL with the RFID number
    int httpResponseCode = http.GET();  // Send the request

    if (httpResponseCode > 0) {  // Check for a successful response
      if (httpResponseCode == HTTP_CODE_OK) {
        String response = http.getString();  // Get the response payload
        Serial.println("Response from Web App:");
        Serial.println(response);  // Print the response to Serial Monitor
      } else {
        Serial.print("Error on HTTP request: ");
        Serial.println(httpResponseCode);
      }
    } else {
      Serial.print("Error on HTTP request: ");
      Serial.println(httpResponseCode);
    }

    http.end();  // Free the resources
  } else {
    Serial.println("WiFi not connected");
  }

  // Commented out to allow reading the same card multiple times
  // rfid.PICC_HaltA();

  // Introduce a small delay to avoid overwhelming the system with multiple requests
  delay(2000);  // Delay for 2 seconds before reading the next card
}
