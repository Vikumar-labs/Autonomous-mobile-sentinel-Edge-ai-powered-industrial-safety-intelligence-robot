#include <Arduino.h>

// =====================================================
// BTS7960 MOTOR DRIVER PINS
// =====================================================

#define EN_L       27
#define EN_R       26

#define L_RPWM     25
#define L_LPWM     16

#define R_RPWM     32
#define R_LPWM     33

// =====================================================
// ADDITIONAL GPIO
// =====================================================

#define GPIO_CONTROL 23

// =====================================================
// PWM CONFIGURATION
// =====================================================

#define PWM_FREQ       1000
#define PWM_RESOLUTION 10

#define PWM_MIN        50
#define PWM_MAX        1023

#define CH_LF          0
#define CH_LR          1
#define CH_RF          2
#define CH_RR          3

// =====================================================
// MOTOR CONTROL
// =====================================================

void stopMotors()
{
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);

    Serial.println("MOTORS STOPPED");
}

void setForwardPWM(int pwm)
{
    // Stop all channels before changing direction.
    ledcWrite(CH_LF, 0);
    ledcWrite(CH_LR, 0);
    ledcWrite(CH_RF, 0);
    ledcWrite(CH_RR, 0);

    // Existing forward mapping.
    ledcWrite(CH_LR, pwm);
    ledcWrite(CH_RF, pwm);

    Serial.print("FORWARD | PWM: ");
    Serial.print(pwm);

    Serial.print(" | Duty cycle: ");
    Serial.print((pwm * 100.0) / 1023.0, 1);

    Serial.println("%");
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);
    delay(1000);

    // -------------------------------------------------
    // GPIO 23 CONTROL
    // -------------------------------------------------

    pinMode(GPIO_CONTROL, OUTPUT);

    digitalWrite(GPIO_CONTROL, LOW);

    Serial.println("GPIO 23: LOW");
    Serial.println("Waiting 5 seconds...");

    delay(5000);

    digitalWrite(GPIO_CONTROL, HIGH);

    Serial.println("GPIO 23: HIGH");
    Serial.println("GPIO 23 will remain HIGH.");

    // -------------------------------------------------
    // MOTOR ENABLE PINS
    // -------------------------------------------------

    pinMode(EN_L, OUTPUT);
    pinMode(EN_R, OUTPUT);

    digitalWrite(EN_L, HIGH);
    digitalWrite(EN_R, HIGH);

    // -------------------------------------------------
    // PWM CONFIGURATION
    // -------------------------------------------------

    ledcSetup(CH_LF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_LR, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RF, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(CH_RR, PWM_FREQ, PWM_RESOLUTION);

    // Attach PWM channels.
    ledcAttachPin(L_RPWM, CH_LF);
    ledcAttachPin(L_LPWM, CH_LR);

    ledcAttachPin(R_RPWM, CH_RF);
    ledcAttachPin(R_LPWM, CH_RR);

    stopMotors();

    Serial.println();
    Serial.println("==================================");
    Serial.println(" ESP32 MOTOR PWM TEST");
    Serial.println("==================================");

    Serial.println("GPIO 23: PERMANENT HIGH");
    Serial.println("Enter PWM from 50 to 1023.");
    Serial.println("Enter 0 or STOP to stop motors.");

    Serial.println("Examples: 50, 100, 200, 400, 600");

    Serial.println("==================================");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
    if (Serial.available() > 0)
    {
        String command = Serial.readStringUntil('\n');

        command.trim();
        command.toUpperCase();

        if (command == "STOP" || command == "0")
        {
            stopMotors();
            return;
        }

        // Validate numeric input.
        bool validNumber = command.length() > 0;

        for (unsigned int i = 0; i < command.length(); i++)
        {
            if (!isDigit(command[i]))
            {
                validNumber = false;
                break;
            }
        }

        if (!validNumber)
        {
            Serial.println("Invalid input. Enter a PWM number or STOP.");
            return;
        }

        int pwm = command.toInt();

        if (pwm < PWM_MIN || pwm > PWM_MAX)
        {
            Serial.println("Invalid PWM. Use 50-1023, or enter 0 to stop.");
            return;
        }

        setForwardPWM(pwm);
    }
}