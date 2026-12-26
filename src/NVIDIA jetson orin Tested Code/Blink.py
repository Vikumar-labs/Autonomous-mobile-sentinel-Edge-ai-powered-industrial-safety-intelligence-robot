import Jetson.GPIO as GPIO
import time

PIN = 18   # example GPIO pin (BOARD numbering)

GPIO.setmode(GPIO.BOARD)
GPIO.setup(PIN, GPIO.OUT)

while True:
    GPIO.output(PIN, GPIO.HIGH)
    time.sleep(5)
    GPIO.output(PIN, GPIO.LOW)
    time.sleep(5)

