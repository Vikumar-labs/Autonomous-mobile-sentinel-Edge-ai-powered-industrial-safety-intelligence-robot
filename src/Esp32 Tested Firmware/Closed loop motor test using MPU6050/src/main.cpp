#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// ==================================================
// AUTONOMOUS MOBILE SENTINEL
// CLOSED-LOOP MOTOR CONTROL
// ESP32 + MPU6500
// ==================================================

// MOTOR GPIO
#define EN_L       27
#define EN_R       26

#define L_RPWM     25
#define L_LPWM     16

#define R_RPWM     32
#define R_LPWM     33

// RELAY GPIO
#define MOTOR_POWER_ENABLE 23

// PWM CHANNELS
#define CH_LF      0
#define CH_LR      1
#define CH_RF      2
#define CH_RR      3

#define PWM_FREQ       1000
#define PWM_RESOLUTION 10

#define MOTOR_PWM      200

// MPU6500
#define SDA_PIN       13
#define SCL_PIN       14

#define MPU_ADDRESS   0x68

#define WHO_AM_I      0x75
#define PWR_MGMT_1    0x6B
#define CONFIG_REG    0x1A
#define GYRO_CONFIG   0x1B
#define ACCEL_CONFIG  0x1C
#define ACCEL_XOUT_H  0x3B

// SENSOR SCALING
#define GYRO_SCALE    131.0f
#define ACCEL_SCALE   16384.0f

// ==================================================
// MOVEMENT PARAMETERS
// ==================================================

#define FORWARD_TIME          5000UL

// Both directions are executed in sequence.
// MPU6500 sign measured on this robot:
// Anticlockwise motor command produces negative gyro yaw.
// Clockwise motor command produces positive gyro yaw.
#define ANTICLOCKWISE_TARGET -180.0f
#define CLOCKWISE_TARGET      180.0f

// Acceptable settled angle: 170..190 degrees (180 +/- 10).
#define TURN_TOLERANCE        10.0f

#define LEVEL_TOLERANCE       10.0f

// No time-based turn timeout: continue until the target angle is reached.

// ==================================================
// VARIABLES
// ==================================================

float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

float yawAngle = 0;
float initialYawReference = 0;

float roll = 0;
float pitch = 0;

unsigned long previousTime = 0;

// ==================================================
// MOTOR STOP
// ==================================================

void stopMotors()
{
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);
}

// ==================================================
// I2C REGISTER WRITE
// ==================================================

