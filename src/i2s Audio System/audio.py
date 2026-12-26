import subprocess
import os
import tempfile

# =====================================
# AUTONOMOUS MOBILE SENTINEL - TTS
# =====================================

VOICE = "en+f1"

SPEED = 170       # Speech speed (words per minute)
VOLUME = 40       # Voice amplitude (0–200)
PITCH = 50        # Voice pitch (0–99)

OUTPUT_DEVICE = "plughw:1,0"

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

        # Convert audio to stereo 48 kHz, 16-bit PCM
        subprocess.run([
            "sox",
            wav_file,
            "-r", "48000",
            "-c", "2",
            "-b", "16",
            stereo_file,
            "remix", "1", "1"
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
