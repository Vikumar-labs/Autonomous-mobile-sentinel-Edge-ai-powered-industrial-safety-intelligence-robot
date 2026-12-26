#include <Arduino.h>

// BTS7960 pins
#define EN_L       27
#define EN_R       26

#define L_RPWM     25
#define L_LPWM     16

#define R_RPWM     32
#define R_LPWM     33

// GPIO 23
#define GPIO_CONTROL 23

// PWM configuration
#define PWM_FREQ       1000
#define PWM_RESOLUTION 10
#define PWM_VALUE      200

#define CH_LF  0
#define CH_LR  1
#define CH_RF  2
#define CH_RR  3

void setup()
{
    Serial.begin(115200);

    // GPIO 23 initially LOW
    pinMode(GPIO_CONTROL, OUTPUT);
    digitalWrite(GPIO_CONTROL, LOW);

    // Motor enable pins
    pinMode(EN_L, OUTPUT);
    pinMode(EN_R, OUTPUT);

    digitalWrite(EN_L, HIGH);
    digitalWrite(EN_R, HIGH);

    // Configure PWM
    ledcSetup(CH_LF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_LR, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RR, PWM_FREQ, PWM_RESOLUTION);

    ledcAttachPin(L_RPWM, CH_LF);
    ledcAttachPin(L_LPWM, CH_LR);
    ledcAttachPin(R_RPWM, CH_RF);
    ledcAttachPin(R_LPWM, CH_RR);

    // Stop all motors initially
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);

    // Wait 5 seconds
    delay(5000);

    // GPIO 23 HIGH
    digitalWrite(GPIO_CONTROL, HIGH);

    // All four motors forward at PWM 200
    ledcWrite(CH_LR, PWM_VALUE);
    ledcWrite(CH_RF, PWM_VALUE);

    Serial.println("GPIO 23 HIGH");
    Serial.println("ALL MOTORS FORWARD - PWM 200");
}

void loop()

{
    // Motors continue running
}
