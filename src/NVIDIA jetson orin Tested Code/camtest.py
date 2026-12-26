#!/usr/bin/env python3

import cv2
import torch
from ultralytics import YOLO

def main():
    # --------------------------------------------
    # Check CUDA availability
    # --------------------------------------------
    device = "cuda:0" if torch.cuda.is_available() else "cpu"
    print("Using device:", device)

    # --------------------------------------------
    # Load YOLOv8 model (auto-downloads yolov8n.pt)
    # --------------------------------------------
    model = YOLO("yolov8n.pt")
    
    # Optional: move model to GPU (not required but safe)
    if device.startswith("cuda"):
        model.to(device)

    # --------------------------------------------
    # Open USB camera
    # --------------------------------------------
    cap = cv2.VideoCapture(0)   # 0 = default USB cam
    if not cap.isOpened():
        print("❌ USB Camera not detected!")
        return

    # Set resolution (optional)
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1280)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 720)

    print("🚀 YOLOv8 Detection Started. Press 'q' to exit.")

    # --------------------------------------------
    # Main loop
    # --------------------------------------------
    while True:
        ret, frame = cap.read()
        if not ret:
            print("❌ Failed to read camera frame.")
            break

        # Run YOLO inference on the GPU
        results = model(frame, device=device, conf=0.40)

        # Annotate image
        annotated = results[0].plot()

        cv2.imshow("YOLOv8 CUDA Object Detection", annotated)

        # Exit on 'q'
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()

