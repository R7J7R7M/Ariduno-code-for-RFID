#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>  // Include ArduinoJson library

// Replace with your network credentials
const char* ssid = "GVCSYS1";        // Your Wi-Fi SSID
const char* password = "GVC3065V";   // Your Wi-Fi password
const int togglePin = 5;
// Web app URL for reading and updating stock
String webAppBaseURL = "https://script.google.com/macros/s/AKfycbxJspKdFsDF5Ep0rpWWmOZtve3_hZ97nw4PROQHqyHczangLH_zMts3Jkpy8Ay1ZUamBg/exec?rfid=";

// RFID definitions
#define SS_PIN  21 
#define RST_PIN 22
MFRC522 mfrc522(SS_PIN, RST_PIN); // Create MFRC522 instance

int readsuccess;
char str[32] = "";
String UID_Result = "";

// Function to URL encode RFID string
String urlEncode(String str) {
  String encodedString = "";
  char c;
  char code0;
  char code1;
  for (int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (c == ' ') {
      encodedString += "%20";  // Replace space with %20
    } else if (isalnum(c)) {
      encodedString += c;      // Alphanumeric characters remain unchanged
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) {
        code1 = (c & 0xf) - 10 + 'A';
      }
      code0 = ((c >> 4) & 0xf) + '0';
      if (((c >> 4) & 0xf) > 9) {
        code0 = ((c >> 4) & 0xf) - 10 + 'A';
      }
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
    }
  }
  return encodedString;
}

// Function to format RFID UID with spaces between each byte
String formatUID(String uid) {
  String formattedUID = "";
  for (int i = 0; i < uid.length(); i += 2) {
    if (i > 0) formattedUID += " ";  // Add space after every two characters
    formattedUID += uid.substring(i, i + 2);
  }
  return formattedUID;
}

// Function to get UID from the RFID tag
int getUID() {  
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return 0;
  }
  if (!mfrc522.PICC_ReadCardSerial()) {
    return 0;
  }
  
  byteArray_to_string(mfrc522.uid.uidByte, mfrc522.uid.size, str);
  UID_Result = str;
  
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  
  return 1;
}

// Function to convert byte array to string
void byteArray_to_string(byte array[], unsigned int len, char buffer[]) {
  for (unsigned int i = 0; i < len; i++) {
    byte nib1 = (array[i] >> 4) & 0x0F;
    byte nib2 = (array[i] >> 0) & 0x0F;
    buffer[i * 2 + 0] = nib1 < 0xA ? '0' + nib1 : 'A' + nib1 - 0xA;
    buffer[i * 2 + 1] = nib2 < 0xA ? '0' + nib2 : 'A' + nib2 - 0xA;
  }
  buffer[len * 2] = '\0';
}

// Function to handle redirects by following the new URL
int handleRedirect(WiFiClientSecure &client, HTTPClient &https) {
  int httpResponseCode = https.GET();
  if (httpResponseCode == HTTP_CODE_MOVED_PERMANENTLY || httpResponseCode == HTTP_CODE_FOUND) {
    // If a redirect response is received (301 or 302)
    String redirectURL = https.getLocation();  // Get the new location
    Serial.println("Redirected to: " + redirectURL);

    // Send another request to the new location
    https.begin(client, redirectURL);  // Begin request to the new URL
    httpResponseCode = https.GET();  // Get the response from the new location
  }
  return httpResponseCode;
}

// Function to fetch available stock for a given RFID tag
int fetchAvailableStock(String encodedRFID) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient https;

    // Send GET request to fetch stock
    String webAppURL = webAppBaseURL + encodedRFID;
    Serial.println("Fetching stock from URL: " + webAppURL);
    https.begin(client, webAppURL);

    // Handle redirect if necessary
    int httpResponseCode = handleRedirect(client, https);

    if (httpResponseCode > 0) {
      String response = https.getString();
      Serial.println("Response from Web App (Stock):");
      Serial.println(response);

      // Parse JSON response
      StaticJsonDocument<200> doc;
      DeserializationError error = deserializeJson(doc, response);

      if (error) {
        Serial.print("JSON Deserialization failed: ");
        Serial.println(error.c_str());
        return -1;  // Return -1 if error occurs in JSON parsing
      }

      // Extract available stock from JSON
      int stock = doc["availableStock"];  // Extract the "availableStock" field from JSON
      https.end();
      return stock;  // Return available stock
    } else {
      Serial.print("Error fetching stock: ");
      Serial.println(httpResponseCode);
    }

    https.end();
  }
  return -1;  // Return -1 if an error occurs
}

// Function to update the stock by reducing it by 1
void updateStock(String encodedRFID, int newStock) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient https;

    // Create URL to update the stock
    String updateURL = webAppBaseURL + encodedRFID + "&newStock=" + String(newStock);
    Serial.println("Updating stock to URL: " + updateURL);
    https.begin(client, updateURL);

    // Handle redirect if necessary
    int httpResponseCode = handleRedirect(client, https);

    if (httpResponseCode > 0) {
      String response = https.getString();
      Serial.println("Response from Web App (Update):");
      Serial.println(response);
    } else {
      Serial.print("Error on updating stock: ");
      Serial.println(httpResponseCode);
    }

    https.end();
  }
}

void setup() {
  // Start the Serial monitor
  pinMode(togglePin, OUTPUT);
  Serial.begin(115200);
  Serial.println();
  
  // Init SPI bus for RFID reader
  SPI.begin();      
  mfrc522.PCD_Init();
  delay(1000);
  
  Serial.println("Please tap your card or key chain to the RFID-RC522 module.");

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
  readsuccess = getUID();
  if (readsuccess) {
    // Print the UID
    Serial.println();
    Serial.print("UID : ");
    Serial.println(UID_Result);

    // Format the UID with spaces between each byte
    String formattedUID = formatUID(UID_Result);

    // URL encode the formatted RFID tag
    String encodedRFID = urlEncode(formattedUID);

    // Fetch the current available stock for this RFID
    int availableStock = fetchAvailableStock(encodedRFID);

    // If stock is available, reduce it by 1
    if (availableStock > 0) {
      int newStock = availableStock - 1;
      for (int i = 0; i < 5; i++) {
      // Turn the pin on (set to HIGH)
       digitalWrite(togglePin, HIGH);
       // Wait for 50 milliseconds
         delay(50);

       // Turn the pin off (set to LOW)
        digitalWrite(togglePin, LOW);
        // Wait for 50 milliseconds
    delay(50);
      }
      updateStock(encodedRFID, newStock);
    } else {
      Serial.println("No stock available or error occurred");
    }

    delay(5000);  // Wait before next read
  }

  delay(100);
}
