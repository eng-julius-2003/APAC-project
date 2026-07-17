#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Hardware I2C Address for LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Servo Configuration
Servo gateServo;
const int servoPin = 12; 

// Gate Sensors (Barrier Control)
const int entryTrig = 2;
const int entryEcho = 3;
const int exitTrig  = 4;
const int exitEcho  = 5;

// Parking Space Sensors (Array Mapping)
const int slotTrig[] = {6, 8};
const int slotEcho[] = {7, 9};

// Indicator LEDs (Array Mapping)
const int ledPins[] = {10, 11}; 

// System Variables
int availableSlots = 2; 

// State variables to prevent double-counting as a car passes
bool entryActive = false;
bool exitActive = false;

void setup() {
  // Clear any locked states on the I2C communication lines
  Wire.begin();
  delay(100); 
  
  // Physical LCD initialization sequence
  lcd.begin(16, 2);
  lcd.backlight();
  lcd.clear();
  
  // Attach and position the servo motor arm to closed (0 degrees)
  gateServo.attach(servoPin);
  gateServo.write(0); 
  
  // Setup Gate Pins
  pinMode(entryTrig, OUTPUT);
  pinMode(entryEcho, INPUT);
  pinMode(exitTrig, OUTPUT);
  pinMode(exitEcho, INPUT);
  
  // Setup Slot and LED Pins using the array loop
  for (int i = 0; i < 2; i++) {
    pinMode(slotTrig[i], OUTPUT);
    pinMode(slotEcho[i], INPUT);
    pinMode(ledPins[i], OUTPUT);
    
    // INITIAL STATE: Keep LEDs turned ON immediately at startup
    digitalWrite(ledPins[i], HIGH); 
  }

  // Startup verification screen
  lcd.setCursor(0, 0);
  lcd.print("SYSTEM ONLINE");
  lcd.setCursor(0, 1);
  lcd.print("PARKING SLOT SYSTEM");
  delay(2000);
  lcd.clear();
}

void loop() {
  // 1. Monitor Individual Parking Spaces & Update LEDs Only (Windowed: 2cm to 20cm)
  for (int i = 0; i < 2; i++) {
    long slotDist = readDistance(slotTrig[i], slotEcho[i]);
    
    // If an object is detected in sight (between 2cm and 20cm)
   if (slotDist > 2 && slotDist <= 8) {
      digitalWrite(ledPins[i], LOW);   // Object in sight -> TURN LIGHT OFF
    } else {
      digitalWrite(ledPins[i], HIGH);  // Slot clear/Nothing in sight -> LIGHT STAYS ON
    }
    delay(25); // Small delay to prevent sensor sound waves from blending together
  }

  // 2. Check Entrance Gate -> Triggers Servo AND Subtracts Slot (Windowed: 2cm to 20cm)
  long entryDist = readDistance(entryTrig, entryEcho);
  if (entryDist > 2 && entryDist <= 4) {
    if (!entryActive) { 
      entryActive = true;
      
      if (availableSlots > 0) {
        availableSlots--;    // SUBTRACT SLOT ON ENTRANCE
        displayUpdate();     
        
        gateServo.write(90); // Lift barrier arm
        delay(4000);         // 4-second window for the car to pass through
        gateServo.write(0);  // Drop barrier arm
      } 
      else {
        // PARKING FULL: Lock gate down and flash warning message
        gateServo.write(0); 
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("  PARKING FULL  ");
        lcd.setCursor(0, 1);
        lcd.print(" GATE IS LOCKED ");
        delay(3000); 
        lcd.clear();
      }
    }
  } else {
    entryActive = false; // Reset flag when car completely exits the gate sensor frame
  }

  // 3. Check Exit Gate -> Adds Slot Only (Windowed: 2cm to 4cm)
  long exitDist = readDistance(exitTrig, exitEcho);
  if (exitDist > 2 && exitDist <= 4) {
    if (!exitActive) { 
      exitActive = true;
      
      if (availableSlots < 2) {
        availableSlots++;    // ADD SLOT ON EXIT
      }
      displayUpdate();       // Instantly show the new number on screen
      delay(2000);           // Buffer delay to let car clear the exit lane completely
    }
  } else {
    exitActive = false; // Reset flag when car leaves the exit sensor path
  }

  // Continuous background refresh for screen accuracy
  displayUpdate();
  delay(50);
}

// Low-timeout distance calculation processor
long readDistance(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  
  // A 5000us timeout window keeps a loose wire from locking up the microchip execution
  long duration = pulseIn(echo, HIGH, 5000); 
  if (duration == 0) return -1; 
  return duration * 0.034 / 2;
}

void displayUpdate() {
  lcd.setCursor(0, 0);
  lcd.print("Slots Available:");
  lcd.setCursor(0, 1);
  lcd.print("     [ ");
  lcd.print(availableSlots);
  lcd.print(" / 2 ]     "); 
}