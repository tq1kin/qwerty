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
#define BTN_LEFT 9     // The left button pin
#define BTN_RIGHT 8    // The right button pin

// Tells the Arduino how to talk to the screen using the pins we just named
TM1637Display display(CLK, DIO);

// A list (array) of our LED lights: Red, Green, Blue, Yellow
const int ledPins[] = {4, 5, 6, 7}; 
const int numLeds = 4;

// Drawing letters on a basic screen is hard. We have to tell it exactly 
// which tiny lines to light up to make shapes that look like letters.
const uint8_t seg_nO[] = { 0x54, 0x3F, 0x00, 0x00 }; // Draws "nO" - Not ON
const uint8_t seg_L[]  = { 0x38, 0x00, 0x00, 0x00 }; // Draws "L" - Left
const uint8_t seg_r[]  = { 0x00, 0x00, 0x00, 0x50 }; // Draws "r" - Right
const uint8_t seg_bO[] = { 0x00, 0x7C, 0x3F, 0x00 }; // Draws "bO" - BOTH ON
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
// To review comments below for editing

// Arduino still requires setup() to exist, and still calls it once, 
// automatically, when the board powers on. Instead of writing a separate 
// loop() function, we finish setup() with a standard "while (true)" loop 
// that runs forever - this is what replaces loop(). The loop's only job
// is to read the sensors/buttons and call the matching function above.
// ==========================================

// ==========================================
// SETUP
// void() setup is programmed to reset the Arduino and run once at startup. 
// It is to reset all components on the board to OFF state
// ==========================================
void setup() {
  Serial.begin(9600); // Initialize serial communication
  for (int i = 0; i < numLeds; i++) {   // array + loop: configure every LED pin
    pinMode(ledPins[i], OUTPUT);
  }

  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BUZ_PIN, OUTPUT);

  display.setBrightness(0x0f);
}

// ==========================================
// MAIN LOOP
// Arduino's own startup code calls main() automatically right after setup(),
// so the function must still exist or the sketch won't compile. It's left
// empty on purpose - the program never actually reaches it, because the
// while(true) above never lets setup() return.
// ==========================================
void main() {
  // Variable to store user input
  int status = 0;
  int input = 0;

  // Check the internal clock to see how long the Arduino has been running
  unsigned long currentMillis = millis();
  handleIdle();

  // THE METRONOME: Every 250 milliseconds, flip flashState back and forth.
  if (currentMillis - previousMillis >= 250) {
    previousMillis = currentMillis;
    flashState = !flashState;
  }

  // Read how bright the room is (Lower number = darker room)
  int ldrValue = analogRead(LDR_PIN);
  
  switch (ldrValue < 500)
  {
    case true:{
      Serial.println("Do you want to force start the machine? Please input 1 for yes, 2 for no.");
      input = Serial.parseInt();
      while (input != 1 && input != 2) {        
          Serial.println("Invalid input. Please input 1 for yes, 2 for no.");
          input = Serial.parseInt();
        }
      if (input == 1)
        {
          Serial.println("Machine will be turned on according to the user's YES input.");
        }
        else if (input == 2)
        {
          Serial.println("Machine will not be turned on according to the user's NO input.");
        }
      }
      break;
      
    case false:{
      Serial.println("Sunlight detected, machine will be powered on, please press the buttons to continue.");
      break;
    }
  }

  while (true) {
    if (ldrValue < 500 && input == 1 || ldrValue >=500){
    
      // Read how bright the room is (Lower number = darker room)
      int ldrValue2 = analogRead(LDR_PIN);

      // LDR: Check LDR value to see if the room is dark. If it is, trigger the dark alert.
      if (ldrValue2 < 500) {
        handleDarkAlert(); // triggered: dark room
        if (status != 1) {
          Serial.println("Machine is not detecting any sunlight.");
          status = 1;
        }
      }

      else {      
        if (status != 2) {
          Serial.println("Sunlight detected, machine will be powered on, please press the buttons to continue.");
          Serial.println("Press the left button to turn on the left light, press the right button to turn on the right light, or press both buttons to turn on both lights.");
          status = 2;
        }

        // Read the buttons to see if either is pressed. LOW means pressed, HIGH means not pressed.
        bool leftPressed = (digitalRead(BTN_LEFT) == LOW);
        bool rightPressed = (digitalRead(BTN_RIGHT) == LOW);

        // Check both first, or the right press gets missed
        if (leftPressed && rightPressed) {
          handleArmed();                  // triggered: both buttons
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
  
    else if (ldrValue < 500 && input == 2){
      handleIdle();
      return; // Exit the main loop and terminate the program if the room is dark and the user chose not to force start
    }
  }
}