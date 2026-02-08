#include <Wire.h>             // Required for I2C communication (for OLED)
#include <Adafruit_GFX.h>     // Core graphics library (for OLED)
#include <Adafruit_SSD1306.h> // Library for SSD1306 OLED displays

// --- New Libraries for DHT Sensor ---
#include <Adafruit_Sensor.h>  // Required for DHT library
#include <DHT.h>              // DHT sensor library

// --- OLED Display Definitions ---
#define SCREEN_WIDTH 128    // OLED display width, in pixels
#define SCREEN_HEIGHT 64    // OLED display height, in pixels
#define OLED_RESET -1       // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // I2C address for most 0.96" OLEDs (common: 0x3C, some: 0x3D)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- LED Pin Definition ---
const int ledPin = 12; // Digital pin for the LED

// --- DHT Sensor Definitions ---
#define DHTPIN 11      // Digital pin connected to the DHT sensor's data pin
#define DHTTYPE DHT11  // Change to DHT22 if you are using a DHT22 sensor
// Initialize DHT sensor.
DHT dht(DHTPIN, DHTTYPE);

// --- Drying Parameters (in milliseconds) ---
const unsigned long BANANA_DRYING_TIME = 30 * 1000; // 30 seconds for banana (for testing)
const unsigned long HERBS_DRYING_TIME = 45 * 1000;  // 45 seconds for herbs (for testing)
// For real-world simulation, these would be much longer (e.g., hours or days).

// --- State Machine Variables ---
enum DryerState {
  WAITING_FOR_INPUT,
  DRYING_IN_PROGRESS,
  DRYING_DONE
};

DryerState currentState = WAITING_FOR_INPUT;
unsigned long dryingStartTime = 0;
unsigned long currentDryingDuration = 0; // Stores the active drying time based on selection

// --- Sensor Reading Variables ---
float temperature = 0.0;
float humidity = 0.0;
unsigned long lastSensorReadMillis = 0;
const long sensorReadInterval = 2000; // Read sensor every 2 seconds

void setup() {
  Serial.begin(9600); // Initialize serial communication
  while (!Serial);    // Wait for Serial Monitor to open (useful for debugging)
  Serial.println(F("Serial Monitor Initialized."));

  // --- Initialize LED ---
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW); // Ensure LED is off initially

  // --- Initialize OLED ---
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed or not found!"));
    Serial.println(F("Check OLED wiring and I2C address (try 0x3D)."));
    for (;;); // Don't proceed
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("OLED Ready!"));
  display.display();

  // --- Initialize DHT Sensor ---
  dht.begin();
  Serial.println(F("DHT Sensor Ready (or trying to be)!")); // DHT.begin() doesn't return true/false

  // Initial prompt for the user
  promptForFoodSelection();
}

void loop() {
  unsigned long currentMillis = millis(); // Get current time

  switch (currentState) {
    case WAITING_FOR_INPUT:
      handleWaitingForInput();
      break;

    case DRYING_IN_PROGRESS:
      handleDryingInProgress(currentMillis);
      break;

    case DRYING_DONE:
      // Stay in DRYING_DONE state briefly, then return to WAITING_FOR_INPUT
      delay(5000); // Display "Drying Done!" for 5 seconds
      promptForFoodSelection();
      currentState = WAITING_FOR_INPUT;
      break;
  }
}

// --- Helper Functions ---

void promptForFoodSelection() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("Solar Dryer Mimic"));
  display.println(F("-----------------"));
  display.println(F("What food to dry?"));
  display.println(F("A: Banana"));
  display.println(F("B: Herbs"));
  display.display();

  Serial.println(F("\n-------------------------------------"));
  Serial.println(F("Solar Dryer Mimic - Select Food Type:"));
  Serial.println(F("  A: Banana"));
  Serial.println(F("  B: Herbs"));
  Serial.println(F("-------------------------------------"));
}

void handleWaitingForInput() {
  if (Serial.available() > 0) {
    char incomingChar = Serial.read();
    incomingChar = toupper(incomingChar); // Convert to uppercase for case-insensitivity

    if (incomingChar == 'A') {
      currentDryingDuration = BANANA_DRYING_TIME;
      Serial.println(F("Selected: Banana. Drying will start."));
      display.clearDisplay();
      display.setCursor(0,0);
      display.println(F("Drying Banana..."));
      display.display();
      startDrying();
    } else if (incomingChar == 'B') {
      currentDryingDuration = HERBS_DRYING_TIME;
      Serial.println(F("Selected: Herbs. Drying will start."));
      display.clearDisplay();
      display.setCursor(0,0);
      display.println(F("Drying Herbs..."));
      display.display();
      startDrying();
    } else {
      Serial.println(F("Invalid option. Please type 'A' or 'B'."));
    }
  }
}

void startDrying() {
  digitalWrite(ledPin, HIGH); // Turn LED on
  dryingStartTime = millis(); // Record start time
  currentState = DRYING_IN_PROGRESS;
  Serial.println(F("Drying process started!"));
}

void handleDryingInProgress(unsigned long currentMillis) {
  // Read sensor values periodically
  if (currentMillis - lastSensorReadMillis >= sensorReadInterval) {
    // Read humidity and temperature from DHT sensor
    humidity = dht.readHumidity();
    temperature = dht.readTemperature(); // Reads temperature in Celsius by default

    // Check if any reads failed and exit early (to try again next loop)
    if (isnan(humidity) || isnan(temperature)) {
      Serial.println(F("Failed to read from DHT sensor!"));
      display.clearDisplay();
      display.setCursor(0,0);
      display.println(F("DHT Read Error!"));
      display.display();
      lastSensorReadMillis = currentMillis; // Still update to avoid constant error messages
      return; // Skip displaying old values
    }

    // Display on Serial Monitor
    Serial.print(F("Time Left: "));
    long timeLeftSeconds = (currentDryingDuration - (currentMillis - dryingStartTime)) / 1000;
    if (timeLeftSeconds < 0) timeLeftSeconds = 0; // Prevent negative display near end
    Serial.print(timeLeftSeconds);
    Serial.print(F("s | Temp: "));
    Serial.print(temperature, 1); // 1 decimal place
    Serial.print(F(" C | Humidity: "));
    Serial.print(humidity, 1);    // 1 decimal place
    Serial.println(F(" %"));

    // Display on OLED
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.println(F("Drying In Progress..."));
    display.println(F("")); // Blank line
    display.setTextSize(2); // Larger text for values
    display.print(temperature, 1);
    display.println(F(" C"));
    display.print(humidity, 1);
    display.println(F(" %"));
    display.setTextSize(1);
    display.print(F("Time Left: "));
    display.print(timeLeftSeconds);
    display.println(F("s"));
    display.display();

    lastSensorReadMillis = currentMillis; // Update last read time
  }

  // Check if drying time is complete
  if (currentMillis - dryingStartTime >= currentDryingDuration) {
    digitalWrite(ledPin, LOW); // Turn LED off
    Serial.println(F("\n-------------------------------------"));
    Serial.println(F("DRYING DONE!"));
    Serial.println(F("-------------------------------------"));

    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(2);
    display.println(F("DRYING"));
    display.println(F("DONE!"));
    display.display();

    currentState = DRYING_DONE; // Transition to DRYING_DONE state
  }
}