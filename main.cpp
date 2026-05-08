#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>

// =======================
// ESP32 I2C pins for IMUs
// =======================
const int SDA_PIN = 21;
const int SCL_PIN = 22;

// IMU addresses
// Left IMU:  AD0 -> GND   = 0x68
// Right IMU: AD0 -> 3.3V  = 0x69
const uint8_t LEFT_IMU_ADDR = 0x68;
const uint8_t RIGHT_IMU_ADDR = 0x69;

// =======================
// FSR pins
// =======================
const int LEFT_FSR_PIN = 34;
const int RIGHT_FSR_PIN = 35;

const int FSR_THRESHOLD = 1200;

// =======================
// RC522 RFID pins
// =======================
// RC522 SDA / SS  -> GPIO5
// RC522 SCK       -> GPIO18
// RC522 MOSI      -> GPIO23
// RC522 MISO      -> GPIO19
// RC522 RST       -> GPIO4
#define RFID_SS_PIN 5
#define RFID_RST_PIN 4

MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);

// =======================
// IMU thresholds
// =======================
const float SWING_THRESHOLD = 60.0;
const float SHAKE_THRESHOLD = 150.0;

// MPU register
const uint8_t PWR_MGMT_1 = 0x6B;

// RFID state
String lastUID = "";
unsigned long lastRFIDReadTime = 0;
const unsigned long RFID_COOLDOWN = 1000; // ms

struct IMUData
{
  float ax;
  float ay;
  float az;
  float gx;
  float gy;
  float gz;
  float motion;
  bool swing;
  bool shake;
  bool connected;
};

bool checkIMU(uint8_t imuAddr)
{
  Wire.beginTransmission(imuAddr);
  return Wire.endTransmission() == 0;
}

bool initIMU(uint8_t imuAddr)
{
  Wire.beginTransmission(imuAddr);
  Wire.write(PWR_MGMT_1);
  Wire.write(0x00); // wake up MPU
  byte result = Wire.endTransmission();
  delay(100);
  return result == 0;
}

int16_t read16(uint8_t imuAddr, uint8_t reg)
{
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0)
  {
    return 0;
  }

  Wire.requestFrom(imuAddr, (uint8_t)2);

  if (Wire.available() < 2)
  {
    return 0;
  }

  uint8_t highByte = Wire.read();
  uint8_t lowByte = Wire.read();

  return (int16_t)((highByte << 8) | lowByte);
}

IMUData readIMU(uint8_t imuAddr)
{
  IMUData data;

  data.connected = checkIMU(imuAddr);

  if (!data.connected)
  {
    data.ax = 0;
    data.ay = 0;
    data.az = 0;
    data.gx = 0;
    data.gy = 0;
    data.gz = 0;
    data.motion = 0;
    data.swing = false;
    data.shake = false;
    return data;
  }

  int16_t rawAX = read16(imuAddr, 0x3B);
  int16_t rawAY = read16(imuAddr, 0x3D);
  int16_t rawAZ = read16(imuAddr, 0x3F);

  int16_t rawGX = read16(imuAddr, 0x43);
  int16_t rawGY = read16(imuAddr, 0x45);
  int16_t rawGZ = read16(imuAddr, 0x47);

  data.ax = rawAX / 16384.0;
  data.ay = rawAY / 16384.0;
  data.az = rawAZ / 16384.0;

  data.gx = rawGX / 131.0;
  data.gy = rawGY / 131.0;
  data.gz = rawGZ / 131.0;

  data.motion =
      abs(data.gx) +
      abs(data.gy) +
      abs(data.gz) +
      abs(data.ax) * 20 +
      abs(data.ay) * 20 +
      abs(data.az - 1.0) * 20;

  data.swing = data.motion > SWING_THRESHOLD;
  data.shake = data.motion > SHAKE_THRESHOLD;

  return data;
}

