#!/usr/bin/env python3
"""
Jetson Orin Nano motor-control UI
- Tkinter GUI (no PySide6)
- OpenCV camera preview
- Ultralytics YOLO TensorRT engine inference (CUDA/TensorRT acceleration)
- Camera-based hand tracking: pinch thumb + index finger and drag on-frame sliders
- USB serial control of ESP32 at /dev/ttyUSB0

Expected ESP32 serial protocol:
    L,F,<pwm>\n
    L,B,<pwm>\n
    R,F,<pwm>\n
    R,B,<pwm>\n
    STOP\n

PWM range: 0..1023 (must match the ESP32 firmware).
Set ENGINE_PATH and CAMERA_INDEX below for your setup.
"""

import os
import time
import threading
import queue
import tkinter as tk
from tkinter import ttk, messagebox

import cv2
from PIL import Image, ImageTk
import serial
from ultralytics import YOLO

try:
    import mediapipe as mp
except ImportError:
    mp = None


# --------------------------- CONFIGURATION ---------------------------

SERIAL_PORT = "/dev/ttyUSB0"
SERIAL_BAUD = 115200
ENGINE_PATH = os.path.expanduser("~/Desktop/jetson samples/yolo.engine")
CAMERA_INDEX = 0

PWM_MIN = 0
PWM_MAX = 1023
SERIAL_REFRESH_MS = 100
CAMERA_WIDTH = 640
CAMERA_HEIGHT = 480
INFERENCE_EVERY_N_FRAMES = 1  # Increase to 2 or 3 if inference is too slow.


class MotorVisionUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Autonomous Mobile Sentinel — Motor Control")
        self.root.geometry("1180x760")
        self.root.minsize(980, 650)

        self.serial_conn = None
        self.model = None
        self.camera = None
        self.running = True
        self.frame_queue = queue.Queue(maxsize=1)
        self.status_queue = queue.Queue()
        self.hand_event_queue = queue.Queue()
        self.lock = threading.Lock()
        self.left_pwm_value = 0
        self.right_pwm_value = 0
        self.steering_value = 0  # -100 = steer left, 0 = straight, +100 = steer right
        self.hand_tracking_available = mp is not None

        self.left_pwm = tk.IntVar(value=0)
        self.right_pwm = tk.IntVar(value=0)
        self.left_direction = "F"
        self.right_direction = "F"
        self.left_enabled = False
        self.right_enabled = False
        self.frame_count = 0
        self.last_inference_ms = 0.0
        self.last_fps_time = time.time()
        self.display_fps = 0.0

        self._build_ui()
        self._connect_serial()
        self._load_model()
        self._start_camera_thread()

        self.root.after(30, self._update_video)
        self.root.after(SERIAL_REFRESH_MS, self._refresh_serial_commands)
        self.root.after(100, self._update_status)
        self.root.protocol("WM_DELETE_WINDOW", self.close)

    def _build_ui(self):
        self.root.configure(bg="#171b24")
        title = tk.Label(
            self.root, text="AUTONOMOUS MOBILE SENTINEL",
            font=("Arial", 20, "bold"), fg="#eaf2ff", bg="#171b24"
        )
        title.pack(pady=(12, 2))
        subtitle = tk.Label(
            self.root, text="CUDA / TensorRT Vision • ESP32 Motor Control",
            font=("Arial", 10), fg="#9eacc4", bg="#171b24"
        )
        subtitle.pack(pady=(0, 10))

        main = tk.Frame(self.root, bg="#171b24")
        main.pack(fill="both", expand=True, padx=12, pady=8)

        video_panel = tk.Frame(main, bg="#222936", bd=1, relief="solid")
        video_panel.pack(side="left", fill="both", expand=True, padx=(0, 10))
        tk.Label(
            video_panel, text="LIVE CAMERA / DETECTIONS",
            font=("Arial", 12, "bold"), fg="#eaf2ff", bg="#222936"
        ).pack(anchor="w", padx=10, pady=8)

        self.video_label = tk.Label(
            video_panel, text="Starting camera…", bg="#10141b",
            fg="#dbe6f5", font=("Arial", 12)
        )
        self.video_label.pack(fill="both", expand=True, padx=10, pady=(0, 10))

        controls = tk.Frame(main, bg="#222936", width=310, bd=1, relief="solid")
        controls.pack(side="right", fill="y")
        controls.pack_propagate(False)
        tk.Label(
            controls, text="MOTOR CONTROLS", font=("Arial", 13, "bold"),
            fg="#eaf2ff", bg="#222936"
        ).pack(pady=(12, 8))

        self._make_motor_controls(controls, "LEFT SIDE", self.left_pwm, "left")
        ttk.Separator(controls, orient="horizontal").pack(fill="x", padx=12, pady=10)
        self._make_motor_controls(controls, "RIGHT SIDE", self.right_pwm, "right")

        tk.Button(
            controls, text="STOP BOTH MOTORS", command=self.stop_both,
            bg="#c62828", fg="white", activebackground="#a51f1f",
            activeforeground="white", font=("Arial", 12, "bold"),
            relief="flat", padx=8, pady=12
        ).pack(fill="x", padx=14, pady=(16, 10))

        self.status_var = tk.StringVar(value="Starting…")
        status = tk.Label(
            self.root, textvariable=self.status_var, anchor="w",
            font=("Arial", 10), fg="#c8d4e6", bg="#0f131a", padx=10, pady=8
        )
        status.pack(fill="x", side="bottom")

    def _make_motor_controls(self, parent, label, variable, side):
        box = tk.Frame(parent, bg="#222936")
        box.pack(fill="x", padx=12, pady=4)

        tk.Label(
            box, text=label, font=("Arial", 11, "bold"),
            fg="#dce8fa", bg="#222936"
        ).pack(anchor="w")

        value_label = tk.Label(
            box, text="PWM: 0 / 1023", font=("Arial", 10),
            fg="#9fd6ff", bg="#222936"
        )
        value_label.pack(anchor="w", pady=(3, 0))

        def update_value(_value=None):
            value_label.config(text=f"PWM: {variable.get()} / {PWM_MAX}")
            if side == "left":
                self.left_pwm_value = int(variable.get())
            else:
                self.right_pwm_value = int(variable.get())

        slider = tk.Scale(
            box, from_=PWM_MAX, to=PWM_MIN, orient="vertical",
            variable=variable, length=155, showvalue=False,
            command=lambda _v: update_value(),
            bg="#222936", fg="#eaf2ff", troughcolor="#0e1118",
            highlightthickness=0, activebackground="#46b8ff"
        )
        slider.pack(side="left", padx=(0, 10), pady=4)

        buttons = tk.Frame(box, bg="#222936")
        buttons.pack(side="left", fill="x", expand=True, pady=6)

        tk.Button(
            buttons, text="FORWARD", command=lambda: self.set_direction(side, "F"),
            bg="#18794e", fg="white", activeforeground="white",
            relief="flat", padx=5, pady=7
        ).pack(fill="x", pady=3)
        tk.Button(
            buttons, text="REVERSE", command=lambda: self.set_direction(side, "B"),
            bg="#a65c12", fg="white", activeforeground="white",
            relief="flat", padx=5, pady=7
        ).pack(fill="x", pady=3)
        tk.Button(
            buttons, text="STOP SIDE", command=lambda: self.stop_side(side),
            bg="#596273", fg="white", activeforeground="white",
            relief="flat", padx=5, pady=7
        ).pack(fill="x", pady=3)

    def _connect_serial(self):
        try:
            self.serial_conn = serial.Serial(
                SERIAL_PORT, SERIAL_BAUD, timeout=0.05, write_timeout=0.2
            )
            # Many ESP32 boards reset when the serial port opens.
            time.sleep(1.5)
            self.status_queue.put(f"Serial connected: {SERIAL_PORT}")
        except Exception as exc:
            self.serial_conn = None
            self.status_queue.put(
                f"SERIAL ERROR: {exc} — check port, cable, permissions, and Serial Monitor"
            )

    def _load_model(self):
        if not os.path.isfile(ENGINE_PATH):
            self.status_queue.put(
                f"YOLO ENGINE NOT FOUND: {ENGINE_PATH}. Edit ENGINE_PATH in the script."
            )
            return
        try:
            # Ultralytics loads a compatible TensorRT .engine for inference.
            self.model = YOLO(ENGINE_PATH, task="detect")
            self.status_queue.put("YOLO TensorRT engine loaded; inference will run on the engine")
        except Exception as exc:
            self.model = None
            self.status_queue.put(
                f"ENGINE LOAD ERROR: {exc}. Check Ultralytics/TensorRT compatibility."
            )

    def _start_camera_thread(self):
        thread = threading.Thread(target=self._camera_worker, daemon=True)
        thread.start()

    def _camera_worker(self):
        self.camera = cv2.VideoCapture(CAMERA_INDEX)
        self.camera.set(cv2.CAP_PROP_FRAME_WIDTH, CAMERA_WIDTH)
        self.camera.set(cv2.CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT)

        if not self.camera.isOpened():
            self.status_queue.put(
                f"CAMERA ERROR: Cannot open camera index {CAMERA_INDEX}"
            )
            return

        self.status_queue.put("Camera connected")
        if mp is None:
            self.status_queue.put("HAND CONTROL UNAVAILABLE: install a compatible MediaPipe package")
            hands = None
        else:
            try:
                hands = mp.solutions.hands.Hands(
                    static_image_mode=False,
                    max_num_hands=1,
                    model_complexity=0,
                    min_detection_confidence=0.55,
                    min_tracking_confidence=0.55
                )
                self.status_queue.put("Hand tracking ready: pinch index finger + thumb to drag virtual sliders")
            except Exception as exc:
                hands = None
                self.status_queue.put(f"HAND TRACKING INIT ERROR: {exc}")

        grabbed_slider = None
        pinch_was_active = False
        while self.running:
            ok, frame = self.camera.read()
            if not ok:
                self.status_queue.put("CAMERA WARNING: Frame capture failed")
                time.sleep(0.1)
                continue

            self.frame_count += 1

            # Mirror the preview so moving your hand feels natural (like a mirror).
            frame = cv2.flip(frame, 1)

            # Camera-based virtual slider interaction. The virtual sliders are drawn
            # INSIDE the camera image on the right edge. Pinch thumb + index finger
            # on a track, then move up/down to drag it.
            if hands is not None:
                try:
                    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                    hand_result = hands.process(rgb)
                    pinch_active = False
                    fingertip = None
                    if hand_result.multi_hand_landmarks:
                        hand = hand_result.multi_hand_landmarks[0]
                        ih, iw = frame.shape[:2]
                        index_tip = hand.landmark[8]
                        thumb_tip = hand.landmark[4]
                        ix, iy = int(index_tip.x * iw), int(index_tip.y * ih)
                        tx, ty = int(thumb_tip.x * iw), int(thumb_tip.y * ih)
                        fingertip = (ix, iy)
                        pinch_distance = ((ix - tx) ** 2 + (iy - ty) ** 2) ** 0.5
                        pinch_active = pinch_distance < 38

                        cv2.circle(frame, (ix, iy), 8, (0, 255, 255), -1)
                        cv2.circle(frame, (tx, ty), 6, (255, 180, 0), -1)
                        cv2.line(frame, (ix, iy), (tx, ty), (255, 255, 0), 2)
                        cv2.putText(
                            frame, "PINCH: DRAG" if pinch_active else "Pinch thumb + index",
                            (10, 55), cv2.FONT_HERSHEY_SIMPLEX, 0.55,
                            (0, 255, 255) if pinch_active else (230, 230, 230), 2
                        )

                    # Three virtual controls inside the camera frame:
                    #   L: left motor base PWM (vertical, left edge)
                    #   R: right motor base PWM (vertical, right edge)
                    #   STEER: differential steering trim (horizontal, bottom)
                    ih, iw = frame.shape[:2]
                    left_x = max(32, int(iw * 0.07))
                    right_x = min(iw - 32, int(iw * 0.93))
                    track_top = max(75, int(ih * 0.20))
                    track_bottom = int(ih * 0.68)
                    steer_left = int(iw * 0.25)
                    steer_right = int(iw * 0.75)
                    steer_y = int(ih * 0.88)
                    hit_radius = max(28, int(iw * 0.055))
                    steer_hit_radius = max(24, int(ih * 0.06))

                    # Dark translucent backing panels keep the controls readable.
                    overlay = frame.copy()
                    cv2.rectangle(
                        overlay, (0, 35), (max(72, int(iw * 0.14)), int(ih * 0.75)),
                        (15, 20, 30), -1
                    )
                    cv2.rectangle(
                        overlay, (min(iw - 72, int(iw * 0.86)), 35),
                        (iw - 1, int(ih * 0.75)), (15, 20, 30), -1
                    )
                    cv2.rectangle(
                        overlay, (int(iw * 0.16), int(ih * 0.77)),
                        (int(iw * 0.84), ih - 1), (15, 20, 30), -1
                    )
                    cv2.addWeighted(overlay, 0.50, frame, 0.50, 0, frame)

                    # Left vertical slider.
                    left_pwm = int(self.left_pwm_value)
                    cv2.putText(frame, "L", (left_x - 8, track_top - 16),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.58, (255, 255, 255), 2)
                    cv2.line(frame, (left_x, track_top), (left_x, track_bottom),
                             (210, 210, 210), 8)
                    left_knob_y = int(track_bottom - (left_pwm / PWM_MAX) *
                                      (track_bottom - track_top))
                    cv2.circle(frame, (left_x, left_knob_y), 13, (0, 220, 120), -1)
                    cv2.circle(frame, (left_x, left_knob_y), 13, (255, 255, 255), 2)
                    cv2.putText(frame, str(left_pwm), (left_x - 22, track_bottom + 22),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.40, (0, 255, 180), 1)

                    # Right vertical slider.
                    right_pwm = int(self.right_pwm_value)
                    cv2.putText(frame, "R", (right_x - 8, track_top - 16),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.58, (255, 255, 255), 2)
                    cv2.line(frame, (right_x, track_top), (right_x, track_bottom),
                             (210, 210, 210), 8)
                    right_knob_y = int(track_bottom - (right_pwm / PWM_MAX) *
                                       (track_bottom - track_top))
                    cv2.circle(frame, (right_x, right_knob_y), 13, (0, 220, 120), -1)
                    cv2.circle(frame, (right_x, right_knob_y), 13, (255, 255, 255), 2)
                    cv2.putText(frame, str(right_pwm), (right_x - 22, track_bottom + 22),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.40, (0, 255, 180), 1)

                    # Bottom horizontal steering slider: centre is straight.
                    steer = int(self.steering_value)
                    center_x = (steer_left + steer_right) // 2
                    knob_x = int(center_x + (steer / 100.0) *
                                 ((steer_right - steer_left) // 2))
                    cv2.putText(frame, "SKID STEER", (center_x - 48, steer_y - 26),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (255, 255, 255), 1)
                    cv2.line(frame, (steer_left, steer_y), (steer_right, steer_y),
                             (210, 210, 210), 8)
                    cv2.line(frame, (center_x, steer_y - 9), (center_x, steer_y + 9),
                             (255, 255, 255), 2)
                    cv2.circle(frame, (knob_x, steer_y), 13, (0, 220, 120), -1)
                    cv2.circle(frame, (knob_x, steer_y), 13, (255, 255, 255), 2)
                    steer_text = "STRAIGHT" if steer == 0 else (
                        f"RIGHT {steer:+d}" if steer > 0 else f"LEFT {steer:+d}"
                    )
                    cv2.putText(frame, steer_text, (center_x - 48, min(ih - 5, steer_y + 28)),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.38, (0, 255, 180), 1)
                    cv2.putText(frame, "PINCH + DRAG", (max(8, center_x - 55), 20),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.48, (0, 255, 180), 1)

                    if pinch_active and fingertip is not None:
                        ix, iy = fingertip
                        if grabbed_slider is None:
                            # Prioritise steering when pinching near the bottom track.
                            if (abs(iy - steer_y) <= steer_hit_radius and
                                    steer_left - 15 <= ix <= steer_right + 15):
                                grabbed_slider = "steer"
                            elif track_top - 15 <= iy <= track_bottom + 15:
                                if abs(ix - left_x) <= hit_radius:
                                    grabbed_slider = "left"
                                elif abs(ix - right_x) <= hit_radius:
                                    grabbed_slider = "right"

                        if grabbed_slider == "left":
                            value = int(round(
                                (track_bottom - min(max(iy, track_top), track_bottom))
                                / max(1, (track_bottom - track_top)) * PWM_MAX
                            ))
                            try:
                                self.hand_event_queue.put_nowait(("left", value))
                            except queue.Full:
                                pass
                        elif grabbed_slider == "right":
                            value = int(round(
                                (track_bottom - min(max(iy, track_top), track_bottom))
                                / max(1, (track_bottom - track_top)) * PWM_MAX
                            ))
                            try:
                                self.hand_event_queue.put_nowait(("right", value))
                            except queue.Full:
                                pass
                        elif grabbed_slider == "steer":
                            value = int(round(
                                (min(max(ix, steer_left), steer_right) - center_x)
                                / max(1, (steer_right - steer_left) / 2) * 100
                            ))
                            value = max(-100, min(100, value))
                            try:
                                self.hand_event_queue.put_nowait(("steer", value))
                            except queue.Full:
                                pass

                        if grabbed_slider is not None:
                            cv2.putText(
                                frame, f"DRAGGING {grabbed_slider.upper()}",
                                (max(8, center_x - 55), ih - 8),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.48, (0, 255, 255), 2
                            )
                    else:
                        grabbed_slider = None
                except Exception as exc:
                    self.status_queue.put(f"HAND TRACKING ERROR: {exc}")
                    hands = None

            if self.model is not None and self.frame_count % INFERENCE_EVERY_N_FRAMES == 0:
                try:
                    start = time.perf_counter()
                    # TensorRT engine handles GPU inference when correctly built/configured.
                    results = self.model.predict(frame, verbose=False)
                    self.last_inference_ms = (time.perf_counter() - start) * 1000.0
                    frame = results[0].plot()
                except Exception as exc:
                    self.status_queue.put(f"INFERENCE ERROR: {exc}")
                    self.model = None  # Avoid flooding the status bar with repeated errors.

            now = time.time()
            if now - self.last_fps_time >= 1.0:
                self.display_fps = 1.0 / max(now - self.last_fps_time, 1e-6)
                self.last_fps_time = now

            cv2.putText(
                frame,
                f"Camera FPS: {self.display_fps:.1f} | Inference: {self.last_inference_ms:.1f} ms",
                (10, 25), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (0, 255, 180), 2
            )

            # Keep only the newest frame so the GUI does not lag behind.
            try:
                while True:
                    self.frame_queue.get_nowait()
            except queue.Empty:
                pass
            try:
                self.frame_queue.put_nowait(frame)
            except queue.Full:
                pass

        if hands is not None:
            try:
                hands.close()
            except Exception:
                pass
        if self.camera is not None:
            self.camera.release()

    def _write_serial(self, command):
        if self.serial_conn is None or not self.serial_conn.is_open:
            return
        try:
            self.serial_conn.write((command + "\n").encode("ascii"))
        except Exception as exc:
            self.status_queue.put(f"SERIAL WRITE ERROR: {exc}")
            try:
                self.serial_conn.close()
            except Exception:
                pass
            self.serial_conn = None

    def set_direction(self, side, direction):
        with self.lock:
            if side == "left":
                self.left_direction = direction
                self.left_enabled = True
            else:
                self.right_direction = direction
                self.right_enabled = True
        self.status_queue.put(f"{side.upper()} side direction: {'FORWARD' if direction == 'F' else 'REVERSE'}")

    def stop_side(self, side):
        with self.lock:
            if side == "left":
                self.left_pwm.set(0)
                self.left_enabled = False
            else:
                self.right_pwm.set(0)
                self.right_enabled = False
        # A zero PWM command stops that side using the stated firmware protocol.
        self._send_side_command(side, "F", 0)

    def stop_both(self):
        with self.lock:
            self.left_pwm.set(0)
            self.right_pwm.set(0)
            self.left_enabled = False
            self.right_enabled = False
        self._write_serial("STOP")
        self.status_queue.put("STOP command sent to ESP32")

    def _send_side_command(self, side, direction, pwm):
        side_code = "L" if side == "left" else "R"
        self._write_serial(f"{side_code},{direction},{int(pwm)}")

    def _refresh_serial_commands(self):
        if not self.running:
            return
        # Refresh commands periodically for firmware that has a serial watchdog.
        with self.lock:
            base_left = self.left_pwm.get() if self.left_enabled else 0
            base_right = self.right_pwm.get() if self.right_enabled else 0
            left_dir = self.left_direction
            right_dir = self.right_direction
            steering = int(self.steering_value)

        # Differential steering trim: positive values turn right (left side
        # speeds up while right side slows); negative values turn left.
        # The trim is scaled by the larger base PWM and clamped to 0..PWM_MAX.
        trim = int(round((abs(steering) / 100.0) * max(base_left, base_right)))
        if steering > 0:
            left_pwm = min(PWM_MAX, base_left + trim)
            right_pwm = max(0, base_right - trim)
        elif steering < 0:
            left_pwm = max(0, base_left - trim)
            right_pwm = min(PWM_MAX, base_right + trim)
        else:
            left_pwm, right_pwm = base_left, base_right

        self._send_side_command("left", left_dir, left_pwm)
        self._send_side_command("right", right_dir, right_pwm)
        self.root.after(SERIAL_REFRESH_MS, self._refresh_serial_commands)

    def _update_video(self):
        if not self.running:
            return
        try:
            frame = self.frame_queue.get_nowait()
            frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            image = Image.fromarray(frame)
            # Fit video to the current label dimensions while preserving aspect ratio.
            max_w = max(self.video_label.winfo_width(), 320)
            max_h = max(self.video_label.winfo_height(), 240)
            image.thumbnail((max_w, max_h), Image.Resampling.LANCZOS)
            photo = ImageTk.PhotoImage(image=image)
            self.video_label.configure(image=photo, text="")
            self.video_label.image = photo
        except queue.Empty:
            pass
        except Exception as exc:
            self.status_queue.put(f"VIDEO DISPLAY ERROR: {exc}")
        self.root.after(30, self._update_video)

    def _update_status(self):
        if not self.running:
            return
        messages = []
        try:
            while True:
                side, value = self.hand_event_queue.get_nowait()
                if side == "left":
                    self.left_pwm.set(value)
                    self.left_pwm_value = value
                    self.left_enabled = True
                elif side == "right":
                    self.right_pwm.set(value)
                    self.right_pwm_value = value
                    self.right_enabled = True
                elif side == "steer":
                    self.steering_value = max(-100, min(100, int(value)))
        except queue.Empty:
            pass
        try:
            while True:
                messages.append(self.status_queue.get_nowait())
        except queue.Empty:
            pass
        if messages:
            self.status_var.set(" | ".join(messages[-2:]))
        self.root.after(100, self._update_status)

    def close(self):
        # Send stop before releasing serial. This is not a safety-rated emergency stop.
        self.stop_both()
        self.running = False
        time.sleep(0.05)
        if self.serial_conn is not None:
            try:
                self.serial_conn.close()
            except Exception:
                pass
        self.root.destroy()


def main():
    root = tk.Tk()
    app = MotorVisionUI(root)
    root.mainloop()


if __name__ == "__main__":
    main()
