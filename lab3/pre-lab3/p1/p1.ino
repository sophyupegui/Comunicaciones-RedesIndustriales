// #include <Arduino.h>
#include <Wire.h>

// Dirección I2C del MPU-9250
#define MPU9250_ADDRESS 0x68

// Registros del MPU-9250
#define PWR_MGMT_1 0x6B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B

#define CONFIG 0x1A

// Función para escribir un registro por I2C
void writeRegister(uint8_t deviceAddress, uint8_t registerAddress, uint8_t data) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.write(data);
  Wire.endTransmission();
}

// Configuración del acelerómetro
void setupAccelerometer() {

  // Despertar el MPU-9250
  writeRegister(MPU9250_ADDRESS, PWR_MGMT_1, 0x00);

  // Configurar el rango del acelerómetro a ±2g
  writeRegister(MPU9250_ADDRESS, ACCEL_CONFIG, 0x00);

  // Configurar el filtro digital de bajo paso (DLPF) para el acelerómetro
  writeRegister(MPU9250_ADDRESS, CONFIG, 0x06);
  
}

// Función para leer un registro por I2C
uint8_t readRegister(uint8_t deviceAddress, uint8_t registerAddress) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.endTransmission(false);
  Wire.requestFrom(deviceAddress, 1);
  return Wire.read();
}

// Función para leer los valores del acelerómetro
void readAccelerometer(int16_t &accelX, int16_t &accelY, int16_t &accelZ) {
  accelX = (readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H) << 8) | readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H + 1);
  accelY = (readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H + 2) << 8 | readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H + 3));
  accelZ = (readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H + 4) << 8 | readRegister(MPU9250_ADDRESS, ACCEL_XOUT_H + 5));
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Configurar el acelerómetro
  setupAccelerometer();
}

void loop() {
  int16_t accelX, accelY, accelZ;

  // Leer los valores del acelerómetro
  readAccelerometer(accelX, accelY, accelZ);

  // Mostrar los valores en el monitor serial
  Serial.print("Acelerómetro: X = ");
  Serial.print(accelX);
  Serial.print(", Y = ");
  Serial.print(accelY);
  Serial.print(", Z = ");
  Serial.println(accelZ);

  delay(1000);  // Esperar 1 segundo antes de la siguiente lectura
}

