#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Replace with your network credentials
const char* ssid = "GVCSYS1";        // Your Wi-Fi SSID
const char* password = "GVC3065V";   // Your Wi-Fi password

// Web app URL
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

void setup() {
  // Start the Serial monitor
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

    // URL encode the formatted RFID tag and create the full URL
    String encodedRFID = urlEncode(formattedUID);
    String webAppURL = webAppBaseURL + encodedRFID;

    // Send RFID data to web app via Wi-Fi
    if (WiFi.status() == WL_CONNECTED) {  // Check if connected to Wi-Fi
      WiFiClientSecure client;
      client.setInsecure();  // Bypass SSL verification (Not secure, but works with most ESP32 setups)
      HTTPClient https;

      // Send HTTPS GET request
      Serial.println("Sending request to URL: " + webAppURL);
      https.begin(client, webAppURL);  // Use secure client
      https.setTimeout(15000);  // Set timeout to 15 seconds

      int httpResponseCode = https.GET();  // Send the request

      if (httpResponseCode == HTTP_CODE_MOVED_PERMANENTLY || httpResponseCode == HTTP_CODE_FOUND) {
        // If a redirect response is received (301 or 302)
        String redirectURL = https.getLocation();  // Get the new location
        Serial.println("Redirected to: " + redirectURL);

        // Send another request to the new location
        https.begin(client, redirectURL);  // Begin request to the new URL
        httpResponseCode = https.GET();  // Get the response from the new location
      }

      // Check for a successful response
      if (httpResponseCode > 0) {
        String response = https.getString();  // Get the response payload
        Serial.println("Response from Web App:");
        Serial.println(response);  // Print the response to Serial Monitor
      } else {
        Serial.print("Error on HTTP request: ");
        Serial.println(httpResponseCode);
      }

      https.end();  // Free the resources
    } else {
      Serial.println("WiFi not connected");
    }

    delay(5000);  // Wait before next read
  }

  delay(100);
}
