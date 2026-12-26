#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// ========================================
// MPU6500 - ESP32 INTERFACE TEST
// ========================================

#define SDA_PIN 13
#define SCL_PIN 14

#define MPU_ADDRESS 0x68

// MPU6500 REGISTERS
#define WHO_AM_I       0x75
#define PWR_MGMT_1     0x6B
#define CONFIG_REG     0x1A
#define GYRO_CONFIG    0x1B
#define ACCEL_CONFIG   0x1C
#define ACCEL_XOUT_H   0x3B

// SCALING
#define ACCEL_SCALE 16384.0f
#define GYRO_SCALE  131.0f

// DISPLAY INTERVAL
#define PRINT_INTERVAL 2000

// GYRO BIAS
float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

// YAW
float yawAngle = 0;

// TIMING
unsigned long previousTime = 0;
unsigned long previousPrintTime = 0;

// ========================================
// I2C REGISTER WRITE
// ========================================

void writeRegister(byte reg, byte value)
{
    Wire.beginTransmission(MPU_ADDRESS);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

// ========================================
// I2C REGISTER READ
// ========================================

byte readRegister(byte reg)
{
    Wire.beginTransmission(MPU_ADDRESS);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0)
        return 0xFF;

    if (Wire.requestFrom(MPU_ADDRESS, (uint8_t)1) != 1)
        return 0xFF;

    return Wire.read();
}

// ========================================
// READ 16-BIT VALUE
// ========================================

int16_t read16Bit()
{
    int16_t value = (int16_t)Wire.read() << 8;
    value |= Wire.read();

    return value;
}

// ========================================
// MPU6500 INITIALIZATION
// ========================================

bool initializeMPU6500()
{
    byte deviceID = readRegister(WHO_AM_I);

    Serial.print("WHO_AM_I: 0x");
    Serial.println(deviceID, HEX);

    if (deviceID != 0x70)
        return false;

    writeRegister(PWR_MGMT_1, 0x01);
    delay(100);

    writeRegister(CONFIG_REG, 0x03);
    writeRegister(GYRO_CONFIG, 0x00);
    writeRegister(ACCEL_CONFIG, 0x00);

    delay(100);

    return true;
}

// ========================================
// GYROSCOPE CALIBRATION
// ========================================

void calibrateGyroscope()
{
    const int samples = 1000;

    long sumX = 0;
    long sumY = 0;
    long sumZ = 0;

    int validSamples = 0;

    Serial.println();
    Serial.println("GYROSCOPE CALIBRATION");
    Serial.println("KEEP SENSOR COMPLETELY STILL");

    for (int i = 0; i < samples; i++)
    {
        Wire.beginTransmission(MPU_ADDRESS);
        Wire.write(0x43);

        if (Wire.endTransmission(false) != 0 ||
            Wire.requestFrom(MPU_ADDRESS, (uint8_t)6) != 6)
        {
            delay(5);
            continue;
        }

        sumX += read16Bit();
        sumY += read16Bit();
        sumZ += read16Bit();

        validSamples++;

        delay(3);
    }

    if (validSamples == 0)
    {
        Serial.println("CALIBRATION FAILED!");
        return;
    }

    gyroBiasX = (float)sumX / validSamples / GYRO_SCALE;
    gyroBiasY = (float)sumY / validSamples / GYRO_SCALE;
    gyroBiasZ = (float)sumZ / validSamples / GYRO_SCALE;

    Serial.println();
    Serial.println("CALIBRATION COMPLETE");

    Serial.print("GYRO BIAS X: ");
    Serial.println(gyroBiasX, 4);

    Serial.print("GYRO BIAS Y: ");
    Serial.println(gyroBiasY, 4);

    Serial.print("GYRO BIAS Z: ");
    Serial.println(gyroBiasZ, 4);
}

// ========================================
// SETUP
// ========================================

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println("AUTONOMOUS MOBILE SENTINEL");
    Serial.println("MPU6500 SENSOR TEST");
    Serial.println("================================");

    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);

    delay(200);

    if (!initializeMPU6500())
    {
        Serial.println("MPU6500 INITIALIZATION FAILED!");

        while (true)
            delay(1000);
    }

    Serial.println("MPU6500 CONNECTED SUCCESSFULLY!");

    calibrateGyroscope();

    yawAngle = 0;

    Serial.println();
    Serial.println("SENSOR TEST STARTED");
    Serial.println("SERIAL UPDATE: 2 SECONDS");

    previousTime = micros();
    previousPrintTime = millis();
}

// ========================================
// MAIN LOOP
// ========================================

void loop()
{
    Wire.beginTransmission(MPU_ADDRESS);
    Wire.write(ACCEL_XOUT_H);

    if (Wire.endTransmission(false) != 0)
        return;

    if (Wire.requestFrom(MPU_ADDRESS, (uint8_t)14) != 14)
        return;

    int16_t rawAX = read16Bit();
    int16_t rawAY = read16Bit();
    int16_t rawAZ = read16Bit();

    int16_t rawTemp = read16Bit();

    int16_t rawGX = read16Bit();
    int16_t rawGY = read16Bit();
    int16_t rawGZ = read16Bit();

    // ACCELEROMETER
    float accX = rawAX / ACCEL_SCALE;
    float accY = rawAY / ACCEL_SCALE;
    float accZ = rawAZ / ACCEL_SCALE;

    // GYROSCOPE
    float gyroX = rawGX / GYRO_SCALE - gyroBiasX;
    float gyroY = rawGY / GYRO_SCALE - gyroBiasY;
    float gyroZ = rawGZ / GYRO_SCALE - gyroBiasZ;

    // TEMPERATURE
    float temperature = rawTemp / 333.87f + 21.0f;

    // TIME
    unsigned long currentTime = micros();

    float dt = (currentTime - previousTime) / 1000000.0f;
    previousTime = currentTime;

    // YAW INTEGRATION
    if (dt > 0 && dt < 0.1f)
    {
        yawAngle += gyroZ * dt;
    }

    // ROLL AND PITCH
    float roll = atan2(accY, accZ) * 180.0f / PI;

    float pitch = atan2(
        -accX,
        sqrt(accY * accY + accZ * accZ)
    ) * 180.0f / PI;

    // ====================================
    // SERIAL OUTPUT EVERY 2 SECONDS
    // ====================================

    if (millis() - previousPrintTime >= PRINT_INTERVAL)
    {
        previousPrintTime = millis();

        Serial.println();
        Serial.println("------------------------------");

        Serial.println("ACCELEROMETER (g)");

        Serial.print("X: ");
        Serial.print(accX, 3);

        Serial.print(" | Y: ");
        Serial.print(accY, 3);

        Serial.print(" | Z: ");
        Serial.println(accZ, 3);

        Serial.println();

        Serial.println("GYROSCOPE (deg/s)");

        Serial.print("X: ");
        Serial.print(gyroX, 2);

        Serial.print(" | Y: ");
        Serial.print(gyroY, 2);

        Serial.print(" | Z: ");
        Serial.println(gyroZ, 2);

        Serial.println();

        Serial.println("ORIENTATION");

        Serial.print("ROLL: ");
        Serial.print(roll, 2);

        Serial.print(" | PITCH: ");
        Serial.println(pitch, 2);

        Serial.print("ESTIMATED YAW: ");
        Serial.print(yawAngle, 2);
        Serial.println(" degrees");

        Serial.print("TEMPERATURE: ");
        Serial.print(temperature, 2);
        Serial.println(" C");

        Serial.println("------------------------------");
    }
}