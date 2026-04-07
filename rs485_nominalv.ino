#include <SoftwareSerial.h>
#include <LiquidCrystal.h>

#define RX_PIN A4
#define TX_PIN A5

SoftwareSerial rs485(RX_PIN, TX_PIN);
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

uint8_t req12[] = {0x01, 0x04, 0x00, 0x06, 0x00, 0x02, 0x10, 0x0B}; 
uint8_t req23[] = {0x01, 0x04, 0x00, 0x08, 0x00, 0x02, 0x70, 0x08}; 
uint8_t req31[] = {0x01, 0x04, 0x00, 0x0A, 0x00, 0x02, 0xD1, 0xC9};
uint8_t reqLN[] = {0x01, 0x04, 0x00, 0x00, 0x00, 0x02, 0x71, 0xCB};

uint8_t res[20];

float readVoltage(uint8_t *req) {
  int i = 0;

  rs485.write(req, 8);
  rs485.flush();
  delay(300);

  unsigned long t = millis();
  while (millis() - t < 1000) {
    if (rs485.available()) {
      res[i++] = rs485.read();
      if (i >= 9) break;
    }
  }

  float voltage = 0;

  if (i >= 9) {
    uint32_t raw = ((uint32_t)res[5] << 24) |
                   ((uint32_t)res[6] << 16) |
                   ((uint32_t)res[3] << 8)  |
                   res[4];

    memcpy(&voltage, &raw, 4);
  }

  return voltage;
}

void setup() {
  rs485.begin(9600);
  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Voltage Monitor");
}

void loop() {

  float v12 = readVoltage(req12);
  float v23 = readVoltage(req23);
  float v31 = readVoltage(req31);

  Serial.print("LL -> V12: "); Serial.print(v12);
  Serial.print(" V23: "); Serial.print(v23);
  Serial.print(" V31: "); Serial.println(v31);

  bool llAvailable = (v12 > 150 || v23 > 150 || v31 > 150);
  bool is3phase   = (v12 > 150 && v23 > 150 && v31 > 150);

  float voltageToCheck;
  float nominal;
  String mode;

  if (llAvailable) {

    if (is3phase) {
      voltageToCheck = (v12 + v23 + v31) / 3.0;
      nominal = 440.0;
      mode = "3-PHASE";
    } else {
      voltageToCheck = v12;  
      nominal = 230.0;
      mode = "1-PHASE";
    }

  } else {
    float LN = readVoltage(reqLN);

    Serial.print("LN voltage: ");
    Serial.println(LN);

    voltageToCheck = LN;
    nominal = 230.0;
    mode = "L-N MODE";
  }

  float upper = nominal * 1.10;
  float lower = nominal * 0.90;

  String status = "NORMAL";

  if (voltageToCheck > upper) {
    status = "OVER VOLT";
  } 
  else if (voltageToCheck < lower) {
    status = "UNDER VOLT";
  }

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(mode);

  lcd.setCursor(0, 1);
  lcd.print(voltageToCheck, 0);
  lcd.print("V ");
  lcd.print(status);

  delay(2000);
}