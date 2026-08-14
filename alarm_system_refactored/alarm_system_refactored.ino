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

// A second array containing the two button input pins.
// buttonPins[0] = Left button, buttonPins[1] = Right button.
// This allows both buttons to be configured and read using a loop
// instead of repeating the same code for each physical input.
// The array does not change the button behaviour; it only groups
// the two related input devices together for easier processing.
const int buttonPins[] = {BTN_LEFT, BTN_RIGHT};
const int numButtons = 2;

// Stores the latest state of each button after they are read.
// buttonPressed[0] represents the Left button.
// buttonPressed[1] represents the Right button.
// These values are later used by the existing button decision logic.
bool buttonPressed[2];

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
// GLOBAL VARIABLES
// All variables defined here, outside of setup() and outside the while loop.
// ==========================================

int input = 0;
int status = 0;

// ==========================================
// GLOBAL FUNCTIONS
// All defined here, outside of setup() and outside the while loop.
// Each one is only called from inside the loop when its specific
// condition is triggered - the loop itself just checks conditions
// and dispatches to the right function.
// ==========================================

// Helper used by several of the scenarios below.
// Array + loop: walks through every LED pin.
void turnOffAllLEDs() {//function to turn off all leds
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], LOW);      // LOW means OFF
  }
}

// Triggered when the room is dark (when called in the void loop)
//void handleDarkAlert() {void function when low light
void handleDarkAlert() {
  display.setSegments(seg_nO);
  turnOffAllLEDs();
  digitalWrite(ledPins[0], flashState); // Red flashes with the metronome
  noTone(BUZ_PIN);
}

// Triggered when BOTH buttons are held at once (whole thing is a function) (when called in the void loop)
//7seg bO
//turnOffAllLEDs();//turn off led
//if (flashState) tone(BUZ_PIN, 1000);//when flashing, beep buzzer
//else noTone(BUZ_PIN);//without this line the buzzer will always turn on and stay on forever
void handleArmed() {//void function when light detected + 2 buttons pressed
  display.setSegments(seg_bO);
  turnOffAllLEDs();
  digitalWrite(ledPins[1], HIGH);       // Green solid
  digitalWrite(ledPins[2], HIGH);       // Blue solid
  if (flashState) tone(BUZ_PIN, 1000);
  else noTone(BUZ_PIN);
}

// Triggered when only the LEFT button is held(whole thing is a function) (when called in the void loop)
//display.setSegments(seg_L);//7segL
//void handleLeftOnly() { //void function when light is detected and left button is pressed
void handleLeftOnly() {
  display.setSegments(seg_L);
  turnOffAllLEDs();
  digitalWrite(ledPins[3], HIGH);       // Yellow solid
  noTone(BUZ_PIN);
}

// Triggered when only the RIGHT button is held when called in the void loop (when called in the void loop)
void handleRightOnly() {
  display.setSegments(seg_r);//void function when light is detected and right button is pressed
  turnOffAllLEDs();
  digitalWrite(ledPins[0], HIGH);       // Red solid
  noTone(BUZ_PIN);
}

// Triggered when it's bright and no button is pressed (called in the else loop)
void handleIdle() {
  display.setSegments(seg_clear); 
  for (int i = 0; i < numLeds; i++) {   // Array + loop: flash all LEDs together
    digitalWrite(ledPins[i], flashState);
  }
  noTone(BUZ_PIN);
}

void offState() {
  display.setSegments(seg_clear); 
  for (int i = 0; i < numLeds; i++) {   // Array + loop: flash all LEDs together
    digitalWrite(ledPins[i], HIGH);
  }
  noTone(BUZ_PIN);
}