void writeRegister(byte reg, byte value)
{
    Wire.beginTransmission(MPU_ADDRESS);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

// ==================================================
// I2C REGISTER READ
// ==================================================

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

// ==================================================
// READ 16-BIT DATA
// ==================================================

int16_t read16Bit()
{
    int16_t value = (int16_t)Wire.read() << 8;
    value |= Wire.read();

    return value;
}

// ==================================================
// MPU6500 INITIALIZATION
// ==================================================

bool initializeMPU()
{
    byte deviceID = readRegister(WHO_AM_I);

    Serial.print("MPU6500 ID: 0x");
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

// ==================================================
// READ IMU
// ==================================================

bool readIMU(
    float &gx,
    float &gy,
    float &gz,
    float &ax,
    float &ay,
    float &az
)
{
    Wire.beginTransmission(MPU_ADDRESS);
    Wire.write(ACCEL_XOUT_H);

    if (Wire.endTransmission(false) != 0)
        return false;

    if (Wire.requestFrom(MPU_ADDRESS, (uint8_t)14) != 14)
        return false;

    int16_t rawAX = read16Bit();
    int16_t rawAY = read16Bit();
    int16_t rawAZ = read16Bit();

    int16_t rawTemp = read16Bit();

    int16_t rawGX = read16Bit();
    int16_t rawGY = read16Bit();
    int16_t rawGZ = read16Bit();

    ax = rawAX / ACCEL_SCALE;
    ay = rawAY / ACCEL_SCALE;
    az = rawAZ / ACCEL_SCALE;

    gx = rawGX / GYRO_SCALE - gyroBiasX;
    gy = rawGY / GYRO_SCALE - gyroBiasY;
    gz = rawGZ / GYRO_SCALE - gyroBiasZ;

    roll = atan2(ay, az) * 180.0f / PI;

    pitch = atan2(
        -ax,
        sqrt(ay * ay + az * az)
    ) * 180.0f / PI;

    return true;
}

// ==================================================
// GYROSCOPE CALIBRATION
// ==================================================

bool calibrateGyro()
{
    const int samples = 1000;

    long sumX = 0;
    long sumY = 0;
    long sumZ = 0;

    int validSamples = 0;

    Serial.println();
    Serial.println("================================");
    Serial.println("GYROSCOPE CALIBRATION");
    Serial.println("KEEP ROBOT COMPLETELY STILL");
    Serial.println("================================");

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

    if (validSamples < 900)
    {
        Serial.println("GYRO CALIBRATION FAILED");
        return false;
    }

    gyroBiasX = (float)sumX / validSamples / GYRO_SCALE;
    gyroBiasY = (float)sumY / validSamples / GYRO_SCALE;
    gyroBiasZ = (float)sumZ / validSamples / GYRO_SCALE;

    Serial.println("CALIBRATION COMPLETE");

    Serial.print("BIAS X: ");
    Serial.println(gyroBiasX, 4);

    Serial.print("BIAS Y: ");
    Serial.println(gyroBiasY, 4);

    Serial.print("BIAS Z: ");
    Serial.println(gyroBiasZ, 4);

    return true;
}

// ==================================================
// UPDATE YAW
// ==================================================

bool updateYaw()
{
    float gx, gy, gz;
    float ax, ay, az;

    if (!readIMU(gx, gy, gz, ax, ay, az))
        return false;

    unsigned long currentTime = micros();

    float dt = (currentTime - previousTime) / 1000000.0f;

    previousTime = currentTime;

    if (dt <= 0 || dt > 0.05f)
        return false;

    yawAngle += gz * dt;

    return true;
}

// ==================================================
// INITIAL ORIENTATION REFERENCE
// ==================================================

bool establishInitialReference()
{
    float gx, gy, gz;
    float ax, ay, az;

    float rollSum = 0;
    float pitchSum = 0;

    const int samples = 50;

    Serial.println();
    Serial.println("INITIAL ORIENTATION CHECK");

    for (int i = 0; i < samples; i++)
    {
        if (!readIMU(gx, gy, gz, ax, ay, az))
            return false;

        rollSum += roll;
        pitchSum += pitch;

        delay(10);
    }

    roll = rollSum / samples;
    pitch = pitchSum / samples;

    Serial.print("ROLL: ");
    Serial.println(roll, 2);

    Serial.print("PITCH: ");
    Serial.println(pitch, 2);

    if (fabs(roll) > LEVEL_TOLERANCE ||
        fabs(pitch) > LEVEL_TOLERANCE)
    {
        Serial.println("LEVEL CHECK FAILED");
        return false;
    }

    yawAngle = 0;
    initialYawReference = 0;

    Serial.println("RELATIVE YAW REFERENCE: 0 DEG (NOT A COMPASS HEADING)");

    previousTime = micros();

    return true;
}

// ==================================================
// FORWARD MOVEMENT
// ==================================================

void moveForward(int pwm)
{
    stopMotors();

    ledcWrite(CH_LR, pwm);  // GPIO25
    ledcWrite(CH_RR, pwm);  // GPIO33
}

// ==================================================
// ANTICLOCKWISE TURN
// LEFT REVERSE + RIGHT FORWARD
// MPU6500 yaw is negative for this direction
// ==================================================

void turnLeft(int pwm)
{
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_LF, pwm);  // GPIO16: left reverse
    ledcWrite(CH_RR, pwm);  // GPIO33: right forward
}

// ==================================================
// CLOCKWISE TURN
// LEFT FORWARD + RIGHT REVERSE
// MPU6500 yaw is positive for this direction
// ==================================================

void turnRight(int pwm)
{
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_RR, 0);
    ledcWrite(CH_LR, pwm);  // GPIO25: left forward
    ledcWrite(CH_RF, pwm);  // GPIO32: right reverse
}

// ==================================================
// CLOSED-LOOP BIDIRECTIONAL TURN
// ==================================================

