import serial
import sqlite3
import csv
import os
from datetime import datetime

# Update COM port (e.g., 'COM3' on Windows or '/dev/ttyUSB0' / '/dev/ttyACM0' on Linux/Mac)
SERIAL_PORT = 'COM3'
BAUD_RATE = 9600
DB_FILE = 'attendance.db'
CSV_FILE = 'attendance_log.csv'

def init_storage():
    # 1. Initialize SQLite Database
    conn = sqlite3.connect(DB_FILE)
    cursor = conn.cursor()
    cursor.execute('''
        CREATE TABLE IF NOT EXISTS attendance (
            record_id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL,
            user_name TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            confidence INTEGER NOT NULL
        )
    ''')
    conn.commit()
    conn.close()

    # 2. Initialize CSV File with headers if it doesn't exist
    if not os.path.exists(CSV_FILE):
        with open(CSV_FILE, mode='w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(['User ID', 'Name', 'Timestamp', 'Confidence Score'])

def log_attendance(user_id, name, timestamp, confidence):
    # Save to SQLite
    conn = sqlite3.connect(DB_FILE)
    cursor = conn.cursor()
    cursor.execute(
        'INSERT INTO attendance (user_id, user_name, timestamp, confidence) VALUES (?, ?, ?, ?)',
        (user_id, name, timestamp, confidence)
    )
    conn.commit()
    conn.close()

    # Save to CSV
    with open(CSV_FILE, mode='a', newline='') as f:
        writer = csv.writer(f)
        writer.writerow([user_id, name, timestamp, confidence])

    print(f"[SAVED] ID: {user_id} | Name: {name} | Time: {timestamp} | Confidence: {confidence}")

def main():
    init_storage()
    print(f"Listening for biometric logs on {SERIAL_PORT}...")
    
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line.startswith("LOG,"):
                    parts = line.split(',')
                    if len(parts) == 5:
                        _, user_id, name, timestamp, confidence = parts
                        log_attendance(int(user_id), name, timestamp, int(confidence))
                elif line.startswith("ALERT,"):
                    print(f"[SECURITY ALERT] {datetime.now().strftime('%Y-%m-%d %H:%M:%S')} - Unauthorized scan attempt!")
                elif line:
                    print(f"[DEVICE] {line}")
    except serial.SerialException as e:
        print(f"Serial Error: {e}. Check your COM port and close Arduino Serial Monitor before running.")
    except KeyboardInterrupt:
        print("\nLogger stopped safely.")

if __name__ == "__main__":
    main()
