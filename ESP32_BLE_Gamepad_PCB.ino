#include <dummy.h>

/*
 * ANDROID GAMEPAD
 * {A=1, B=2, C=3, X=4, Y=5, Z=6, L1=7, R1=8, L2=9, R2=10,
 * Select=11, Start=12, PS=13, L3=14 , R3=15} 
 * 
 * PS GAMEPAD MODE
 * {SQUARE=1, X=2, CIRCLE=3, TRIANGLE=4, L1=5, R1=6, L2=7, R2=8,
 * Select=9, Start=10, L3=11, R3=12, PS=13}
 * 
 */

#include <Arduino.h>
#include <BleGamepad.h>
#include "esp_pm.h"
#include "esp_sleep.h"


//ABXY BUTTONS
#define X_BUTTON 4         // A
#define CIRCLE_BUTTON 5                                                                                             // B
#define TRIANGLE_BUTTON 0  // Y
#define SQUARE_BUTTON 0     // X

//TRIGGERS
#define R1_BUTTON 0
#define R2_BUTTON 0
#define L1_BUTTON 0
#define L2_BUTTON 0

//MENU BUTTONS
#define START_BUTTON 0
#define SELECT_BUTTON 0
#define PS_BUTTON 0

//JOYSTICKS BUTTONS
#define R3_BUTTON 0
#define L3_BUTTON 0

//JOYSTICKS
#define LEFT_VRX_JOYSTICK 2
#define LEFT_VRY_JOYSTICK 3
#define RIGHT_VRX_JOYSTICK 0
#define RIGHT_VRY_JOYSTICK 0

#define NUM_BUTTONS 2

// Power management settings
#define INACTIVE_TIMEOUT_MS 300000  // 300 seconds of inactivity before sleep
#define JOYSTICK_DEADZONE 1500       // Minimum joystick movement to be considered "active"
#define BATTERY_PIN 0              // Pin to read battery voltage (GPIO0 for ESP32-C6)
#define LOOP_DELAY_MS 10           // Delay between main loop iterations to reduce CPU load
#define LOW_POWER_TIMEOUT_MS 300000    // 5 minutes

// Choose a button pin that supports RTC wakeup (GPIO 4 is a good choice on ESP32)
#define WAKEUP_BUTTON_PIN X_BUTTON

// Power management variables
unsigned long lastActivityTime = 0;
bool lowPowerMode = false;
uint8_t batteryPercentage = 100;
unsigned long lastBatteryCheck = 0;
const unsigned long BATTERY_CHECK_INTERVAL = 120000; // Check battery every 2 minutes

// Previous joystick values for change detection
uint16_t prevLeftVrx = 0;
uint16_t prevLeftVry = 0;
uint16_t prevRightVrx = 0;
uint16_t prevRightVry = 0;

//The order of these three arrays matters a lot, be carefully when changing them
//int buttonsPins[NUM_BUTTONS] = {X_BUTTON, CIRCLE_BUTTON, TRIANGLE_BUTTON, SQUARE_BUTTON,
//                          R1_BUTTON, R2_BUTTON, L1_BUTTON, L2_BUTTON,
//                          START_BUTTON, SELECT_BUTTON, PS_BUTTON,
//                          R3_BUTTON, L3_BUTTON};
int buttonsPins[NUM_BUTTONS] = {X_BUTTON, CIRCLE_BUTTON};

//There is not buttons for Y and Z
//int androidGamepadButtons[NUM_BUTTONS] = {1, 2, 3, 4, 8, 10, 7, 9, 12, 11, 13, 15, 14};
//int PS1GamepadButtons[NUM_BUTTONS] = {2, 3, 4, 1, 6, 8, 5, 7, 10, 9, 13, 12, 11};
//int PCGamepadButtons[NUM_BUTTONS] = {1, 2, 4, 3, 6, 8, 5, 7, 16, 9, 0, 12, 11};
int androidGamepadButtons[NUM_BUTTONS] = {1, 2};
int PS1GamepadButtons[NUM_BUTTONS] = {2, 3};
int PCGamepadButtons[NUM_BUTTONS] = {1, 2};


uint16_t leftVrxJoystickLecture = 0;
uint16_t leftVryJoystickLecture = 0;

uint16_t leftVrxJoystickValue = 0;
uint16_t leftVryJoystickValue = 0;
uint16_t rightVrxJoystickValue = 0;
uint16_t rightVryJoystickValue = 0;



typedef enum{ANDROID, PS1, PC} GamepadModes;
GamepadModes gamepadMode = PC;


BleGamepad bleGamepad("Tandy Deluxe Joystick", "RetroMod");
BleGamepadConfiguration bleGamepadConfig;


