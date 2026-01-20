// SALOME ESPITIA & SOPHIA UPEGUI 

#define SDA_PIN 21  // Definir el pin SDA
#define SCL_P

IN 22  // Definir el pin SCL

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

// Configuración de los pines SDA y SCL
void i2c_init() {
  pinMode(SDA_PIN, OUTPUT);
  pinMode(SCL_PIN, OUTPUT);
}

// Generar condición de inicio en I2C
void i2c_start() {
  digitalWrite(SDA_PIN, HIGH);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SDA_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, LOW);
}

// Generar condición de parada en I2C
void i2c_stop() {
  digitalWrite(SDA_PIN, LOW);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SDA_PIN, HIGH);
  delayMicroseconds(5);
}

// Escribir un bit en I2C
void i2c_write_bit(bool bit) {
  digitalWrite(SDA_PIN, bit);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, LOW);
}

// Leer un bit en I2C
bool i2c_read_bit() {
  pinMode(SDA_PIN, INPUT);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  bool bit = digitalRead(SDA_PIN);
  digitalWrite(SCL_PIN, LOW);
  pinMode(SDA_PIN, OUTPUT);
  return bit;
}

// Enviar un byte a través de I2C
bool i2c_write(uint8_t data) {
  for (int i = 7; i >= 0; i--) {
    i2c_write_bit((data >> i) & 1);
  }
  return !i2c_read_bit(); // Leer el ACK
}

// Leer un byte de I2C
uint8_t i2c_read(bool ack) {
  uint8_t data = 0;
  pinMode(SDA_PIN, INPUT);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(SCL_PIN, HIGH);
    delayMicroseconds(5);
    data |= (digitalRead(SDA_PIN) << i);
    digitalWrite(SCL_PIN, LOW);
    delayMicroseconds(5);
  }
  pinMode(SDA_PIN, OUTPUT);
  i2c_write_bit(!ack);
  return data;
}

// Escribir en un registro del MPU9250
void writeRegister(uint8_t deviceAddress, uint8_t registerAddress, uint8_t data) {
  i2c_start();
  i2c_write(deviceAddress << 1); 
  i2c_write(registerAddress);
  i2c_write(data);
  i2c_stop();
}

// Leer un registro de 16 bits
int16_t read16BitRegister(uint8_t registerAddress) {
  i2c_start();
  i2c_write(MPU9250_ADDRESS << 1);
  i2c_write(registerAddress);
  i2c_start();
  i2c_write((MPU9250_ADDRESS << 1) | 1);
  int16_t value = (i2c_read(true) << 8) | i2c_read(false);
  i2c_stop();
  return value;
}

// Leer los valores del acelerómetro
void readAccelerometer(float& accelX, float& accelY, float& accelZ) {
  int16_t rawAccelX = read16BitRegister(0x3B);
  int16_t rawAccelY = read16BitRegister(0x3D);  
  int16_t rawAccelZ = read16BitRegister(0x3F);  

  accelX = rawAccelX / 16384.0;
  accelY = rawAccelY / 16384.0;
  accelZ = rawAccelZ / 16384.0;
}

// Configurar el MPU9250
void configureMPU() {
  writeRegister(MPU9250_ADDRESS, PWR_MGMT_1, 0x00);
  writeRegister(MPU9250_ADDRESS, ACCEL_CONFIG, 0x00);
  writeRegister(MPU9250_ADDRESS, CONFIG, 0x06);
  writeRegister(MPU9250_ADDRESS, FILTER, 0x03);
}

// Calcular CRC Modbus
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

// Enviar trama Modbus
void enviarFreq(uint8_t unitID, uint8_t function, uint16_t registerAddress, uint16_t data) {
  uint8_t tramo[8] = { unitID, function, registerAddress >> 8, registerAddress & 0xFF, data >> 8, data & 0xFF };
  uint16_t crc = calculateCRC(tramo, 6);
  tramo[6] = crc & 0xFF;
  tramo[7] = crc >> 8;
  Serial.write(tramo, 8);
}

// Enviar comandos de control
void FWD() { enviarFreq(0x01, 0x06, 0x2000, 0x0012); delay(100); }
void REV() { enviarFreq(0x01, 0x06, 0x2000, 0x0022); delay(100); }
void STOP() { enviarFreq(0x01, 0x06, 0x2000, 0x0021); delay(100); }

void setup() {
  Serial.begin(9600);
  i2c_init();
  configureMPU();
}

void loop() {
  float accelX, accelY, accelZ;
  readAccelerometer(accelX, accelY, accelZ);

  int currentState = (accelY >= accelYThreshold) ? 1 : (accelY <= -accelYThreshold) ? -1 : 0;

  if (currentState != previousState && currentState != 0) {
    if (currentState == 1) FWD();
    else if (currentState == -1) REV();
    previousState = currentState;
  } else if (currentState == 0) {
    STOP();
  }

  if (abs(accelX) > accelXStopThreshold) {
    STOP();
    previousState = 0;
  } else {
    uint16_t frequency = map(abs(accelY) * 100, 0, 100, MIN_FREQUENCY, MAX_FREQUENCY);
    enviarFreq(0x01, 0x06, 0x2001, frequency);
  }

  delay(100);
}
