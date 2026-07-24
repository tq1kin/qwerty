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
// ACT 2: THE SETUP
// This runs exactly ONCE when you plug the Arduino into power.
// It is like getting your ingredients out before you start cooking.
// ==========================================
void setup() {
  // Go through our list of LEDs and tell the board they are "Outputs" (sending power out)
  for(int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
  }
  
  // Tell the board the buttons are "Inputs" (listening for a push)
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BUZ_PIN, OUTPUT);
  
  // Turn the screen brightness all the way up
  display.setBrightness(0x0f); 
}


// A custom shortcut we created. Instead of writing out instructions to 
// turn off every single light one by one, we can just type "turnOffAllLEDs()" later.
void turnOffAllLEDs() {
  for(int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], LOW); // LOW means OFF
  }
}


// ==========================================
// ACT 3: THE LOOP
// This is the brain. It runs top-to-bottom, millions of times a second, forever.
// ==========================================
void loop() {
  // Read how bright the room is (Lower number = darker room)
  int ldrValue = analogRead(LDR_PIN);
  
  // Check the internal clock to see how long the Arduino has been running
  unsigned long currentMillis = millis();

  // THE METRONOME: Every 250 milliseconds, flip a switch (flashState) back and forth.
  // We will use this flipping switch to make things flash or beep in rhythm.
  if (currentMillis - previousMillis >= 250) {
    previousMillis = currentMillis;
    flashState = !flashState; // If it was True, make it False. If False, make it True.
  }

  // --- SCENARIO 1: IT IS DARK ---
  if (ldrValue < 300) { 
    display.setSegments(seg_nO);       // Show "nO" on the screen
    turnOffAllLEDs();                  // Make sure no other lights are on
    digitalWrite(ledPins[0], flashState); // Make the Red light follow the Metronome (flash)
    noTone(BUZ_PIN);                   // Keep the buzzer quiet
  } 
  
  // --- SCENARIO 2: IT IS BRIGHT ---
  else { 
    // Check if fingers are pushing the buttons right now
    bool leftPressed = (digitalRead(BTN_LEFT) == LOW);
    bool rightPressed = (digitalRead(BTN_RIGHT) == LOW);

    // Rule: We MUST check if both are pressed first! If we don't, the Arduino 
    // will just see the left one, stop reading, and ignore the right one.
    if (leftPressed && rightPressed) {
      display.setSegments(seg_bO);    // Show "bO"
      turnOffAllLEDs();               // Clear the lights
      
      digitalWrite(ledPins[1], HIGH); // Turn Green on solid
      digitalWrite(ledPins[2], HIGH); // Turn Blue on solid
      
      // Make the buzzer follow the Metronome (beep, pause, beep, pause)
      if (flashState) tone(BUZ_PIN, 1000); 
      else noTone(BUZ_PIN);
    } 
    
    // Rule: If they didn't press both, did they just press the left one?
    else if (leftPressed) {
      display.setSegments(seg_L);     // Show "L"
      turnOffAllLEDs();
      digitalWrite(ledPins[3], HIGH); // Turn Yellow on solid
      noTone(BUZ_PIN);
    } 
    
    // Rule: Did they just press the right one?
    else if (rightPressed) {
      display.setSegments(seg_r);     // Show "r"
      turnOffAllLEDs();
      digitalWrite(ledPins[0], HIGH); // Turn Red on solid
      noTone(BUZ_PIN);
    } 
    
    // Rule: If no buttons are being pressed at all, do this waiting animation.
    else {
      display.setSegments(seg_clear); // Clear the screen
      
      // Make ALL lights follow the Metronome (flash together)
      for(int i = 0; i < numLeds; i++) {
        digitalWrite(ledPins[i], flashState);
      }
      noTone(BUZ_PIN); // Keep the buzzer quiet
    }
  }
}