bool turnByAngle(float targetAngle)
{
    Serial.println();
    Serial.println("CLOSED-LOOP SIGNED TURN STARTED - FIXED PWM 200, NO TIMEOUT");

    // targetAngle is the actual signed MPU6500 target:
    // Anticlockwise = -180 degrees
    // Clockwise     = +180 degrees
    const float targetSign = (targetAngle >= 0.0f) ? 1.0f : -1.0f;
    const float targetMagnitude = fabsf(targetAngle);

    float signedTurn = 0.0f;
    float progress = 0.0f;
    float remaining = targetMagnitude;
    int activePWM = -1;

    const unsigned long startTime = millis();
    unsigned long lastPrint = 0;

    // Ignore brief startup gyro transients. A persistent wrong-way
    // movement after this grace period is treated as a wiring/motor fault.
    const unsigned long DIRECTION_GRACE_MS = 1200;
    unsigned long wrongDirectionSince = 0;

    previousTime = micros();

    // Initial direction-specific motor command.
    // The anticlockwise motor command is left reverse + right forward.
    // The clockwise motor command is left forward + right reverse.
    if (targetSign < 0.0f)
        turnLeft(MOTOR_PWM);
    else
        turnRight(MOTOR_PWM);
    activePWM = MOTOR_PWM;

    while (true)
    {
        if (!updateYaw())
        {
            stopMotors();
            Serial.println("IMU READ/TIMING ERROR - TURN ABORTED");
            return false;
        }

        // Actual signed change since this turn's reference.
        signedTurn = yawAngle - initialYawReference;

        // Convert signed yaw into positive progress toward this target.
        // For target -180: yaw -20 becomes progress +20.
        // For target +180: yaw +20 becomes progress +20.
        progress = signedTurn * targetSign;
        remaining = targetMagnitude - progress;

        // Detect sustained rotation away from the requested target.
        if (progress < -10.0f && millis() - startTime > DIRECTION_GRACE_MS)
        {
            if (wrongDirectionSince == 0)
                wrongDirectionSince = millis();

            if (millis() - wrongDirectionSince >= 500)
            {
                stopMotors();
                Serial.println("WRONG PHYSICAL TURN DIRECTION");
                Serial.print("SIGNED YAW CHANGE: ");
                Serial.println(signedTurn, 2);
                Serial.println("CHECK MOTOR POLARITY AND MPU6500 ORIENTATION");
                return false;
            }
        }
        else
        {
            wrongDirectionSince = 0;
        }

        // Enter the acceptable target band at 170 degrees (180 +/- 10),
        // stop, allow the chassis to settle, and verify the final angle.
        if (progress >= targetMagnitude - TURN_TOLERANCE)
        {
            stopMotors();

            const unsigned long settleStart = millis();
            while (millis() - settleStart < 300)
            {
                if (!updateYaw())
                {
                    Serial.println("IMU ERROR DURING SETTLE CHECK");
                    return false;
                }
                delay(2);
            }

            signedTurn = yawAngle - initialYawReference;
            progress = signedTurn * targetSign;

            Serial.println();
            Serial.print("FINAL SIGNED YAW CHANGE: ");
            Serial.println(signedTurn, 2);

            Serial.print("FINAL TURN PROGRESS: ");
            Serial.println(progress, 2);

            if (progress >= targetMagnitude - TURN_TOLERANCE &&
                progress <= targetMagnitude + TURN_TOLERANCE)
            {
                Serial.println("TURN COMPLETED: WITHIN +/-10 DEGREE TOLERANCE");
                return true;
            }

            Serial.println("TURN STOPPED, BUT FINAL ANGLE IS OUTSIDE +/-10 DEGREE TOLERANCE");
            Serial.println("CHECK OVERSHOOT, MOTOR SPEED, AND MECHANICAL BRAKING");
            return false;
        }

        // Fixed PWM throughout the entire turn. There is deliberately
        // no elapsed-time timeout; the turn continues until 180 degrees
        // is measured or a sensor/direction safety fault occurs.
        const int pwm = MOTOR_PWM;
        if (pwm != activePWM)
        {
            if (targetSign < 0.0f)
                turnLeft(pwm);   // target -180: anticlockwise
            else
                turnRight(pwm);  // target +180: clockwise

            activePWM = pwm;
        }

        if (millis() - lastPrint >= 250)
        {
            lastPrint = millis();

            Serial.print("YAW: ");
            Serial.print(yawAngle, 2);
            Serial.print(" | SIGNED TURN: ");
            Serial.print(signedTurn, 2);
            Serial.print(" | TARGET: ");
            Serial.print(targetAngle, 2);
            Serial.print(" | PROGRESS: ");
            Serial.print(progress, 2);
            Serial.print(" | REMAINING: ");
            Serial.print(remaining, 2);
            Serial.print(" | PWM: ");
            Serial.println(activePWM);
        }

        delay(2);
    }
}

// ==================================================
// MOTOR STOP - KEEP RELAY HIGH
// ==================================================

void stopMovementKeepRelay()
{
    stopMotors();

    digitalWrite(EN_L, LOW);
    digitalWrite(EN_R, LOW);

    // IMPORTANT:
    // DO NOT SET GPIO23 LOW.
    // RELAY REMAINS HIGH UNTIL ESP32 RESET/POWER OFF.

    Serial.println("MOTORS STOPPED");
    Serial.println("GPIO23 REMAINS HIGH");
}

// ==================================================
// SETUP
// ==================================================

