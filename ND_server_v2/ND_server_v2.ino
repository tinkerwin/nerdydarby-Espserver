#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Pin definitions
#define SWITCH_PIN 3
#define SERVO_PIN 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Servo myServo;

// Structure to receive data (must match sender structure)
typedef struct struct_message {
  int id;
  char message[32];
} struct_message;

struct_message myData;

// Timer variables
unsigned long startTime = 0;
unsigned long elapsedTime = 0;
bool timerRunning = false;
bool servoActivated = false;
bool showResult = false;
unsigned long resultDisplayTime = 0;
#define RESULT_DISPLAY_DURATION 3000 // Show result for 3 seconds

// Callback function that will be executed when data is received
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
  
  // Stop the timer when data is received
  if (timerRunning) {
    elapsedTime = millis() - startTime;
    timerRunning = false;
    showResult = true;
    resultDisplayTime = millis();
    
    // Print only ID and stop time
    Serial.print("ID: ");
    Serial.print(myData.id);
    Serial.print(" | Time: ");
    Serial.print(elapsedTime / 1000.0, 3);
    Serial.println(" seconds");
  }
  
  // Update OLED with received data and final time
  updateDisplay();
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  
  if (timerRunning) {
    // Show running timer
    unsigned long currentTime = millis() - startTime;
    display.println("Timer Running...");
    display.print("Time: ");
    display.print(currentTime / 1000.0, 2);
    display.println(" s");
  } else if (showResult) {
    // Show final time and received data
    display.println("Data Received!");
    display.print("Time: ");
    display.print(elapsedTime / 1000.0, 3);
    display.println(" s");
    display.println();
    display.print("ID: ");
    display.println(myData.id);
    display.print("Msg: ");
    display.println(myData.message);
  } else {
    // Show waiting status
    display.println("ESP-NOW Receiver");
    display.println("Ready...");
    display.println();
    display.println("Press switch to");
    display.println("start");
  }
  
  display.display();
}

void setup() {
  Serial.begin(115200);
  
  // Initialize switch pin
  pinMode(SWITCH_PIN, INPUT);
  
  // Initialize servo
  myServo.attach(SERVO_PIN);
  myServo.write(0); // Initial position
  
  // Initialize OLED display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for(;;); // Don't proceed, loop forever
  }
  
  // Clear the display
  display.clearDisplay();
  
  // Display "Hello World"
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println(F("Hello"));
  display.println(F("World"));
  display.display();
  
  delay(2000); // Show "Hello World" for 2 seconds
  
  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);
  
  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    return;
  }
  
  // Register receive callback
  esp_now_register_recv_cb(OnDataRecv);
  
  // Update OLED to show ready status
  updateDisplay();
}

void loop() {
  // Check if we need to reset after showing results
  if (showResult && (millis() - resultDisplayTime >= RESULT_DISPLAY_DURATION)) {
    // Reset everything for next trigger
    showResult = false;
    servoActivated = false;
    elapsedTime = 0;
    myServo.write(0); // Return servo to initial position
    
    updateDisplay();
  }
  
  // Check if switch is triggered (active high)
  if (digitalRead(SWITCH_PIN) == HIGH && !servoActivated && !showResult) {
    // Activate servo
    myServo.write(90); // Move servo to 90 degrees
    servoActivated = true;
    
    // Start timer
    startTime = millis();
    timerRunning = true;
    
    delay(500); // Debounce delay
  }
  
  // Update display if timer is running
  if (timerRunning) {
    updateDisplay();
  }
  
  delay(50); // Small delay for display update
}