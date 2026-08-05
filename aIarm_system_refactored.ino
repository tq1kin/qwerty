#include <TM1637Display.h>

// ==========================================
// ACT 1: THE DICTIONARY 
// Here, we give easy-to-read names to the physical pins on the board
// so we don't have to remember confusing numbers later.
// ==========================================
#define CLK 10
#define DIO 11
#define LDR_PIN A2     // The light sensor pin
#define BUZ_PIN 3      // The buzzer pin
#define BTN_LEFT 8     // The left button pin
#define BTN_RIGHT 9    // The right button pin

// Tells the Arduino how to talk to the screen using the pins we just named
TM1637Display display(CLK, DIO);

// A list (array) of our LED lights: Red, Green, Blue, Yellow
const int ledPins[] = {4, 5, 6, 7}; 
const int numLeds = 4;

// Drawing letters on a basic screen is hard. We have to tell it exactly 
// which tiny lines to light up to make shapes that look like letters.
const uint8_t seg_nO[] = { 0x54, 0x3F, 0x00, 0x00 }; // Draws "nO"
const uint8_t seg_L[]  = { 0x38, 0x00, 0x00, 0x00 }; // Draws "L"
const uint8_t seg_r[]  = { 0x00, 0x00, 0x00, 0x50 }; // Draws "r"
const uint8_t seg_bO[] = { 0x00, 0x7C, 0x3F, 0x00 }; // Draws "bO"
const uint8_t seg_clear[] = { 0x00, 0x00, 0x00, 0x00 }; // Blank screen

// These two variables act like a background stopwatch. 
// They help us flash lights without freezing the whole system.
unsigned long previousMillis = 0;
bool flashState = false; 


// ==========================================
// GLOBAL FUNCTIONS
// All defined here, outside of setup() and outside the while loop.
// Each one is only called from inside the loop when its specific
// condition is triggered - the loop itself just checks conditions
// and dispatches to the right function.
// ==========================================

// Helper used by several of the scenarios below.
// Array + loop: walks through every LED pin.
void turnOffAllLEDs() {
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], LOW);      // LOW means OFF
  }
}

// Triggered when the room is dark
void handleDarkAlert() {
  display.setSegments(seg_nO);
  turnOffAllLEDs();
  digitalWrite(ledPins[0], flashState); // Red flashes with the metronome
  noTone(BUZ_PIN);
}

// Triggered when BOTH buttons are held at once
void handleArmed() {
  display.setSegments(seg_bO);
  turnOffAllLEDs();
  digitalWrite(ledPins[1], HIGH);       // Green solid
  digitalWrite(ledPins[2], HIGH);       // Blue solid
  if (flashState) tone(BUZ_PIN, 1000);
  else noTone(BUZ_PIN);
}

// Triggered when only the LEFT button is held
void handleLeftOnly() {
  display.setSegments(seg_L);
  turnOffAllLEDs();
  digitalWrite(ledPins[3], HIGH);       // Yellow solid
  noTone(BUZ_PIN);
}

// Triggered when only the RIGHT button is held
void handleRightOnly() {
  display.setSegments(seg_r);
  turnOffAllLEDs();
  digitalWrite(ledPins[0], HIGH);       // Red solid
  noTone(BUZ_PIN);
}

// Triggered when it's bright and no button is pressed
void handleIdle() {
  display.setSegments(seg_clear);
  for (int i = 0; i < numLeds; i++) {   // Array + loop: flash all LEDs together
    digitalWrite(ledPins[i], flashState);
  }
  noTone(BUZ_PIN);
}


// ==========================================
// SETUP + MAIN PROGRAM
// Arduino still requires setup() to exist, and still calls it once, 
// automatically, when the board powers on. Instead of writing a separate 
// loop() function, we finish setup() with a standard "while (true)" loop 
// that runs forever - this is what replaces loop(). The loop's only job
// is to read the sensors/buttons and call the matching function above.
// ==========================================
void setup() {
  // ARRAY + LOOP: set every LED pin as an OUTPUT so we can turn them on/off
  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
  }

  pinMode(BTN_LEFT, INPUT_PULLUP);   // left button: input, uses internal pull-up resistor
  pinMode(BTN_RIGHT, INPUT_PULLUP);  // right button: input, uses internal pull-up resistor
  pinMode(BUZ_PIN, OUTPUT);          // buzzer: output, so we can drive it with tone()

  display.setBrightness(0x0f);       // set the 7-segment display to full brightness

  // MAIN PROGRAM: this while(true) runs forever and replaces loop()
  while (true) {
    // Read how bright the room is (lower number = darker room)
    int ldrValue = analogRead(LDR_PIN);

    // Check the internal clock to see how long the Arduino has been running
    unsigned long currentMillis = millis();

    // METRONOME: every 250ms, flip flashState so lights/buzzer can blink
    if (currentMillis - previousMillis >= 250) {
      previousMillis = currentMillis;
      flashState = !flashState;
    }

    // DARK ROOM: bypass the buttons entirely and show the alert
    if (ldrValue < 300) {
      handleDarkAlert();                // triggered: dark room
    }
    else {
      // check both buttons right now (true = currently pressed)
      bool leftPressed = (digitalRead(BTN_LEFT) == LOW);
      bool rightPressed = (digitalRead(BTN_RIGHT) == LOW);

      // Check both first, or the right press gets missed
      if (leftPressed && rightPressed) {
        handleArmed();                  // triggered: both buttons held
      }
      else if (leftPressed) {
        handleLeftOnly();               // triggered: left button only
      }
      else if (rightPressed) {
        handleRightOnly();              // triggered: right button only
      }
      else {
        handleIdle();                   // triggered: nothing pressed
      }
    }
  }
}


// Arduino's own startup code calls loop() automatically right after setup(),
// so the function must still exist or the sketch won't compile. It's left
// empty on purpose - the program never actually reaches it, because the
// while(true) above never lets setup() return.
void loop() {}
