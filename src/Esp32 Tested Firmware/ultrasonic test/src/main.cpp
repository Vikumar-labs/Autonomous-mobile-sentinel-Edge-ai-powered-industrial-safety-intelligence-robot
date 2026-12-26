#include <Arduino.h>

// =====================================================
// AUTONOMOUS MOBILE SENTINEL
// FOUR ULTRASONIC SENSOR TEST
// =====================================================

// FRONT LEFT
#define FL_TRIG 18
#define FL_ECHO 34

// FRONT RIGHT
#define FR_TRIG 19
#define FR_ECHO 35

// REAR LEFT
#define RL_TRIG 21
#define RL_ECHO 36

// REAR RIGHT
#define RR_TRIG 22
#define RR_ECHO 39

// =====================================================
// CONFIGURATION
// =====================================================

#define SERIAL_BAUD 115200

#define ECHO_TIMEOUT 25000UL
#define SENSOR_INTERVAL 60

// =====================================================
// SENSOR READING FUNCTION
// =====================================================

float readDistance(int trigPin, int echoPin)
{
    digitalWrite(trigPin, LOW);
    delayMicroseconds(3);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    unsigned long duration =
        pulseIn(echoPin, HIGH, ECHO_TIMEOUT);

    if (duration == 0)
    {
        return -1.0;
    }

    float distance =
        (duration * 0.0343) / 2.0;

    return distance;
}

// =====================================================
// DISPLAY SENSOR READING
// =====================================================

void printDistance(const char *name, float distance)
{
    Serial.print(name);
    Serial.print(" : ");

    if (distance < 0)
    {
        Serial.println("NO ECHO / INVALID");
    }
    else
    {
        Serial.print(distance, 1);
        Serial.println(" cm");
    }
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(SERIAL_BAUD);

    delay(1000);

    // Configure TRIG pins
    pinMode(FL_TRIG, OUTPUT);
    pinMode(FR_TRIG, OUTPUT);
    pinMode(RL_TRIG, OUTPUT);
    pinMode(RR_TRIG, OUTPUT);

    // Configure ECHO pins
    pinMode(FL_ECHO, INPUT);
    pinMode(FR_ECHO, INPUT);
    pinMode(RL_ECHO, INPUT);
    pinMode(RR_ECHO, INPUT);

    // Ensure all triggers are LOW
    digitalWrite(FL_TRIG, LOW);
    digitalWrite(FR_TRIG, LOW);
    digitalWrite(RL_TRIG, LOW);
    digitalWrite(RR_TRIG, LOW);

    Serial.println();
    Serial.println("======================================");
    Serial.println(" AUTONOMOUS MOBILE SENTINEL");
    Serial.println(" FOUR SENSOR TEST");
    Serial.println("======================================");

    Serial.println("Front Left  : GPIO 18 / GPIO 34");
    Serial.println("Front Right : GPIO 19 / GPIO 35");
    Serial.println("Rear Left   : GPIO 21 / GPIO 36");
    Serial.println("Rear Right  : GPIO 22 / GPIO 39");

    Serial.println("Sensor initialization complete.");
    Serial.println("======================================");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
    // Read FRONT LEFT
    float frontLeft =
        readDistance(FL_TRIG, FL_ECHO);

    delay(SENSOR_INTERVAL);

    // Read FRONT RIGHT
    float frontRight =
        readDistance(FR_TRIG, FR_ECHO);

    delay(SENSOR_INTERVAL);

    // Read REAR LEFT
    float rearLeft =
        readDistance(RL_TRIG, RL_ECHO);

    delay(SENSOR_INTERVAL);

    // Read REAR RIGHT
    float rearRight =
        readDistance(RR_TRIG, RR_ECHO);

    // Display all measurements
    Serial.println();
    Serial.println("========== SENSOR READINGS ==========");

    printDistance("Front Left ", frontLeft);
    printDistance("Front Right", frontRight);
    printDistance("Rear Left  ", rearLeft);
    printDistance("Rear Right ", rearRight);

    Serial.println("=====================================");

    delay(100);
}
