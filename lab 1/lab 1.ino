void setup() {
  // put your setup code here, to run once:

  Serial.begin(9600,SERIAL_8N1); // 8E1 8N1 8O1

}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.print("SOPH");
  delay(1000);

}
