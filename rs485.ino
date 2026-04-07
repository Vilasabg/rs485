#include <SoftwareSerial.h>
#include <LiquidCrystal.h>

#define RX_PIN A4
#define TX_PIN A5

SoftwareSerial rs485(RX_PIN, TX_PIN);
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

uint8_t req[] = {0x01, 0x04, 0x00, 0x00, 0x00, 0x02, 0x71, 0xCB};

uint8_t res[20];

void setup() {
  rs485.begin(9600);
  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("L-N Voltage");
}

void loop() {
  int i = 0;

  rs485.write(req, 8);
  rs485.flush();

  delay(500);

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

  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(voltage, 1);
  lcd.print(" V");

  Serial.print("Voltage: ");
  Serial.println(voltage);

  delay(2000);
}