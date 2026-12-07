# Biometric Attendance System with Real-Time Data Logging

An embedded biometric attendance and access control system built using an **Arduino Uno**, **R307 Optical Fingerprint Sensor**, **DS3231 RTC**, **16x2 I2C LCD**, and a **Python SQLite/CSV Data Logger**.

## Features
- **Biometric Authentication:** Fast 1:N optical fingerprint matching using the R307 sensor.
- **Accurate Timekeeping:** Hardware DS3231 Real-Time Clock (RTC) ensures tamper-proof timestamps even after power loss.
- **Instant User Feedback:** 16x2 I2C LCD display paired with status LEDs (Green/Red) and piezo buzzer alerts.
- **Real-Time Database Logging:** Automated Python serial bridge logs verified attendance into both `attendance.db` (SQLite) and `attendance_log.csv`.
- **Built-in Enrollment Mode:** Register new users directly via Serial command (`E`).

## Hardware Components
- Arduino Uno R3 (ATmega328P)
- R307 / AS608 Optical Fingerprint Sensor
- DS3231 RTC Module (with CR2032 backup cell)
- 16x2 LCD with I2C Interface (PCF8574)
- Green LED, Red LED, 220Ω Resistors (x2), 5V Active Buzzer

## Circuit & Pin Connections
![Circuit Diagram](hardware/circuit_diagram.png)

| Component | Module Pin | Arduino Uno Pin | Notes |
| :--- | :--- | :--- | :--- |
| **R307 Fingerprint** | VCC / GND | `5V` / `GND` | Power supply |
| **R307 Fingerprint** | TX / RX | `D2` / `D3` | UART via SoftwareSerial |
| **16x2 I2C LCD** | SDA / SCL | `A4` / `A5` | Shared I2C Bus (`0x27`) |
| **DS3231 RTC** | SDA / SCL | `A4` / `A5` | Shared I2C Bus (`0x68`) |
| **Green LED** | Anode (+) | `D5` | Via 220Ω resistor (Access Granted) |
| **Red LED** | Anode (+) | `D6` | Via 220Ω resistor (Access Denied) |
| **Active Buzzer** | Positive (+) | `D7` | Audio feedback |

## Setup & Execution
1. **Firmware Setup:**
   - Open `firmware/biometric_attendance/biometric_attendance.ino` in **Arduino IDE 2**.
   - Install `Adafruit Fingerprint Sensor Library`, `LiquidCrystal_I2C`, and `RTClib` via Library Manager.
   - Select **Arduino Uno** and upload the sketch.
2. **Enroll Fingerprints:**
   - Open the Serial Monitor at `9600` baud.
   - Send `E`, enter a user ID (`1`–`4`), and place the finger twice as prompted.
   - Close the Serial Monitor before starting the Python logger.
3. **Run Real-Time Database Logger:**
   ```bash
   pip install pyserial
   python software/database_logger.py
   ```
   *(Update `SERIAL_PORT` inside `database_logger.py` to match your Arduino port, e.g., `COM3` or `/dev/ttyUSB0`.)*

## Testing & Verification Results
| Test ID | Test Scenario | Expected Outcome | Result |
| :--- | :--- | :--- | :--- |
| **TC-01** | System Boot & RTC Sync | LCD displays live time and `"Place Finger... READY"` | **PASS** |
| **TC-02** | Fingerprint Enrollment | Stores template to flash memory on double scan | **PASS** |
| **TC-03** | Authorized Scan (ID #1) | Green LED, short beep, LCD welcome, logged to SQLite & CSV | **PASS** |
| **TC-04** | Unauthorized Scan | Red LED, long buzzer tone, `"Access Denied!"`, no DB write | **PASS** |
| **TC-05** | Power Loss Retention | DS3231 maintains accurate timestamp via coin cell | **PASS** |

## Sample Logged Output (`software/sample_attendance_log.csv`)
```csv
User ID,Name,Timestamp,Confidence Score
1,Aarav Sharma,2026-12-07 09:02:14,158
2,Priya Nair,2026-12-07 09:05:41,134
3,Rohan Verma,2026-12-07 09:11:03,149
4,Ananya Iyer,2026-12-07 09:14:27,162
```
