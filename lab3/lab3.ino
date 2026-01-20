// SALOME ESPITIA & SOPHIA UPEGUI

#include <Wire.h>

#define MPU9250_ADDRESS 0x68  
#define PWR_MGMT_1 0x6B
#define ACCEL_CONFIG 0x1C
#define CONFIG 0x1A
#define FILTER 0x1A
#define MIN_FREQUENCY 0
#define MAX_FREQUENCY 6000 // Hz

// Variables MPU
float accelYThreshold = 0.1;
float accelXStopThreshold = 0.4; 

// Estado previo MPU
int previousState = 0; 

// Función para escribir un registro por I2C
void writeRegister(uint8_t deviceAddress, uint8_t registerAddress, uint8_t data) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.write(data);
  Wire.endTransmission();
}

// Función para leer un registro de 16 bits
int16_t read16BitRegister(uint8_t registerAddress) {
  Wire.beginTransmission(MPU9250_ADDRESS);
  Wire.write(registerAddress);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDRESS, 2);
  return Wire.read() << 8 | Wire.read();
}

// Función para leer los valores del acelerómetro
void readAccelerometer(float& accelX, float& accelY, float& accelZ) {
 
  static float accelXBuffer[5] = {0};  
  static float accelYBuffer[5] = {0};  
  static float accelZBuffer[5] = {0};  
  static int bufferIndex = 0;  

  int16_t rawAccelX = read16BitRegister(0x3B);
  int16_t rawAccelY = read16BitRegister(0x3D);  
  int16_t rawAccelZ = read16BitRegister(0x3F);  

  accelXBuffer[bufferIndex] = rawAccelX / 16384.0;
  accelYBuffer[bufferIndex] = rawAccelY / 16384.0;
  accelZBuffer[bufferIndex] = rawAccelZ / 16384.0;

  bufferIndex = (bufferIndex + 1) % 5;

  accelX = 0;
  accelY = 0;
  accelZ = 0;

  for (int i = 0; i < 5; i++) {
    accelX += accelXBuffer[i];
    accelY += accelYBuffer[i];
    accelZ += accelZBuffer[i];
  }

  accelX = round((accelX / 5) * 100) / 100.0;
  accelY = round((accelY / 5) * 100) / 100.0;
  accelZ = round((accelZ / 5) * 100) / 100.0;
}

// Función para configurar el MPU9250
void configureMPU() {
  writeRegister(MPU9250_ADDRESS, PWR_MGMT_1, 0x00);
  writeRegister(MPU9250_ADDRESS, ACCEL_CONFIG, 0x00);
  writeRegister(MPU9250_ADDRESS, CONFIG, 0x06);
  writeRegister(MPU9250_ADDRESS, FILTER, 0x03);  // Filtro pasa-bajas de 44 Hz
}

// Función para calcular el CRC
uint16_t calculateCRC(uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    
    for (int j = 0; j < 8; j++) {
      
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    
    }

  }
  return crc;
}

// Función para enviar una trama Modbus
void enviarFreq(uint8_t unitID, uint8_t function, uint16_t registerAddress, uint16_t data) {
  uint8_t tramo[8];
  tramo[0] = unitID;
  tramo[1] = function;
  tramo[2] = (registerAddress >> 8) & 0xFF;
  tramo[3] = registerAddress & 0xFF;
  tramo[4] = (data >> 8) & 0xFF;
  tramo[5] = data & 0xFF;

  uint16_t crc = calculateCRC(tramo, 6);
  tramo[6] = crc & 0xFF;
  tramo[7] = (crc >> 8) & 0xFF;

  Serial.write(tramo, 8);
}

// Funcion para enviar FOWARD
void FWD() {
  enviarFreq(0x01, 0x06, 0x2000, 0x0012); 
  delay(100);

}

// Funcion para enviar REVERSE
void REV() {
  enviarFreq(0x01, 0x06, 0x2000, 0x0022);
  delay(100);

}

// Funcion para enviar STOP
void STOP() {
  enviarFreq(0x01, 0x06, 0x2000, 0x0021);
  delay(100);

}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  configureMPU();
}

void loop() {

  float accelX, accelY, accelZ;
  readAccelerometer(accelX, accelY, accelZ);

  int currentState = (accelY >= accelYThreshold) ? 1 : (accelY <= -accelYThreshold) ? -1 : 0;

  if (currentState != previousState && currentState != 0) {

    if (currentState == 1) {
      FWD();
    
    } else if (currentState == -1) {
      REV();
    
    }

    previousState = currentState;
  
  } else if (currentState == 0) {
    STOP(); 

  }

  if (abs(accelX) > accelXStopThreshold) {
    STOP();
    previousState = 0;

  } else {
    
    if (accelY >= accelYThreshold && accelY <= 1) {
      uint16_t frequency = map(abs(accelY) * 100, 0, 100, MIN_FREQUENCY, MAX_FREQUENCY);
      enviarFreq(0x01, 0x06, 0x2001, frequency);
    
    } else if (accelY <= -accelYThreshold && accelY >= -1) {
      uint16_t frequency = map(abs(accelY) * 100, 0, 100, MIN_FREQUENCY, MAX_FREQUENCY);
      enviarFreq(0x01, 0x06, 0x2001, frequency);
    
    } else if (accelY > -accelYThreshold && accelY < accelYThreshold) {
      STOP();
      previousState = 0;
    
    }

  }

  delay(100);
}



