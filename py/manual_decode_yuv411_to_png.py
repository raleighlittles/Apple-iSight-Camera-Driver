import numpy as np
from PIL import Image

width, height = 640, 480

with open("captured_frame.raw", "rb") as f:
    data = np.frombuffer(f.read(), dtype=np.uint8)

# YUV411: every 6 bytes = 4 pixels
num_blocks = (width * height) // 4
y = np.empty(width * height, dtype=np.uint8)
u = np.empty(width * height, dtype=np.uint8)
v = np.empty(width * height, dtype=np.uint8)

for i in range(num_blocks):
    base = i * 6
    y[4 * i + 0] = data[base + 0]
    y[4 * i + 1] = data[base + 1]
    y[4 * i + 2] = data[base + 2]
    y[4 * i + 3] = data[base + 3]
    # Colors came out wrong with this. See output_0.png
    # u[4 * i : 4 * i + 4] = data[base + 4]
    # v[4 * i : 4 * i + 4] = data[base + 5]
    # Swapping their assignments
    u[4 * i : 4 * i + 4] = data[base + 5]
    v[4 * i : 4 * i + 4] = data[base + 4]

# YUV to RGB conversion
Y = y.reshape((height, width)).astype(np.float32)
U = u.reshape((height, width)).astype(np.float32) - 128.0
V = v.reshape((height, width)).astype(np.float32) - 128.0

R = Y + 1.402 * V
G = Y - 0.344136 * U - 0.714136 * V
B = Y + 1.772 * U

rgb = np.stack((R, G, B), axis=-1)
rgb = np.clip(rgb, 0, 255).astype(np.uint8)

Image.fromarray(rgb, "RGB").save("output.png")
print("✅ Saved as output.png")