void printIMUJson(const char *name, IMUData data)
{
  Serial.print("\"");
  Serial.print(name);
  Serial.print("\":{");

  Serial.print("\"connected\":");
  Serial.print(data.connected ? 1 : 0);

  Serial.print(",\"ax\":");
  Serial.print(data.ax, 3);
  Serial.print(",\"ay\":");
  Serial.print(data.ay, 3);
  Serial.print(",\"az\":");
  Serial.print(data.az, 3);

  Serial.print(",\"gx\":");
  Serial.print(data.gx, 2);
  Serial.print(",\"gy\":");
  Serial.print(data.gy, 2);
  Serial.print(",\"gz\":");
  Serial.print(data.gz, 2);

  Serial.print(",\"motion\":");
  Serial.print(data.motion, 1);

  Serial.print(",\"swing\":");
  Serial.print(data.swing ? 1 : 0);

  Serial.print(",\"shake\":");
  Serial.print(data.shake ? 1 : 0);

  Serial.print("}");
}

String getUIDString(MFRC522::Uid uid)
{
  String uidString = "";

  for (byte i = 0; i < uid.size; i++)
  {
    if (uid.uidByte[i] < 0x10)
    {
      uidString += "0";
    }

    uidString += String(uid.uidByte[i], HEX);

    if (i < uid.size - 1)
    {
      uidString += ":";
    }
  }

  uidString.toUpperCase();
  return uidString;
}

String readRFID()
{
  unsigned long now = millis();

  if (now - lastRFIDReadTime < RFID_COOLDOWN)
  {
    return "";
  }

  if (!rfid.PICC_IsNewCardPresent())
  {
    return "";
  }

  if (!rfid.PICC_ReadCardSerial())
  {
    return "";
  }

  String uid = getUIDString(rfid.uid);

  lastUID = uid;
  lastRFIDReadTime = now;

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  return uid;
}

void setup()
{
  delay(1500);
  Serial.begin(115200);
  delay(500);

  // =======================
  // Start IMU I2C
  // =======================
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000); // safer for long jumper wires

  pinMode(LEFT_FSR_PIN, INPUT);
  pinMode(RIGHT_FSR_PIN, INPUT);

  bool leftIMUReady = initIMU(LEFT_IMU_ADDR);
  bool rightIMUReady = initIMU(RIGHT_IMU_ADDR);

  // =======================
  // Start RC522 SPI
  // =======================
  SPI.begin(18, 19, 23, RFID_SS_PIN);
  rfid.PCD_Init();

  Serial.print("{\"system\":\"start\"");
  Serial.print(",\"leftIMU\":");
  Serial.print(leftIMUReady ? 1 : 0);
  Serial.print(",\"rightIMU\":");
  Serial.print(rightIMUReady ? 1 : 0);
  Serial.print(",\"rfid\":\"ready\"");
  Serial.println("}");
}

void loop()
{
  // =======================
  // Read IMUs
  // =======================
  IMUData leftHand = readIMU(LEFT_IMU_ADDR);
  IMUData rightHand = readIMU(RIGHT_IMU_ADDR);

  // =======================
  // Read FSRs
  // =======================
  int leftFSRValue = analogRead(LEFT_FSR_PIN);
  int rightFSRValue = analogRead(RIGHT_FSR_PIN);

  bool leftFootPressed = leftFSRValue > FSR_THRESHOLD;
  bool rightFootPressed = rightFSRValue > FSR_THRESHOLD;

  // =======================
  // Read RFID
  // =======================
  String currentUID = readRFID();
  bool cardDetected = currentUID.length() > 0;

  // =======================
  // JSON output
  // =======================
  Serial.print("{");

  printIMUJson("leftHand", leftHand);
  Serial.print(",");
  printIMUJson("rightHand", rightHand);

  Serial.print(",\"leftFoot\":{");
  Serial.print("\"value\":");
  Serial.print(leftFSRValue);
  Serial.print(",\"pressed\":");
  Serial.print(leftFootPressed ? 1 : 0);
  Serial.print("}");

  Serial.print(",\"rightFoot\":{");
  Serial.print("\"value\":");
  Serial.print(rightFSRValue);
  Serial.print(",\"pressed\":");
  Serial.print(rightFootPressed ? 1 : 0);
  Serial.print("}");

  Serial.print(",\"rfid\":{");
  Serial.print("\"detected\":");
  Serial.print(cardDetected ? 1 : 0);

  Serial.print(",\"uid\":\"");
  Serial.print(cardDetected ? currentUID : "");
  Serial.print("\"");

  Serial.print(",\"lastUID\":\"");
  Serial.print(lastUID);
  Serial.print("\"");

  Serial.print("}");

  Serial.println("}");

  delay(20);
}