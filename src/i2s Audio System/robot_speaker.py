import subprocess
import os
import tempfile

# =====================================
# AUTONOMOUS MOBILE SENTINEL - TTS
# =====================================

VOICE = "en+m1"

SPEED = 160       # Speech speed (words per minute)
VOLUME = 10       # Voice amplitude (0–200)
PITCH = 40        # Voice pitch (0–99)

OUTPUT_DEVICE = "plughw:1,0"

# Silence duration to reduce audio start/stop clicks
START_SILENCE = 0.3
END_SILENCE = 0.3

print("\n===================================")
print("   AUTONOMOUS MOBILE SENTINEL")
print("       TEXT TO SPEECH")
print("===================================")
print("Type anything and press ENTER.")
print("Type 'exit' to quit.\n")

while True:

    text = input("Enter text: ").strip()

    if text.lower() == "exit":
        print("Speech system stopped.")
        break

    if not text:
        continue

    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        wav_file = f.name

    stereo_file = wav_file + ".stereo.wav"

    try:
        # Generate speech
        subprocess.run([
            "espeak-ng",
            "-v", VOICE,
            "-s", str(SPEED),
            "-a", str(VOLUME),
            "-p", str(PITCH),
            text,
            "-w", wav_file
        ], check=True)

        # Convert to stereo 48 kHz, 16-bit PCM
        # Add silence at the beginning and end
        subprocess.run([
            "sox",
            wav_file,
            "-r", "48000",
            "-c", "2",
            "-b", "16",
            stereo_file,
            "remix", "1", "1",
            "pad", str(START_SILENCE), str(END_SILENCE)
        ], check=True)

        # Play through MAX98357A
        subprocess.run([
            "pasuspender",
            "--",
            "aplay",
            "-D", OUTPUT_DEVICE,
            stereo_file
        ], check=True)

    except subprocess.CalledProcessError as e:
        print("Audio playback error:", e)

    except FileNotFoundError as e:
        print("Required program not found:", e)

    finally:
        for path in [wav_file, stereo_file]:
            if os.path.exists(path):
                os.remove(path)
