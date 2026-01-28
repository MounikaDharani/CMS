#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <SPI.h>
#include <MFRC522.h>

// Define RFID Pins
#define SS_PIN 10
#define RST_PIN 9
MFRC522 mfrc522(SS_PIN, RST_PIN);

// LCD I2C Address
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Define IR Sensor and Servo Pins
#define entrySensor 2
#define exitSensor 3
#define buzzerPin 4
#define servoPin1 5  // First Servo pin (Entry Gate)
#define servoPin2 6  // Second Servo pin (Exit Gate)

Servo gateServo1;  // Servo for Entry Gate
Servo gateServo2;  // Servo for Exit Gate

// Variables
int visitorCount = 0;
const int MAX_LIMIT = 6;  // Maximum number of visitors allowed

// Timing variables
unsigned long entryMillis = 0;  
unsigned long exitMillis = 0;   
const long gateOpenDuration = 2000; // 2 seconds for the gate to remain open

void setup() {
    Serial.begin(9600);
    SPI.begin();
    mfrc522.PCD_Init();  // Initialize RFID module

    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Crowd System");

    pinMode(entrySensor, INPUT);
    pinMode(exitSensor, INPUT);
    pinMode(buzzerPin, OUTPUT);

    gateServo1.attach(servoPin1);  // Attach first servo to pin 5 (Entry Gate)
    gateServo2.attach(servoPin2);  // Attach second servo to pin 6 (Exit Gate)

    gateServo1.write(0);  // Initially close entry gate
    gateServo2.write(0);  // Initially close exit gate

    delay(2000);
    lcd.clear();
}

void loop() {
    checkRFID();  // Check RFID Access
    updateVisitorCount();  // Count visitors

    // Display on LCD
    lcd.setCursor(0, 0);
    lcd.print("Visitors: ");
    lcd.print(visitorCount);
    lcd.setCursor(0, 1);
    lcd.print("Limit: ");
    lcd.print(MAX_LIMIT);
}

// Function to check RFID Tag
void checkRFID() {
    if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
        return;
    }

    Serial.print("RFID UID: ");
    String tagID = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        tagID += String(mfrc522.uid.uidByte[i], HEX);
    }

    tagID.toLowerCase();  // Convert the scanned UID to lowercase
    Serial.println(tagID);  // Print the scanned UID for debugging

    // Check if the RFID UID matches entry or exit access UIDs
    if (tagID == "a36d631a" || tagID == "f357c80c") {  // UIDs for Entry Gate
        Serial.println("Access Granted!");
        lcd.setCursor(0, 1);
        lcd.print("Access Granted!");

        // Open the entry gate
        gateServo1.write(90);
        entryMillis = millis(); 

        // UPDATED: Decrease visitor count when RFID is used at Entry Gate
        if (visitorCount > 0) {  
            visitorCount--;  
        }

        delay(1000); 
    } 

    else if (tagID == "ce074603" || tagID == "be123a03") {  // UIDs for Exit Gate
        Serial.println("Exit Access Granted!");
        lcd.setCursor(0, 1);
        lcd.print("Exit Access Granted!");

        // Open the exit gate
        gateServo2.write(90);
        exitMillis = millis();

        delay(3000);
    } 

    else {
        Serial.println("Access Denied!");
        lcd.setCursor(0, 1);
        lcd.print("Access Denied!");
        digitalWrite(buzzerPin, HIGH);
        delay(1000);
        digitalWrite(buzzerPin, LOW);
    }

    delay(1000);
    lcd.clear();
}

// Function to Count Visitors and Control Gate
void updateVisitorCount() {
    static unsigned long lastDebounceTimeEntry = 0; 
    static unsigned long lastDebounceTimeExit = 0;  
    const unsigned long debounceDelay = 300;  

    int entryState = digitalRead(entrySensor);
    int exitState = digitalRead(exitSensor);

    unsigned long currentMillis = millis(); 

    // Check Entry Sensor (detect when a person enters)
    if (entryState == LOW && (currentMillis - lastDebounceTimeEntry) > debounceDelay) {  
        if (visitorCount < MAX_LIMIT) {
            visitorCount++;  
            gateServo1.write(90);
            entryMillis = currentMillis; 
            Serial.println("Person Entered");
        }
        lastDebounceTimeEntry = currentMillis;  
    }

    // Check Exit Sensor (detect when a person exits)
    if (exitState == LOW && (currentMillis - lastDebounceTimeExit) > debounceDelay) {  
        if (visitorCount > 0) {
            visitorCount--;  
            gateServo2.write(90);  
            exitMillis = currentMillis; 
            Serial.println("Person Exited");
        }
        lastDebounceTimeExit = currentMillis;  
    }

    // Close Entry Gate after 2 seconds
    if (currentMillis - entryMillis >= gateOpenDuration && gateServo1.read() == 90) {
        gateServo1.write(0);  
    }

    // Close Exit Gate after 2 seconds
    if (currentMillis - exitMillis >= gateOpenDuration && gateServo2.read() == 90) {
        gateServo2.write(0);  
    }

    // If no visitors, ensure both gates are closed
    if (visitorCount == 0) {
        gateServo1.write(0);
        gateServo2.write(0);
    }
}  
