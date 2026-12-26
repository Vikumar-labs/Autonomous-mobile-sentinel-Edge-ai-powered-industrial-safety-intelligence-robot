#include <Arduino.h>

// =====================================================
// MOTOR DRIVER PINS
// =====================================================

#define EN_L 27
#define EN_R 26

#define L_RPWM 25
#define L_LPWM 16

#define R_RPWM 32
#define R_LPWM 33

// =====================================================
// ULTRASONIC PINS
// =====================================================

#define FRONT_TRIG 4
#define FRONT_ECHO 5

#define LEFT_TRIG 18
#define LEFT_ECHO 19

#define RIGHT_TRIG 21
#define RIGHT_ECHO 22

#define REAR_TRIG 23
#define REAR_ECHO 13

// =====================================================
// PWM CONFIGURATION
// =====================================================

#define CH_LF 0
#define CH_LR 1
#define CH_RF 2
#define CH_RR 3

#define PWM_FREQ 1000
#define PWM_RESOLUTION 10
#define PWM_MAX 1023

// =====================================================
// WATCHDOG
// =====================================================

const unsigned long WATCHDOG_TIMEOUT = 500;

unsigned long lastCommunicationTime = 0;
unsigned long lastSensorTime = 0;

bool motorsActive = false;

String cmd;

// =====================================================
// ULTRASONIC FUNCTION
// =====================================================

float readDistance(int trigPin, int echoPin)
{
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    long duration = pulseIn(
        echoPin,
        HIGH,
        30000
    );

    if (duration == 0)
    {
        return -1;
    }

    return duration * 0.0343 / 2.0;
}

// =====================================================
// MOTOR FUNCTIONS
// =====================================================

void stopMotors()
{
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);

    motorsActive = false;
}

void moveForward(int pwm)
{
    pwm = constrain(pwm, 0, PWM_MAX);

    stopMotors();

    ledcWrite(CH_LR, pwm);
    ledcWrite(CH_RF, pwm);

    motorsActive = true;
}

void moveReverse(int pwm)
{
    pwm = constrain(pwm, 0, PWM_MAX);

    stopMotors();

    ledcWrite(CH_LF, pwm);
    ledcWrite(CH_RR, pwm);

    motorsActive = true;
}

void turnLeft(int pwm)
{
    pwm = constrain(pwm, 0, PWM_MAX);

    stopMotors();

    ledcWrite(CH_LR, pwm);
    ledcWrite(CH_RR, pwm);

    motorsActive = true;
}

void turnRight(int pwm)
{
    pwm = constrain(pwm, 0, PWM_MAX);

    stopMotors();

    ledcWrite(CH_LF, pwm);
    ledcWrite(CH_RF, pwm);

    motorsActive = true;
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);
    Serial.setTimeout(50);

    // Enable Pins

    pinMode(EN_L, OUTPUT);
    pinMode(EN_R, OUTPUT);

    digitalWrite(EN_L, HIGH);
    digitalWrite(EN_R, HIGH);

    // PWM Setup

    ledcSetup(CH_LF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_LR, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RR, PWM_FREQ, PWM_RESOLUTION);

    ledcAttachPin(L_RPWM, CH_LF);
    ledcAttachPin(L_LPWM, CH_LR);

    ledcAttachPin(R_RPWM, CH_RF);
    ledcAttachPin(R_LPWM, CH_RR);

    // Ultrasonic Pins

    pinMode(FRONT_TRIG, OUTPUT);
    pinMode(FRONT_ECHO, INPUT);

    pinMode(LEFT_TRIG, OUTPUT);
    pinMode(LEFT_ECHO, INPUT);

    pinMode(RIGHT_TRIG, OUTPUT);
    pinMode(RIGHT_ECHO, INPUT);

    pinMode(REAR_TRIG, OUTPUT);
    pinMode(REAR_ECHO, INPUT);

    stopMotors();

    lastCommunicationTime = millis();

    Serial.println("READY");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    // ===============================================
    // RECEIVE MOTOR COMMANDS
    // ===============================================

    if (Serial.available() > 0)
    {
        cmd = Serial.readStringUntil('\n');

        cmd.trim();

        if (cmd == "HB")
        {
            lastCommunicationTime = millis();
        }

        else if (cmd == "PING")
        {
            lastCommunicationTime = millis();

            Serial.println("PONG");
        }

        else if (cmd.startsWith("FWD "))
        {
            int pwm = cmd.substring(4).toInt();

            moveForward(pwm);

            lastCommunicationTime = millis();

            Serial.print("OK FWD ");
            Serial.println(pwm);
        }

        else if (cmd.startsWith("REV "))
        {
            int pwm = cmd.substring(4).toInt();

            moveReverse(pwm);

            lastCommunicationTime = millis();

            Serial.print("OK REV ");
            Serial.println(pwm);
        }

        else if (cmd.startsWith("LEFT "))
        {
            int pwm = cmd.substring(5).toInt();

            turnLeft(pwm);

            lastCommunicationTime = millis();

            Serial.print("OK LEFT ");
            Serial.println(pwm);
        }

        else if (cmd.startsWith("RIGHT "))
        {
            int pwm = cmd.substring(6).toInt();

            turnRight(pwm);

            lastCommunicationTime = millis();

            Serial.print("OK RIGHT ");
            Serial.println(pwm);
        }

        else if (cmd == "STOP")
        {
            stopMotors();

            lastCommunicationTime = millis();

            Serial.println("OK STOP");
        }
    }

    // ===============================================
    // SEND SENSOR DATA EVERY 200 ms
    // ===============================================

    if (millis() - lastSensorTime >= 200)
    {
        lastSensorTime = millis();

        float front =
            readDistance(FRONT_TRIG, FRONT_ECHO);

        float left =
            readDistance(LEFT_TRIG, LEFT_ECHO);

        float right =
            readDistance(RIGHT_TRIG, RIGHT_ECHO);

        float rear =
            readDistance(REAR_TRIG, REAR_ECHO);

        Serial.print("FRONT:");
        Serial.println(front);

        Serial.print("LEFT:");
        Serial.println(left);

        Serial.print("RIGHT:");
        Serial.println(right);

        Serial.print("REAR:");
        Serial.println(rear);
    }

    // ===============================================
    // WATCHDOG
    // ===============================================

    if (motorsActive)
    {
        if (
            millis() - lastCommunicationTime >
            WATCHDOG_TIMEOUT
        )
        {
            stopMotors();

            Serial.println(
                "WATCHDOG STOP"
            );
        }
    }
}