// ==========================================
// SETUP
// void() setup is programmed to reset the Arduino and run once at startup. 
// It is to reset all components on the board to OFF state
// ==========================================
void setup() {
  Serial.begin(9600);

  // LED ARRAY + LOOP:
  // Configure every LED stored in ledPins[] as an output.
  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
  }

  // BUTTON ARRAY + LOOP:
  // Configure every button stored inside buttonPins[] as an input.
  // This allows the same loop to configure both Left and Right buttons.
  // INPUT_PULLUP means LOW = pressed and HIGH = not pressed.
  for (int i = 0; i < numButtons; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  pinMode(BUZ_PIN, OUTPUT);

  display.setBrightness(0x0f);

  // Read the initial LDR value
  int ldrValue = analogRead(LDR_PIN);

  //Initial Environment Check:
  //If dark (LDR < 500): Pauses to ask the user for a manual start via Serial input.
  //If bright: Automatically powers on and proceeds to the main loop.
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

      break;
    }

    case false:{
      Serial.println("Sunlight detected, machine will be powered on, please press the buttons to continue.");

      input = 1;

      break;
    }
  }
}

// ==========================================
// MAIN LOOP
// Arduino's own startup code calls main() automatically right after setup(),
// so the function must still exist or the sketch won't compile.
// Main Loop program will check the light level and user input, 
// and call the appropriate function to handle each scenario.
// Redundant logic is avoided by using a status variable to track the last state
// and only print messages when the state changes.
// ==========================================
void loop() {

  // Check the internal clock to see how long the Arduino has been running
  unsigned long currentMillis = millis();

  // Calculate elapsed time: If the difference between now and the last recorded time is >= 250ms
  if (currentMillis - previousMillis >= 250) {
    
    // 1. Reset the stopwatch: Save the exact time right now as our new starting point
    previousMillis = currentMillis;
    
    // 2. Toggle the heartbeat: Invert the boolean state using the NOT operator (!)
    // (If it was TRUE, it becomes FALSE. If it was FALSE, it becomes TRUE)
    flashState = !flashState;
  }

  // Machine is allowed to run
  if (input == 1) {

    // Read current light level
    int ldrValue2 = analogRead(LDR_PIN);

    // No sunlight detected
    if (ldrValue2 < 500) {
        handleDarkAlert(); // Lock the system into the dark alert state
        
        // Only print to the Serial monitor if we just transitioned into this state
        if (status != 1) {
          Serial.println("Machine is not detecting any sunlight.");
          status = 1; // Update tracking variable so this doesn't print again
        }
      }

    // Sunlight detected
    // ------------------------------------------
    // STANDARD OPERATION: Check User Inputs
    // ------------------------------------------
    else {
      // If the light just returned, print the instructions once
      if (status != 2) {
        Serial.println("New sunlight detected");
        Serial.println("Press the left button to turn on the left light, press the right button to turn on the right light, or press both buttons to turn on both lights.");
        status = 2; // Update tracking variable
      }

      // BUTTON ARRAY + LOOP:
      // Read every button stored inside buttonPins[] and save its current
      // state into the matching position inside buttonPressed[].
      //
      // Because INPUT_PULLUP is used:
      // LOW  = button is pressed
      // HIGH = button is not pressed
      //
      // System effect:
      // This continuously updates the Left and Right button states every
      // time void loop() repeats. The existing decision logic below can
      // then determine whether Left, Right, Both, or No buttons are pressed.
      for (int i = 0; i < numButtons; i++) {
        buttonPressed[i] = (digitalRead(buttonPins[i]) == LOW);
      }

      // Convert the array positions into easy-to-read names for the
      // existing button decision logic below.
      bool leftPressed = buttonPressed[0];
      bool rightPressed = buttonPressed[1];

      // PRIORITY LADDER: Evaluate combinations first, then single presses
      if (leftPressed && rightPressed) {
        handleArmed();                  // Priority 1: Both buttons held
      }
      else if (leftPressed) {
        handleLeftOnly();               // Priority 2: Left button only
      }
      else if (rightPressed) {
        handleRightOnly();              // Priority 3: Right button only
      }
      else {
        handleIdle();                   // Priority 4 (Fallback): Nothing pressed
      }
    }
  }

  // ==========================================
  // PROGRAM TERMINATION
  // If the room was dark at startup and the user input '2' (No), halt everything.
  // ==========================================
  else if (input == 2) {
    offState();
    return;
  }
}