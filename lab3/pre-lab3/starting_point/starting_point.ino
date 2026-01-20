#include <Wire.h>

// Variables MPU
#define MPU9250_ADDRESS 0x68

#define PWR_MGMT_1 0x6B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B
#define CONFIG 0x1A
#define MIN_GYRO_RANGE -0.1
#define MAX_GYRO_RANGE 0.1

// Variables variador
#define MIN_FREQUENCY 0
#define MAX_FREQUENCY 6000 // Hz


// Escribir por I2C
void writeRegister(uint8_t deviceAddress, uint8_t registerAddress, uint8_t data) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.write(data);
  Wire.endTransmission();
}

// Leer por I2C
uint8_t readRegister(uint8_t deviceAddress, uint8_t registerAddress) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.endTransmission(false);
  Wire.requestFrom(deviceAddress, 1);
  return Wire.read();
}

// Configuración del acelerómetro
void setupAccelerometer() {
  writeRegister(MPU9250_ADDRESS, PWR_MGMT_1, 0x00);
  writeRegister(MPU9250_ADDRESS, ACCEL_CONFIG, 0x00);
  writeRegister(MPU9250_ADDRESS, CONFIG, 0x06);
}

// Leer valores acelerómetro
void readAccelerometer(float &aX, float &aY, float &aZ) {
  Wire.beginTransmission(MPU9250_ADDRESS);
  Wire.write(ACCEL_XOUT_H); 
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDRESS, 6);

  int16_t accelX = (Wire.read() << 8) | Wire.read(); // 16384.0
  int16_t accelY = (Wire.read() << 8) | Wire.read();
  int16_t accelZ = (Wire.read() << 8) | Wire.read(); 

  aX = accelX / 16384.0; // Conversión a g (para ±2g)
  aY = accelY / 16384.0;
  aZ = accelZ / 16384.0;
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  setupAccelerometer();
}

void loop() {

  float aX, aY, aZ;

  readAccelerometer(aX, aY, aZ);

  Serial.print("X = "); // acceleracion
  Serial.print(aX);

  Serial.print(" | Y = ");
  Serial.print(aY);
  
  Serial.print(" | Z = "); // stop
  Serial.println(aZ);

  delay(1000); 

}