void setup()
{
    Serial.begin(115200);

    // MOTOR AND RELAY INITIALIZATION

    pinMode(EN_L, OUTPUT);
    pinMode(EN_R, OUTPUT);
    pinMode(MOTOR_POWER_ENABLE, OUTPUT);

    digitalWrite(MOTOR_POWER_ENABLE, LOW);
    digitalWrite(EN_L, LOW);
    digitalWrite(EN_R, LOW);

    // ESP32 ARDUINO CORE 2.x PWM API

    ledcSetup(CH_LF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_LR, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RR, PWM_FREQ, PWM_RESOLUTION);

    ledcAttachPin(L_LPWM, CH_LF);
    ledcAttachPin(L_RPWM, CH_LR);
    ledcAttachPin(R_RPWM, CH_RF);
    ledcAttachPin(R_LPWM, CH_RR);

    stopMotors();

    // MPU6500 I2C

    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);

    delay(500);

    Serial.println();
    Serial.println("================================");
    Serial.println("AUTONOMOUS MOBILE SENTINEL");
    Serial.println("CLOSED-LOOP MOTOR CONTROL");
    Serial.println("================================");

    // --------------------------------------
    // --------------------------------------------------
    // MPU6500 INITIALIZATION BEFORE MOTOR POWER
    // --------------------------------------------------

    Serial.println("GPIO23 LOW - MOTOR POWER RELAY DISABLED");
    Serial.println("INITIALIZING MPU6500 WITH MOTOR POWER OFF");

    if (!initializeMPU())
    {
        Serial.println("MPU6500 INITIALIZATION FAILED");
        stopMovementKeepRelay();
        while (true)
            delay(1000);
    }

    // --------------------------------------------------
    // GYROSCOPE CALIBRATION
    // --------------------------------------------------

    if (!calibrateGyro())
    {
        Serial.println("GYRO CALIBRATION FAILED");
        stopMovementKeepRelay();
        while (true)
            delay(1000);
    }

    delay(500);

    // --------------------------------------------------
    // INITIAL ORIENTATION CHECK
    // --------------------------------------------------

    if (!establishInitialReference())
    {
        Serial.println("INITIAL ORIENTATION CHECK FAILED");
        stopMovementKeepRelay();
        while (true)
            delay(1000);
    }

    Serial.println("MPU6500 READY");
    Serial.println("WAITING 5 SECONDS BEFORE MOTOR POWER");
    delay(5000);

    // Activate the motor power relay only after IMU setup succeeds.
    digitalWrite(MOTOR_POWER_ENABLE, HIGH);
    Serial.println("GPIO23 HIGH - RELAY ACTIVATED");
    delay(500);

    // --------------------------------------
    // MOTOR DRIVER ENABLE
    // --------------------------------------

    digitalWrite(EN_L, HIGH);
    digitalWrite(EN_R, HIGH);

    Serial.println("MOTOR DRIVERS ENABLED");

    // --------------------------------------
    // FORWARD MOVEMENT - 5 SECONDS
    // --------------------------------------

    Serial.println();
    Serial.println("MOVING FORWARD FOR 5 SECONDS");

    moveForward(MOTOR_PWM);

    unsigned long forwardStart = millis();

    while (millis() - forwardStart < FORWARD_TIME)
    {
        delay(1);
    }

    stopMotors();

    Serial.println("FORWARD MOVEMENT COMPLETED");

    delay(1000);

    // --------------------------------------------------
    // TURN 1: ANTICLOCKWISE 180 DEGREES
    // --------------------------------------------------

    yawAngle = 0.0f;
    initialYawReference = 0.0f;
    previousTime = micros();

    Serial.println();
    Serial.println("========== ANTICLOCKWISE TURN: TARGET -180 DEG ==========");

    bool anticlockwiseSuccess = turnByAngle(ANTICLOCKWISE_TARGET);

    stopMotors();

    if (!anticlockwiseSuccess)
    {
        Serial.println("ANTICLOCKWISE TURN FAILED - CLOCKWISE TEST SKIPPED");
        stopMovementKeepRelay();
        return;
    }

    Serial.println("ANTICLOCKWISE TURN PASSED");
    delay(1500);

    // --------------------------------------------------
    // TURN 2: CLOCKWISE 180 DEGREES
    // The current yaw becomes the new reference so this
    // second turn is measured independently of turn 1.
    // --------------------------------------------------

    initialYawReference = yawAngle;
    previousTime = micros();

    Serial.println();
    Serial.println("========== CLOCKWISE TURN: TARGET +180 DEG ==========");

    bool clockwiseSuccess = turnByAngle(CLOCKWISE_TARGET);

    stopMotors();

    if (clockwiseSuccess)
        Serial.println("CLOCKWISE TURN PASSED");
    else
        Serial.println("CLOCKWISE TURN FAILED");

    if (anticlockwiseSuccess && clockwiseSuccess)
        Serial.println("BOTH TURN DIRECTIONS COMPLETED SUCCESSFULLY");
    else
        Serial.println("MOVEMENT SEQUENCE FAILED - CHECK SERIAL LOG");

    stopMovementKeepRelay();
}

// ==================================================
// LOOP
// ==================================================

void loop()
{
    stopMotors();

    // GPIO23 remains HIGH.
    // It changes LOW only on reset/power-off,
    // or during a new boot before the 5-second delay.

    delay(100);
}