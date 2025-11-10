import numpy as np
import cv2

width = 640
height = 480
filename = "captured_frame.raw"

# Read raw YUV411 data
with open(filename, "rb") as f:
    yuv = np.frombuffer(f.read(), dtype=np.uint8)

# Convert YUV411 (YUV4:1:1) to BGR using OpenCV
bgr = cv2.cvtColor(yuv.reshape((height, width * 3 // 2)), cv2.COLOR_YUV411_TO_BGR)

# Save as PNG
cv2.imwrite("output.png", bgr)

print("Saved as output.png")
