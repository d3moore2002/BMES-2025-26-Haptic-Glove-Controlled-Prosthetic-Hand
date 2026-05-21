// ════════════════════════════════════════════════════════════
// LIBRARIES
// ════════════════════════════════════════════════════════════
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h> // Replaces <Servo.h> for the PCA9685
#include "Adafruit_DRV2605.h"
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ════════════════════════════════════════════════════════════
// PIN DEFINITIONS
// ════════════════════════════════════════════════════════════
/* // Heatpad + Thermistor
#define ntc_pin A3            // Thermistor 
#define vd_power_pin 8        // 5V for the voltage divider
#define heatpad_pin 9         // Heating pad MOSFET pin
#define nominal_resistance 10000  
#define nominal_temperature 25   
#define samplingrate 5        
#define beta 3950             
#define Rref 10000 */            

// Pressure Sensors
#define PRESSURE_PIN_0 A0  //Thumb   // Sensor for motor 0
#define PRESSURE_PIN_1 A1  //Pointer    // Sensor for motor 1
#define PRESSURE_PIN_2 A2  //Middle  // Sensor for motor 2
#define PRESSURE_PIN_3 A3  //Ring  // Sensor for motor 3
#define PRESSURE_PIN_4 A4  //Pinky  // Sensor for motor 4
#define PRESSURE_THRESHOLD 20 
// ════════════════════════════════════════════════════════════
// I2C MULTIPLEXER & MOTORS (DRV2605L)
// ════════════════════════════════════════════════════════════
#define MUX_ADDR       0x70   // TCA9548A default I2C address
#define MUX_CH_DRV0    0      // Channel 0 → first DRV2605L
#define MUX_CH_DRV1    1      // Channel 1 → second DRV2605L
#define MUX_CH_DRV2    2      // Channel 1 → second DRV2605L
#define MUX_CH_DRV3    3      // Channel 1 → second DRV2605L
#define MUX_CH_DRV4    4      // Channel 1 → second DRV2605L

const uint8_t drvMuxCh[5] = {MUX_CH_DRV0, MUX_CH_DRV1, MUX_CH_DRV2, MUX_CH_DRV3, MUX_CH_DRV4};
const uint8_t pressurePin[5] = {PRESSURE_PIN_0, PRESSURE_PIN_1, PRESSURE_PIN_2, PRESSURE_PIN_3, PRESSURE_PIN_4 };
Adafruit_DRV2605 drv[5];


// ════════════════════════════════════════════════════════════
// HELPER FUNCTIONS
// ════════════════════════════════════════════════════════════


void selectMuxChannel(int8_t ch) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write((ch >= 0) ? (1 << ch) : 0x00);
  Wire.endTransmission();
}

bool initDriver(Adafruit_DRV2605 &d, uint8_t muxCh, uint8_t index) {
  selectMuxChannel(muxCh);
  if (!d.begin()) {
    Serial.print("ERROR – DRV"); Serial.print(index); Serial.println(" not found");
    return false;
  }
  d.selectLibrary(1);
  d.setMode(DRV2605_MODE_INTTRIG);
  Serial.print("DRV"); Serial.print(index); Serial.println(" OK");
  return true;
}

void updateMotor(Adafruit_DRV2605 &d, uint8_t muxCh, uint8_t sensorPin)  {
  selectMuxChannel(muxCh); // aim I2C at this driver
  int raw = analogRead(sensorPin);
  int constrained = constrain(raw, 0, 820);
  uint8_t effect = map(constrained, 0, 820, 0, 140);

  if (raw > PRESSURE_THRESHOLD) {
    d.setWaveform(0, effect);
    d.setWaveform(1, effect);
    d.setWaveform(2, effect);
    d.setWaveform(3, effect);
    d.setWaveform(4, 0); // terminate waveform sequence
    d.go();
  } else {
    d.stop();
  }
}

// ════════════════════════════════════════════════════════════
// SETUP
// ════════════════════════════════════════════════════════════
void setup(){
  Serial.begin(115200);
  Wire.begin();

  
  // — I2C Multiplexer & DRV2605L ————————————————————
  Serial.println("Initialising Dual DRV2605L + TCA9548A...");
  for (int i = 0; i < 5; i++) {
    initDriver(drv[i], drvMuxCh[i], i);
  }
  selectMuxChannel(-1); // Disable mux channels when idle


  Serial.println("Setup Complete.\n");
  delay(10);
}

// ════════════════════════════════════════════════════════════
// MAIN LOOP
// ════════════════════════════════════════════════════════════
void loop(){
  
  // —-------------------------------------------------------------------
  // PRESSURE SENSORS + VIBRATIONAL MOTORS
  // —-------------------------------------------------------------------
    for(int i = 0; i < 5; i++){
      Serial.println("Pressure Pin " + String(analogRead(pressurePin[0]))); //Change pin to test if readings are coming
      updateMotor(drv[i], drvMuxCh[i], pressurePin[i]);
    }
    selectMuxChannel(-1); // idle: disable all channels to free I2C bus
    delay(10);
  }
  
