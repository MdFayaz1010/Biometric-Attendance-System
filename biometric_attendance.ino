#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>
#include <RTClib.h>

// Pin Definitions
#define FP_RX 2
#define FP_TX 3
#define GREEN_LED 5
#define RED_LED 6
#define BUZZER 7

// Initialize Peripherals
SoftwareSerial mySerial(FP_RX, FP_TX);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Change 0x27 to 0x3F if LCD is blank
RTC_DS3231 rtc;

// Student/Employee Database Lookup (Map ID to Name)
String getUserName(uint8_t id) {
  switch (id) {
    case 1: return "Aarav Sharma";
    case 2: return "Priya Nair";
    case 3: return "Rohan Verma";
    case 4: return "Ananya Iyer";
    default: return "Unknown User";
  }
}

void setup() {
  Serial.begin(9600);
  
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Biometric System");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("ERROR: RTC not found");
    lcd.setCursor(0, 1);
    lcd.print("RTC Error!      ");
    while (1);
  }
  // Uncomment the line below once to set RTC to PC compile time, then re-comment
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  // Initialize Fingerprint Sensor
  finger.begin(57600);
  delay(100);
  if (finger.verifyPassword()) {
    Serial.println("STATUS: Fingerprint sensor ready");
  } else {
    Serial.println("ERROR: Fingerprint sensor not found");
    lcd.setCursor(0, 1);
    lcd.print("Sensor Error!   ");
    while (1);
  }

  delay(1500);
  lcd.clear();
}

void loop() {
  displayIdleScreen();

  // Check if Serial command 'E' is sent from PC to enroll a new finger
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'E' || cmd == 'e') {
      enrollMode();
    }
  }

  int result = getFingerprintID();
  if (result > 0) {
    handleAccessGranted(result);
  } else if (result == -2) {
    handleAccessDenied();
  }
  
  delay(100);
}

void displayIdleScreen() {
  DateTime now = rtc.now();
  lcd.setCursor(0, 0);
  lcd.print("Place Finger... ");
  
  lcd.setCursor(0, 1);
  if (now.hour() < 10) lcd.print('0');
  lcd.print(now.hour());
  lcd.print(':');
  if (now.minute() < 10) lcd.print('0');
  lcd.print(now.minute());
  lcd.print(':');
  if (now.second() < 10) lcd.print('0');
  lcd.print(now.second());
  lcd.print("  READY ");
}

// Returns User ID on match, -1 if no finger, -2 if unauthorized finger
int getFingerprintID() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return -1;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return -1;

  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_OK) {
    return finger.fingerID;
  } else if (p == FINGERPRINT_NOTFOUND) {
    return -2;
  }
  return -1;
}

void handleAccessGranted(uint8_t id) {
  DateTime now = rtc.now();
  String userName = getUserName(id);

  // Format Timestamp: YYYY-MM-DD HH:MM:SS
  char timestamp[25];
  sprintf(timestamp, "%04d-%02d-%02d %02d:%02d:%02d",
          now.year(), now.month(), now.day(),
          now.hour(), now.minute(), now.second());

  // Send CSV formatted log over Serial to PC Database Logger
  // Format: LOG,<ID>,<Name>,<Timestamp>,<Confidence>
  Serial.print("LOG,");
  Serial.print(id);
  Serial.print(",");
  Serial.print(userName);
  Serial.print(",");
  Serial.print(timestamp);
  Serial.print(",");
  Serial.println(finger.confidence);

  // LCD & Hardware Feedback
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Welcome:");
  lcd.setCursor(0, 1);
  lcd.print(userName);

  digitalWrite(GREEN_LED, HIGH);
  tone(BUZZER, 2000, 150);
  delay(2000);
  digitalWrite(GREEN_LED, LOW);
  lcd.clear();
}

void handleAccessDenied() {
  Serial.println("ALERT,UNKNOWN_FINGER,ACCESS_DENIED");
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Access Denied!");
  lcd.setCursor(0, 1);
  lcd.print("Try Again...");

  digitalWrite(RED_LED, HIGH);
  tone(BUZZER, 500, 600);
  delay(2000);
  digitalWrite(RED_LED, LOW);
  lcd.clear();
}

void enrollMode() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enroll Mode");
  lcd.setCursor(0, 1);
  lcd.print("Check Serial PC");
  Serial.println("ENROLL: Enter ID (1-127) in Serial Monitor:");

  while (Serial.available() == 0);
  uint8_t id = Serial.parseInt();
  if (id == 0) return;

  Serial.print("Enrolling ID #");
  Serial.println(id);

  int p = -1;
  Serial.println("Place finger on sensor...");
  while (p != FINGERPRINT_OK) { p = finger.getImage(); }
  finger.image2Tz(1);
  Serial.println("Remove finger...");
  delay(2000);

  Serial.println("Place same finger again...");
  p = -1;
  while (p != FINGERPRINT_OK) { p = finger.getImage(); }
  finger.image2Tz(2);

  if (finger.createModel() == FINGERPRINT_OK && finger.storeModel(id) == FINGERPRINT_OK) {
    Serial.println("ENROLL_SUCCESS: Stored!");
    lcd.setCursor(0, 1);
    lcd.print("Enroll Success! ");
  } else {
    Serial.println("ENROLL_FAILED");
    lcd.setCursor(0, 1);
    lcd.print("Enroll Failed!  ");
  }
  delay(2000);
  lcd.clear();
}