void setup() {
  // put your setup code here, to run once:
  delay(1000);
  Serial.begin(115200);

  // Initialize power management
  initializePowerManagement();

  for(int i=0; i<NUM_BUTTONS; i++){
    pinMode(buttonsPins[i], INPUT_PULLUP);
  }

  // Setup deep sleep wake-up source (button press, active LOW)
  esp_sleep_enable_ext1_wakeup(1ULL << WAKEUP_BUTTON_PIN, ESP_EXT1_WAKEUP_ALL_LOW);

  bleGamepadConfig.setAutoReport(false);
  bleGamepadConfig.setControllerType(CONTROLLER_TYPE_GAMEPAD); // CONTROLLER_TYPE_JOYSTICK, CONTROLLER_TYPE_GAMEPAD (DEFAULT), CONTROLLER_TYPE_MULTI_AXIS
  bleGamepadConfig.setVid(0xe502);
  bleGamepadConfig.setPid(0xabcd);
  bleGamepadConfig.setHatSwitchCount(4);
  bleGamepad.begin(&bleGamepadConfig);

  // Set initial battery level
  updateBatteryLevel();
  bleGamepad.setBatteryLevel(batteryPercentage);
  
  lastActivityTime = millis();

  leftVrxJoystickLecture = analogRead(LEFT_VRX_JOYSTICK);
  leftVryJoystickLecture = analogRead(LEFT_VRY_JOYSTICK);
  rightVrxJoystickValue = 0;
  rightVryJoystickValue = 0;

  prevLeftVrx = leftVrxJoystickValue;
  prevLeftVry = leftVryJoystickValue;
  prevRightVrx = rightVrxJoystickValue;
  prevRightVry = rightVryJoystickValue;

  setCpuFrequencyMhz(80); // Normal operation at 80 MHz
}

unsigned long inactivity = 0;

void loop() {
  inactivity = millis() - lastActivityTime;  // Update global inactivity

  // After 5 minutes of inactivity, reduce CPU speed to 40 MHz (no sleep)
  if (inactivity > LOW_POWER_TIMEOUT_MS && !lowPowerMode) {
    enterLowPowerMode();
    Serial.println("Entered low power mode (CPU freq reduced to 40 MHz).");
  }

  // Only run controller logic if BLE is connected
  if (bleGamepad.isConnected()) {
    // If activity is detected, restore CPU speed to 80 MHz
    bool activityDetected = false;
    for(int i=0; i<NUM_BUTTONS; i++){
      if(!digitalRead(buttonsPins[i])){
        activityDetected = true;
        break;
      }
    }

    // Read joystick values
    leftVrxJoystickLecture = analogRead(LEFT_VRX_JOYSTICK);
    leftVryJoystickLecture = analogRead(LEFT_VRY_JOYSTICK);

    // Compute joystick values
    leftVrxJoystickValue = map(leftVrxJoystickLecture, 10, 3380, 0, 32737);
    leftVryJoystickValue = map(leftVryJoystickLecture, 10, 3380, 0, 32737);
    rightVrxJoystickValue = 0;
    rightVryJoystickValue = 0;

    // Check for significant joystick movement
    if (!activityDetected) {
      if (abs(leftVrxJoystickValue - prevLeftVrx) > JOYSTICK_DEADZONE ||
          abs(leftVryJoystickValue - prevLeftVry) > JOYSTICK_DEADZONE ||
          abs(rightVrxJoystickValue - prevRightVrx) > JOYSTICK_DEADZONE ||
          abs(rightVryJoystickValue - prevRightVry) > JOYSTICK_DEADZONE) {
        activityDetected = true;
      }
    }

    int deltaLeftVrx = abs(leftVrxJoystickValue - prevLeftVrx);
    int deltaLeftVry = abs(leftVryJoystickValue - prevLeftVry);
    int deltaRightVrx = abs(rightVrxJoystickValue - prevRightVrx);
    int deltaRightVry = abs(rightVryJoystickValue - prevRightVry);

    // If activity is detected, restore normal CPU speed
    if (activityDetected) {
      if (lowPowerMode) {
        exitLowPowerMode();
        Serial.println("Exited low power mode (CPU freq restored to 80 MHz).");
      }
      lastActivityTime = millis();
      Serial.print("Activity detected. Joystick movement: ");
      Serial.print("Lx: "); Serial.print(deltaLeftVrx);
      Serial.print(" Ly: "); Serial.print(deltaLeftVry);
      Serial.print(" Rx: "); Serial.print(deltaRightVrx);
      Serial.print(" Ry: "); Serial.println(deltaRightVry);
    }

    // Update previous joystick values
    prevLeftVrx = leftVrxJoystickValue;
    prevLeftVry = leftVryJoystickValue;
    prevRightVrx = rightVrxJoystickValue;
    prevRightVry = rightVryJoystickValue;

    // --- Handle BLE gamepad reports ---
    switch(gamepadMode){
      case ANDROID:
        for(int i=0; i<NUM_BUTTONS; i++){
          if(!digitalRead(buttonsPins[i])){
              bleGamepad.press(androidGamepadButtons[i]);   
          }
          else{
              bleGamepad.release(androidGamepadButtons[i]);     
          }
        } 
        joysticksHandlerForMobile(leftVrxJoystickValue, leftVryJoystickValue, rightVrxJoystickValue, rightVryJoystickValue);
        break;

      case PS1:
        for(int i=0; i<NUM_BUTTONS; i++){
          if(!digitalRead(buttonsPins[i])){
            bleGamepad.press(PS1GamepadButtons[i]);     
          }
          else{
            bleGamepad.release(PS1GamepadButtons[i]);      
          }
        } 
        joysticksHandlerForMobile(leftVrxJoystickValue, leftVryJoystickValue, rightVrxJoystickValue, rightVryJoystickValue);
        break;

      case PC:
        for(int i=0; i<NUM_BUTTONS; i++){
          if(!digitalRead(buttonsPins[i])){
            bleGamepad.press(PCGamepadButtons[i]);
          }
          else{
            bleGamepad.release(PCGamepadButtons[i]);
          }
        }
        joysticksHandlerForPC(leftVrxJoystickValue, leftVryJoystickValue, rightVrxJoystickValue, rightVryJoystickValue);
        break;
    }

    bleGamepad.sendReport();
  }

  // Update battery level periodically (this can run always)
  if (millis() - lastBatteryCheck > BATTERY_CHECK_INTERVAL) {
    updateBatteryLevel();
    if (bleGamepad.isConnected()) {
      bleGamepad.setBatteryLevel(batteryPercentage);
    }
    lastBatteryCheck = millis();
  }

  if (lowPowerMode) {
    delay(500); // Longer delay in low power mode (e.g., 100 ms)
  } else {
    delay(LOOP_DELAY_MS); // Normal delay (e.g., 10 ms)
  }
}

