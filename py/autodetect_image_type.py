import numpy as np
from PIL import Image

# --- Configuration ---
width, height = 640, 480
filename = "captured_frame.raw"

# --- Read data ---
with open(filename, "rb") as f:
    data = np.frombuffer(f.read(), dtype=np.uint8)

expected_size = width * height * 3 // 2  # 1.5 bytes/pixel for YUV411
if data.size != expected_size:
    raise ValueError(f"Unexpected file size: got {data.size}, expected {expected_size}")

# --- Helper: convert YUV arrays to RGB ---
def yuv_to_rgb(Y, U, V):
    Y = Y.astype(np.float32)
    U = U.astype(np.float32) - 128.0
    V = V.astype(np.float32) - 128.0
    R = Y + 1.402 * V
    G = Y - 0.344136 * U - 0.714136 * V
    B = Y + 1.772 * U
    rgb = np.stack((R, G, B), axis=-1)
    return np.clip(rgb, 0, 255).astype(np.uint8)

# --- Helper: compute "naturalness" score ---
def image_score(img):
    # High variance and balanced color channels → likely correct
    rgbf = img.astype(np.float32)
    std = np.std(rgbf, axis=(0, 1))
    color_balance = abs(std[0] - std[1]) + abs(std[1] - std[2])
    brightness = np.mean(rgbf)
    score = std.mean() - 0.3 * color_balance - 0.1 * abs(brightness - 128)
    return score

# --- Decode with layout 1: Y0 Y1 Y2 Y3 U V ---
num_blocks = (width * height) // 4
y = np.empty(width * height, dtype=np.uint8)
u = np.empty(width * height, dtype=np.uint8)
v = np.empty(width * height, dtype=np.uint8)
for i in range(num_blocks):
    base = i * 6
    y[4*i:4*i+4] = data[base:base+4]
    u[4*i:4*i+4] = data[base+4]
    v[4*i:4*i+4] = data[base+5]
img1 = yuv_to_rgb(y.reshape(height, width),
                  u.reshape(height, width),
                  v.reshape(height, width))

# --- Decode with layout 2: U Y0 Y1 V Y2 Y3 ---
y2 = np.empty(width * height, dtype=np.uint8)
u2 = np.empty(width * height, dtype=np.uint8)
v2 = np.empty(width * height, dtype=np.uint8)
for i in range(num_blocks):
    base = i * 6
    u2[4*i:4*i+4] = data[base]
    y2[4*i:4*i+2] = data[base+1:base+3]
    v2[4*i:4*i+4] = data[base+3]
    y2[4*i+2:4*i+4] = data[base+4:base+6]
img2 = yuv_to_rgb(y2.reshape(height, width),
                  u2.reshape(height, width),
                  v2.reshape(height, width))

# --- Choose best ---
score1, score2 = image_score(img1), image_score(img2)
print(f"Layout1 score: {score1:.2f}  Layout2 score: {score2:.2f}")

if score2 > score1:
    chosen = img2
    layout = "U Y0 Y1 V Y2 Y3"
else:
    chosen = img1
    layout = "Y0 Y1 Y2 Y3 U V"

print(f"✅ Auto-detected layout: {layout}")

# --- Save both for inspection ---
Image.fromarray(img1, "RGB").save("layout1.png")
Image.fromarray(img2, "RGB").save("layout2.png")
Image.fromarray(chosen, "RGB").save("output_auto.png")
print("Saved layout1.png, layout2.png, and output_auto.png")
