
#include <Arduino.h>

// ========================================
// AUTONOMOUS MOBILE SENTINEL
// FORWARD + SKID-STEER ROTATION
// ========================================

// BTS7960 ENABLE PINS
#define EN_L 27
#define EN_R 26

// LEFT MOTOR
#define L_RPWM 25
#define L_LPWM 16

// RIGHT MOTOR
#define R_RPWM 32
#define R_LPWM 33

// MOTOR POWER RELAY
#define MOTOR_POWER_ENABLE 23

// PWM CONFIGURATION
#define PWM_FREQ 1000
#define PWM_RESOLUTION 10
#define MOTOR_PWM 200

// PWM CHANNELS
#define CH_LF 0
#define CH_LR 1
#define CH_RF 2
#define CH_RR 3

// ========================================
// MOVEMENT TIMINGS   
// ========================================

const unsigned long STARTUP_DELAY = 5000;
const unsigned long FORWARD_TIME = 5000;

// Initial calibration value only
const unsigned long TURN_TIME = 24100;

const unsigned long STOP_TIME = 500;

// ========================================
// ROBOT STATES
// ========================================

enum RobotState {
    STARTUP,
    FORWARD,
    SKID_STEER,
    STOPPED
};

RobotState currentState = STARTUP;

unsigned long stateStartTime = 0;

// ========================================
// STOP MOTORS
// ========================================

void stopMotors() {

    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);
}

// ========================================
// FORWARD MOVEMENT
// LEFT: GPIO 25
// RIGHT: GPIO 33
// ========================================

void moveForward() {

    stopMotors();

    // LEFT SIDE FORWARD
    ledcWrite(CH_LR, MOTOR_PWM);

    // RIGHT SIDE FORWARD
    ledcWrite(CH_RR, MOTOR_PWM);

    Serial.println("MOVEMENT: FORWARD");
    Serial.println("LEFT: GPIO 25");
    Serial.println("RIGHT: GPIO 33");
}

// ========================================
// SKID-STEER ROTATION
// LEFT: GPIO 16 - REVERSE
// RIGHT: GPIO 33 - FORWARD
// ========================================

void skidSteerTurn() {

    stopMotors();

    // LEFT SIDE REVERSE
    ledcWrite(CH_LF, MOTOR_PWM);

    // RIGHT SIDE CONTINUES FORWARD
    ledcWrite(CH_RR, MOTOR_PWM);

    Serial.println("MOVEMENT: SKID-STEER");
    Serial.println("LEFT: GPIO 16 - REVERSE");
    Serial.println("RIGHT: GPIO 33 - FORWARD");
}

// ========================================
// STATE TRANSITION
// ========================================

void changeState(RobotState newState) {

    currentState = newState;
    stateStartTime = millis();

    switch (currentState) {

        case FORWARD:

            moveForward();

            Serial.println("FORWARD: 5 SECONDS");

            break;

        case SKID_STEER:

            skidSteerTurn();

            Serial.println("SKID-STEER ROTATION");

            break;

        case STOPPED:

            stopMotors();

            Serial.println("MOTORS STOPPED");

            break;

        default:

            stopMotors();

            break;
    }
}

// ========================================
// SETUP
// ========================================

void setup() {

    Serial.begin(115200);

    // RELAY OFF DURING INITIALIZATION
    pinMode(MOTOR_POWER_ENABLE, OUTPUT);
    digitalWrite(MOTOR_POWER_ENABLE, LOW);

    // DRIVER ENABLE OFF
    pinMode(EN_L, OUTPUT);
    pinMode(EN_R, OUTPUT);

    digitalWrite(EN_L, LOW);
    digitalWrite(EN_R, LOW);

    // PWM CONFIGURATION
    ledcSetup(CH_LF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_LR, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RR, PWM_FREQ, PWM_RESOLUTION);

    // PWM ATTACHMENT
    ledcAttachPin(L_LPWM, CH_LF);
    ledcAttachPin(L_RPWM, CH_LR);

    ledcAttachPin(R_RPWM, CH_RF);
    ledcAttachPin(R_LPWM, CH_RR);

    stopMotors();

    Serial.println();
    Serial.println("====================================");
    Serial.println("AUTONOMOUS MOBILE SENTINEL");
    Serial.println("SKID-STEER ROTATION TEST");
    Serial.println("====================================");

    Serial.println("GPIO 23: LOW");
    Serial.println("MOTORS STOPPED");
    Serial.println("WAITING 5 SECONDS");

    stateStartTime = millis();
}

// ========================================
// MAIN LOOP
// ========================================

void loop() {

    unsigned long currentTime = millis();

    // STARTUP
    if (currentState == STARTUP) {

        if (currentTime - stateStartTime >= STARTUP_DELAY) {

            // ENABLE MOTOR POWER
            digitalWrite(MOTOR_POWER_ENABLE, HIGH);

            delay(100);

            // ENABLE BTS7960 DRIVERS
            digitalWrite(EN_L, HIGH);
            digitalWrite(EN_R, HIGH);

            Serial.println("GPIO 23: HIGH");
            Serial.println("MOTOR POWER ENABLED");

            changeState(FORWARD);
        }

        return;
    }

    // FORWARD FOR 5 SECONDS
    if (currentState == FORWARD) {

        if (currentTime - stateStartTime >= FORWARD_TIME) {

            stopMotors();

            changeState(SKID_STEER);
        }
    }

    // SKID-STEER ROTATION
    else if (currentState == SKID_STEER) {

        if (currentTime - stateStartTime >= TURN_TIME) {

            stopMotors();

            changeState(STOPPED);
        }
    }

    // SHORT STOP
    else if (currentState == STOPPED) {

        if (currentTime - stateStartTime >= STOP_TIME) {

            Serial.println("CYCLE COMPLETED");
            Serial.println("RESTARTING FORWARD MOVEMENT");

            changeState(FORWARD);
        }
    }
}
