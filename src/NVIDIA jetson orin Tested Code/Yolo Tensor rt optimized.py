import cv2
from ultralytics import YOLO
import torch
import time

# -----------------------------------------
# COCO Class Names (80)
# -----------------------------------------
COCO_CLASSES = [
    "person","bicycle","car","motorcycle","airplane","bus","train","truck","boat","traffic light",
    "fire hydrant","stop sign","parking meter","bench","bird","cat","dog","horse","sheep","cow",
    "elephant","bear","zebra","giraffe","backpack","umbrella","handbag","tie","suitcase","frisbee",
    "skis","snowboard","sports ball","kite","baseball bat","baseball glove","skateboard","surfboard",
    "tennis racket","bottle","wine glass","cup","fork","knife","spoon","bowl","banana","apple",
    "sandwich","orange","broccoli","carrot","hot dog","pizza","donut","cake","chair","couch",
    "potted plant","bed","dining table","toilet","tv","laptop","mouse","remote","keyboard","cell phone",
    "microwave","oven","toaster","sink","refrigerator","book","clock","vase","scissors",
    "teddy bear","hair drier","toothbrush"
]

# -----------------------------------------
# Verify GPU
# -----------------------------------------
print("CUDA available:", torch.cuda.is_available())
print("Device:", torch.cuda.get_device_name(0))

# -----------------------------------------
# Load TensorRT engine
# -----------------------------------------
print("Loading YOLOv8 TensorRT Engine...")
model = YOLO("yolov8n.engine")    # <-- Use your engine here

# -----------------------------------------
# Open USB Camera
# -----------------------------------------
cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)  
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

# -----------------------------------------
# Inference Loop
# -----------------------------------------
while True:
    ret, frame = cap.read()
    if not ret:
        break

    start_time = time.time()

    # TensorRT inference
    results = model(frame)

    # Prepare annotated image
    annotated = frame.copy()

    # -----------------------------------------
    # Draw bounding boxes with class names
    # -----------------------------------------
    for box in results[0].boxes:
        cls_id = int(box.cls[0])               # class index
        label = COCO_CLASSES[cls_id]           # class name
        conf = float(box.conf[0])              # confidence

        x1, y1, x2, y2 = map(int, box.xyxy[0]) # box coordinates

        # Draw box
        cv2.rectangle(annotated, (x1, y1), (x2, y2), (0, 255, 0), 2)

        # Draw label
        cv2.putText(
            annotated,
            f"{label} {conf:.2f}",
            (x1, y1 - 10),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.6,
            (0, 255, 0),
            2
        )

    # -----------------------------------------
    # FPS
    # -----------------------------------------
    fps = 1 / (time.time() - start_time)
    cv2.putText(
        annotated,
        f"FPS: {fps:.2f}",
        (20, 40),
        cv2.FONT_HERSHEY_SIMPLEX,
        1,
        (0, 255, 0),
        2
    )

    # Show output
    cv2.imshow("YOLOv8 TensorRT Detection (Jetson)", annotated)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# Clean exit
cap.release()
cv2.destroyAllWindows()

