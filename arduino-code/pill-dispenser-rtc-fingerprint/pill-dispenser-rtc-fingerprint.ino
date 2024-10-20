#include <Servo.h>
#include <LiquidCrystal.h>
#include <DS3231_Simple.h>
#include <SoftwareSerial.h>
#include <Adafruit_Fingerprint.h>
#define SW_INC A0
#define SW_DEC A1
#define SW_ENTER A2
#define BUZZER_PIN A3
#define RTC_SDA_PIN A4 #SDA
#define RTC_SCL_PIN A5 #SCL

String MOBILE_NO = "+919878283268";
// pin #2 is IN from sensor (YELLOW wire)
// pin #3 is OUT from arduino  (WHITE wire)
SoftwareSerial mySerial(2, 3);
const int servo_pins[5] = { 4, 5, 6, 7 };
LiquidCrystal lcd(8, 9, 10, 11, 12, 13);

DS3231_Simple Clock;
Servo servo[5];
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
#define MED_SLOTS 4
#define MED_TO_DISPENSE_COUNT 4
const int lower_ranges[2] = { 0, 0 };
const int upper_ranges[2] = { 23, 60 };
int values[][2] = { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
int med_to_dispense[][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };

int slot = 0;
int cur_hour = 0, cur_minute = 0;
void setup() {

  lcd.begin(16, 2);
  Serial.begin(9600);
  Clock.begin();
  //  set_time();
  pinMode(SW_INC, INPUT_PULLUP);
  pinMode(SW_DEC, INPUT_PULLUP);
  pinMode(SW_ENTER, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  for (int i = 0; i < MED_SLOTS; i++) {
    servo[i].attach(servo_pins[i]);
    servo[i].write(0);
    delay(100);
  }
  digitalWrite(BUZZER_PIN, LOW);
  lcd.setCursor(0, 0);
  lcd.print("Pills Dispenser");
  setup_fingerprint();
  delay(1500);
  take_input();
}
void loop() {
  print_time_on_lcd();
  if (values[slot][0] == cur_hour && values[slot][1] == cur_minute) {

    sendMessage("It's time to take medicine");
    lcd.clear();
    char msg[17];
    lcd.setCursor(0, 0);
    sprintf(msg, "Slot -> %d", slot + 1);
    lcd.print(msg);
    lcd.setCursor(0, 1);
    lcd.print("Place your finger");
    beep();
    while (true) {
      beep();
      int id = getFingerprintID();
      if (id == 1 || id == 2) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(msg);
        lcd.setCursor(0, 1);
        lcd.print("Dispensing pills");
        dispense_pill();
        sendMessage("Took medicine");
        break;
      } else {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(msg);
        lcd.setCursor(0, 1);
        lcd.print("Finger not match");
        delay(200);
      }
    }
  }
  delay(1000);
}
void sendMessage(String msg) {
  Serial.println("AT+CMGF=1");    //Sets the GSM Module in Text Mode
  delay(1000);  // Delay of 1000 milli seconds or 1 second
  Serial.println("AT+CMGS=\"" + MOBILE_NO + "\"\r"); // Replace x with mobile number
  delay(1000);
  Serial.println(msg);// The SMS text you want to send
  delay(100);
  Serial.println((char)26);// ASCII code of CTRL+Z
  delay(1000);
}
void setup_fingerprint() {
  // set the data rate for the sensor serial port
  finger.begin(57600);
  delay(5);
  if (finger.verifyPassword()) {
    Serial.println("Found fingerprint sensor!");
  } else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) {
      delay(1);
    }
  }

  Serial.println(F("Reading sensor parameters"));
  finger.getParameters();
  Serial.print(F("Status: 0x"));
  Serial.println(finger.status_reg, HEX);
  Serial.print(F("Sys ID: 0x"));
  Serial.println(finger.system_id, HEX);
  Serial.print(F("Capacity: "));
  Serial.println(finger.capacity);
  Serial.print(F("Security level: "));
  Serial.println(finger.security_level);
  Serial.print(F("Device address: "));
  Serial.println(finger.device_addr, HEX);
  Serial.print(F("Packet len: "));
  Serial.println(finger.packet_len);
  Serial.print(F("Baud rate: "));
  Serial.println(finger.baud_rate);

  finger.getTemplateCount();

  if (finger.templateCount == 0) {
    Serial.print("Sensor doesn't contain any fingerprint data. Please run the 'enroll' example.");
  } else {
    Serial.println("Waiting for valid finger...");
    Serial.print("Sensor contains ");
    Serial.print(finger.templateCount);
    Serial.println(" templates");
  }
}
void dispense_pill() {
  beep();
  Serial.print("Dispensing med for slot [");
  for (int j = 0; j < MED_TO_DISPENSE_COUNT; j++) {
    Serial.print(med_to_dispense[slot][j]);
    Serial.print(" ");
  }
  Serial.print("]");
  for (int j = 0; j < MED_TO_DISPENSE_COUNT; j++) {

    if (med_to_dispense[slot][j]) {
      servo[j].write(120);
      delay(1000);

      servo[j].write(0);
      delay(1000);
    }
  }
  slot++;
  if (slot == MED_SLOTS) slot = 0;
}
void print_time_on_lcd() {
  // Create a variable to hold the data
  char msg[17];
  DateTime MyDateAndTime;

  // Ask the clock for the data.
  MyDateAndTime = Clock.read();
  cur_hour = MyDateAndTime.Hour;
  cur_minute = MyDateAndTime.Minute;
  // And use it
  Serial.print("Time: ");
  Serial.print(cur_hour);
  Serial.print(":");
  Serial.println(cur_minute);

  lcd.clear();
  lcd.setCursor(0, 0);
  sprintf(msg, "Time -> %02d:%02d", cur_hour, cur_minute);
  lcd.print(msg);
  lcd.setCursor(0, 1);
  sprintf(msg, "Slot -> %d", slot + 1);
  lcd.print(msg);
}
void set_time() {
  // Create a variable to hold the data
  DateTime MyTimestamp;

  // Load it with the date and time you want to set, for example
  //   Saturday the 3rd of October 2020 at 14:17 and 33 Seconds...
  MyTimestamp.Day = 19;
  MyTimestamp.Month = 10;
  MyTimestamp.Year = 24;
  MyTimestamp.Hour = 22;
  MyTimestamp.Minute = 33;
  MyTimestamp.Second = 0;

  // Then write it to the clock
  Clock.write(MyTimestamp);

  // And use it, we will read it back for example...
  Serial.print("The time has been set to: ");
  Clock.printTo(Serial);
  Serial.println();
}
void take_input() {
  for (int i = 0; i < MED_SLOTS; i++) {
    for (int j = 0; j < 2; j++) {
      input(i, j);
    }
    for (int j = 0; j < MED_TO_DISPENSE_COUNT; j++) {
      input_for_dispense(i, j);
    }

    Serial.print("Slot ");
    Serial.print(i + 1);
    Serial.print(" -> ");
    Serial.print(values[i][0]);
    Serial.print(":");
    Serial.print(values[i][1]);
    Serial.print(" [ ");
    for (int j = 0; j < MED_TO_DISPENSE_COUNT; j++) {
      Serial.print(med_to_dispense[i][j]);
      Serial.print(" ");
    }
    Serial.println("]");
  }
}
void beep() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000);
  digitalWrite(BUZZER_PIN, LOW);
  delay(1000);
}
void input_for_dispense(int index, int sub_index) {

  print_lcd_for_dispense(index, sub_index);
  while (1) {
    if (digitalRead(SW_INC)) {
      delay(20);
      while (digitalRead(SW_INC))
        ;
      delay(100);
      med_to_dispense[index][sub_index] = 1;
      print_lcd_for_dispense(index, sub_index);

    } else if (digitalRead(SW_DEC)) {
      delay(20);
      while (digitalRead(SW_DEC))
        ;
      delay(100);

      med_to_dispense[index][sub_index] = 0;
      print_lcd_for_dispense(index, sub_index);
    } else if (digitalRead(SW_ENTER)) {
      delay(20);
      while (digitalRead(SW_ENTER))
        ;
      beep();
      return;
    }
  }
}
void input(int index, int sub_index) {
  print_lcd(index);
  while (1) {
    if (digitalRead(SW_INC)) {
      delay(20);
      while (digitalRead(SW_INC))
        ;
      delay(100);
      if (values[index][sub_index] < upper_ranges[sub_index]) {
        values[index][sub_index] += 1;
        print_lcd(index);
      }

    } else if (digitalRead(SW_DEC)) {
      delay(20);
      while (digitalRead(SW_DEC))
        ;
      delay(100);
      if (values[index][sub_index] > lower_ranges[sub_index]) {
        values[index][sub_index] -= 1;
        print_lcd(index);
      }
    } else if (digitalRead(SW_ENTER)) {
      delay(20);
      while (digitalRead(SW_ENTER))
        ;
      beep();
      return;
    }
  }
}

