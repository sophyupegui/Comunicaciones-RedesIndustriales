#include <Wire.h>
 
#define MPU9250_ADDRESS 0x68  
// #define SDA_PIN 21            
// #define SCL_PIN 22        

#define PWR_MGMT_1 0x6B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B
#define CONFIG 0x1A
#define FILTRO 0x1A

// Variables variador
#define MIN_FREQUENCY 0
#define MAX_FREQUENCY 6000 // Hz

// Variables
float ay_pot = 0.1;
float ax_stop = 0.4;

int estado_anterior = 0; 

// Función para escribir un registro por I2C
void writeRegister(uint8_t deviceAddress, uint8_t registerAddress, uint8_t data) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(registerAddress);
  Wire.write(data);
  Wire.endTransmission();
}

// Funciones para leer registros
int16_t read16BitRegister(uint8_t registerAddress) {
  Wire.beginTransmission(MPU9250_ADDRESS);
  Wire.write(registerAddress);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDRESS, 2);
  
  int16_t data = Wire.read() << 8 | Wire.read();
  return data;
}

void readAccelerometro(float& ax, float& ay, float& az) {
 
  static float ax_buffer[5] = {0};  
  static float ay_buffer[5] = {0};  
  static float az_buffer[5] = {0};  
  static int index = 0;  
 
 
  int16_t accelX = read16BitRegister(0x3B);
  int16_t accelY = read16BitRegister(0x3D);  
  int16_t accelZ = read16BitRegister(0x3F);  
 
  ax_buffer[index] = accelX / 16384.0;
  ay_buffer[index] = accelY / 16384.0;
  az_buffer[index] = accelZ / 16384.0;
 
  index = (index + 1) % 5;
 
  ax = 0;
  ay = 0;
  az = 0;

  for (int i = 0; i < 5; i++) {
    ax += ax_buffer[i];
    ay += ay_buffer[i];
    az += az_buffer[i];
  }
 
  ax = round((ax/5)*100)/100.0;
  ay = round((ay/5)*100)/100.0;
  az = round((az/5)*100)/100.0;

}
 
void configMPU() {
  writeRegister(MPU9250_ADDRESS, PWR_MGMT_1, 0x00);
  writeRegister(MPU9250_ADDRESS, ACCEL_CONFIG, 0x00);
  writeRegister(MPU9250_ADDRESS, CONFIG, 0x06);
  writeRegister(MPU9250_ADDRESS, FILTRO, 0x03);  // filtro pasa-bajas 44 Hz

}

uint16_t calculate_crc(std::initializer_list<uint8_t> data) {
  uint16_t crc = 0xFFFF;
  for (uint8_t byte : data) {
      crc ^= byte;
      
      for (int i = 0; i < 8; i++) {
         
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
 
void enviarModbus(float velocidad) {
  int frecuencia = map(velocidad * 100, 0, 100, 0, 6000); // Convierte de 0-1g a 0-60Hz
  uint8_t highByte = (frecuencia >> 8) & 0xFF;
  uint8_t lowByte = frecuencia & 0xFF;
 
  uint16_t crc = calculate_crc({0x01, 0x06, 0x20, 0x01, highByte, lowByte});
  uint8_t crcLow = crc & 0xFF;
  uint8_t crcHigh = (crc >> 8) & 0xFF;
 
  Serial.write(0x01);
  Serial.write(0x06);
  Serial.write(0x20);
  Serial.write(0x01);
  Serial.write(highByte);
  Serial.write(lowByte);
  Serial.write(crcLow);
  Serial.write(crcHigh);
}
 
void setup() {
  Serial.begin(9600);
  Wire.begin();
  configMPU();
}

void loop() {
 
  float ax, ay, az, angle_ay, angle_ax;
  readAccelerometro(ax, ay, az);  
 
  int estado_actual = (ay >= ay_pot) ? 1 : (ay <= -ay_pot) ? -1 : 0;
 
  if (estado_actual != estado_anterior && estado_actual != 0) {  
     
      if (estado_actual == 1) {
        Serial.write(0x01);
        Serial.write(0x06);
        Serial.write(0x20);
        Serial.write(0x00);
        Serial.write(0x00);
        Serial.write(0x12);
        Serial.write(0x02);
        Serial.write(0x07);

        delay(100);

      } else if (estado_actual == -1) {
        Serial.write(0x01);
        Serial.write(0x06);
        Serial.write(0x20);
        Serial.write(0x00);
        Serial.write(0x00);
        Serial.write(0x22);
        Serial.write(0x02);
        Serial.write(0x13);

        delay(100);
      }
      
      estado_anterior = estado_actual;

  } else if (estado_actual==0)  {
    Serial.write(0x01);
    Serial.write(0x06);
    Serial.write(0x20);
    Serial.write(0x00);
    Serial.write(0x00);
    Serial.write(0x21);
    Serial.write(0x42);    
    Serial.write(0x12);
    
    delay(100);
  }
 
  if (abs(ax) > ax_stop) {
    Serial.write(0x01);
    Serial.write(0x06);
    Serial.write(0x20);
    Serial.write(0x00);
    Serial.write(0x00);
    Serial.write(0x21);
    Serial.write(0x42);    
    Serial.write(0x12);

    estado_anterior = 0;

  } else {

    if (ay >= ay_pot && ay <= 1) {
      enviarModbus(abs(ay));  

    } else if (ay<= -ay_pot && ay >= -1) {
      enviarModbus(abs(ay));

    } else if (ay>-ay_pot && ay<ay_pot) {
      Serial.write(0x01);
      Serial.write(0x06);
      Serial.write(0x20);
      Serial.write(0x00);
      Serial.write(0x00);
      Serial.write(0x21);
      Serial.write(0x42);    
      Serial.write(0x12);

      estado_anterior=0;
    }

  }
 
  delay(100);

}
 
 
