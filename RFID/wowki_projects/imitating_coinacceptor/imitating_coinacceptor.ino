// Define the pin number
const int togglePin = 5;

void setup() {
  // Set pin 5 as output
  pinMode(togglePin, OUTPUT);

  // Generate the pulse 5 times
 
}

void loop() {
  // Empty loop since the pulses are generated in setup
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
}
