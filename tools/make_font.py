# Helper script (not part of the C++ program).
# Draws the ASCII characters 32..127 into one image (16 columns x 6 rows)
# so the program can draw on-screen text with textured quads.
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CELL_W, CELL_H = 32, 48
font = ImageFont.truetype("C:/Windows/Fonts/consolab.ttf", 40)
img = Image.new("RGBA", (16 * CELL_W, 6 * CELL_H), (0, 0, 0, 0))
draw = ImageDraw.Draw(img)
for i in range(96):
    ch = chr(32 + i)
    x = (i % 16) * CELL_W
    y = (i // 16) * CELL_H
    draw.text((x + 5, y + 2), ch, font=font, fill=(255, 255, 255, 255))
os.makedirs(os.path.join(ROOT, "assets", "ui"), exist_ok=True)
img.save(os.path.join(ROOT, "assets", "ui", "font.png"))
print("saved assets/ui/font.png")
