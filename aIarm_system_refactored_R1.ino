#include <TM1637Display.h>

// ---------- Pin connections ----------
const int CLK_PIN = 10;
const int DIO_PIN = 11;
const int LDR_PIN = A2;
const int BUZZER_PIN = 3;
const int LEFT_BUTTON = 8;
const int RIGHT_BUTTON = 9;

// ---------- Settings ----------
const int DARK_THRESHOLD = 300;
const unsigned long FLASH_INTERVAL = 250;

// ---------- 7-segment display ----------
TM1637Display display(CLK_PIN, DIO_PIN);

// ---------- LED array ----------
// Order: Red, Green, Blue, Yellow
const int ledPins[] = {4, 5, 6, 7};
const int NUM_LEDS = 4;

// LED array positions
const int RED = 0;
const int GREEN = 1;
const int BLUE = 2;
const int YELLOW = 3;

// ---------- Display patterns ----------
const uint8_t SEG_NO[] = {0x54, 0x3F, 0x00, 0x00};
const uint8_t SEG_L[]  = {0x38, 0x00, 0x00, 0x00};
const uint8_t SEG_R[]  = {0x00, 0x00, 0x00, 0x50};
const uint8_t SEG_BO[] = {0x00, 0x7C, 0x3F, 0x00};

// ---------- Flashing variables ----------
unsigned long previousMillis = 0;
bool flashState = false;


// Turn all LEDs on or off using the LED array
void setAllLEDs(bool state) {
  for (int i = 0; i < NUM_LEDS; i++) {
    digitalWrite(ledPins[i], state);
  }
}


// Update the flashing state every 250 milliseconds
void updateFlash() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= FLASH_INTERVAL) {
    previousMillis = currentMillis;
    flashState = !flashState;
  }
}


// Dark environment function
void showDarkMode() {
  display.setSegments(SEG_NO);

  setAllLEDs(false);
  digitalWrite(ledPins[RED], flashState);

  noTone(BUZZER_PIN);
}


// Both buttons pressed function
void showBothMode() {
  display.setSegments(SEG_BO);

  setAllLEDs(false);
  digitalWrite(ledPins[GREEN], HIGH);
  digitalWrite(ledPins[BLUE], HIGH);

  if (flashState) {
    tone(BUZZER_PIN, 1000);
  } else {
    noTone(BUZZER_PIN);
  }
}


// Left button pressed function
void showLeftMode() {
  display.setSegments(SEG_L);

  setAllLEDs(false);
  digitalWrite(ledPins[YELLOW], HIGH);

  noTone(BUZZER_PIN);
}


// Right button pressed function
void showRightMode() {
  display.setSegments(SEG_R);

  setAllLEDs(false);
  digitalWrite(ledPins[RED], HIGH);

  noTone(BUZZER_PIN);
}


// No button pressed function
void showWaitingMode() {
  display.clear();

  setAllLEDs(flashState);

  noTone(BUZZER_PIN);
}


void setup() {
  // Set all LED pins as outputs
  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(ledPins[i], OUTPUT);
  }

  // Set input pins
  pinMode(LDR_PIN, INPUT);
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);

  // Set buzzer as output
  pinMode(BUZZER_PIN, OUTPUT);

  // Start the display
  display.setBrightness(0x0F);
  display.clear();

  setAllLEDs(false);
}


void loop() {
  updateFlash();

  // Read light sensor
  int lightValue = analogRead(LDR_PIN);

  // Dark condition
  if (lightValue < DARK_THRESHOLD) {
    showDarkMode();
  }

  // Bright condition
  else {
    bool leftPressed =
      digitalRead(LEFT_BUTTON) == LOW;

    bool rightPressed =
      digitalRead(RIGHT_BUTTON) == LOW;

    if (leftPressed && rightPressed) {
      showBothMode();
    }
    else if (leftPressed) {
      showLeftMode();
    }
    else if (rightPressed) {
      showRightMode();
    }
    else {
      showWaitingMode();
    }
  }
}