#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Replace with your network credentials
const char* ssid = "GVCSYS1";        // Your Wi-Fi SSID
const char* password = "GVC3065V"; // Your Wi-Fi password

// Web app URL
String webAppBaseURL = "https://script.google.com/macros/s/AKfycbxJspKdFsDF5Ep0rpWWmOZtve3_hZ97nw4PROQHqyHczangLH_zMts3Jkpy8Ay1ZUamBg/exec?rfid=";

// Example RFID tag (you can modify this to pass different tags dynamically)
String rfidTag = "43 DE 0D DA";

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

void setup() {
  // Start the Serial monitor
  Serial.begin(115200);

  // Connect to Wi-Fi
  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);

  // Wait for Wi-Fi connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Connected to Wi-Fi");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {  // Check if connected to Wi-Fi
    WiFiClientSecure client;
    client.setInsecure();  // Bypass SSL verification (Not secure, but works with most ESP32 setups)
    HTTPClient https;

    // URL encode the RFID tag and create the full URL
    String encodedRFID = urlEncode(rfidTag);
    String webAppURL = webAppBaseURL + encodedRFID;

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

  delay(10000);  // Wait 10 seconds before next request
}