void joysticksHandlerForMobile(uint16_t leftVrx, uint16_t leftVry, uint16_t rightVrx, uint16_t rightVry){
  bleGamepad.setLeftThumb(leftVrx, leftVryJoystickValue);
  bleGamepad.setRightThumb(rightVrxJoystickValue, rightVryJoystickValue);  
}

void joysticksHandlerForPC(uint16_t leftVrx, uint16_t leftVry, uint16_t rightVrx, uint16_t rightVry){
  bleGamepad.setX(leftVrxJoystickValue);
  bleGamepad.setY(leftVryJoystickValue);
  bleGamepad.setZ(rightVrxJoystickValue);
  bleGamepad.setRX(rightVryJoystickValue);
}

// Power management functions
void initializePowerManagement() {
  // Configure power management for ESP32-C6
  // Note: If this doesn't compile, the simpler version below will work
  #ifdef CONFIG_PM_ENABLE
  esp_pm_config_t pm_config = {
    .max_freq_mhz = 160,
    .min_freq_mhz = 80,
    .light_sleep_enable = true
  };
  esp_pm_configure(&pm_config);
  Serial.println("Power management configured");
  #else
  // Fallback: just set initial CPU frequency
  setCpuFrequencyMhz(160);
  Serial.println("Basic power management (CPU frequency only)");
  #endif
}

void enterLowPowerMode() {
  Serial.println("Entering low power mode...");
  lowPowerMode = true;
  setCpuFrequencyMhz(80); // Lower to 80 MHz for low power mode (do not use 40 MHz)
}

void exitLowPowerMode() {
  Serial.println("Exiting low power mode...");
  lowPowerMode = false;
  setCpuFrequencyMhz(80); // Restore to 80 MHz for normal operation
}

void updateBatteryLevel() {
  // Read battery voltage (adjust this based on your voltage divider circuit)
  // This assumes a voltage divider that scales the battery voltage to ADC range
  int adcReading = analogRead(BATTERY_PIN);
  
  // Convert ADC reading to voltage (3.3V reference, 12-bit ADC)
  float voltage = (adcReading * 3.3) / 4095.0;
  
  // Convert voltage to battery percentage
  // Adjust these values based on your battery characteristics
  // Example for a 3.7V Li-Po battery:
  int analogMilliVolts = analogReadMilliVolts(BATTERY_PIN);
  float batteryVoltage = (analogMilliVolts * 2.0) / 1000.0; // in volts

  

  if (batteryVoltage >= 4.2) {
      batteryPercentage = 100;
  } else if (batteryVoltage >= 4.0) {
      batteryPercentage = map(batteryVoltage * 100, 400, 420, 75, 100);
  } else if (batteryVoltage >= 3.7) {
      batteryPercentage = map(batteryVoltage * 100, 370, 400, 50, 75);
  } else if (batteryVoltage >= 3.5) {
      batteryPercentage = map(batteryVoltage * 100, 350, 370, 10, 50);
  } else if (batteryVoltage >= 3.2) {
      batteryPercentage = map(batteryVoltage * 100, 320, 350, 1, 10);
  } else {
      batteryPercentage = 0;
  }

  
  // Ensure percentage is within valid range
  batteryPercentage = constrain(batteryPercentage, 0, 100);
  
  Serial.print("Battery voltage: ");
  Serial.print(batteryVoltage);
  Serial.print("V, Percentage: ");
  Serial.print(batteryPercentage);
  Serial.println("%");
  Serial.print("inactivity: ");
  Serial.print(inactivity);
  Serial.print(" ms, lowPowerMode: ");
  Serial.println(lowPowerMode);
}