void print_lcd_for_dispense(int index, int sub_index) {
  char msg[17];
  lcd.clear();
  lcd.setCursor(0, 0);
  sprintf(msg, "Time Slot : %d", index + 1);
  lcd.print(msg);


  lcd.setCursor(0, 1);
  sprintf(msg, "Med %d: %s", sub_index + 1, med_to_dispense[index][sub_index] ? "YES" : "NO");
  lcd.print(msg);
  delay(20);
}
void print_lcd(int index) {

  char msg[17];
  lcd.clear();
  lcd.setCursor(0, 0);
  sprintf(msg, "Time Slot : %d", index + 1);
  lcd.print(msg);
  lcd.setCursor(0, 1);
  sprintf(msg, "24h - %02d:%02d", values[index][0], values[index][1]);
  lcd.print(msg);
  delay(20);
}
void print_slots() {
  for (int i = 0; i < 5; i++) {
    Serial.print("Slot ");
    Serial.print(i + 1);
    Serial.print(" -> ");
    Serial.print(values[i][0]);
    Serial.print(":");
    Serial.println(values[i][1]);
  }
}

uint8_t getFingerprintID() {
  uint8_t p = finger.getImage();
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image taken");
      break;
    case FINGERPRINT_NOFINGER:
      Serial.println("No finger detected");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      break;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      break;
    default:
      Serial.println("Unknown error");
      break;
  }

  // OK success!

  p = finger.image2Tz();
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      break;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      break;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      break;
    default:
      Serial.println("Unknown error");
      break;
  }

  // OK converted!
  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    Serial.println("Found a print match!");
    // found a match!
    Serial.print("Found ID #");
    Serial.print(finger.fingerID);
    Serial.print(" with confidence of ");
    Serial.println(finger.confidence);
    return finger.fingerID;
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("Did not find a match");
  } else {
    Serial.println("Unknown error");
  }
  return -1;
}

// returns -1 if failed, otherwise returns ID #
int getFingerprintIDez() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return -1;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return -1;

  p = finger.fingerFastSearch();
  if (p != FINGERPRINT_OK) return -1;

  // found a match!
  Serial.print("Found ID #");
  Serial.print(finger.fingerID);
  Serial.print(" with confidence of ");
  Serial.println(finger.confidence);
  return finger.fingerID;
}
