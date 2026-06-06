#!/usr/bin/env python3
"""Convert an image to RGB565 array for ESP32 ST7789 display (240x240)"""

from PIL import Image
import sys

def convert_image(input_path, output_path, size=(240, 240)):
    img = Image.open(input_path)
    img = img.convert('RGB')
    img = img.resize(size, Image.LANCZOS)
    
    pixels = []
    for y in range(size[1]):
        for x in range(size[0]):
            r, g, b = img.getpixel((x, y))
            # Convert to RGB565
            rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            pixels.append(rgb565)
    
    with open(output_path, 'w') as f:
        f.write(f"// {size[0]}x{size[1]} RGB565 image\n")
        f.write(f"#define IMG_W {size[0]}\n")
        f.write(f"#define IMG_H {size[1]}\n")
        f.write(f"static const uint16_t IMG_DATA[] PROGMEM = {{\n")
        
        for i, pixel in enumerate(pixels):
            if i % 16 == 0:
                f.write("  ")
            f.write(f"0x{pixel:04X},")
            if i % 16 == 15:
                f.write("\n")
            else:
                f.write(" ")
        
        f.write("\n};\n")
    
    print(f"Generated {output_path}: {len(pixels)} pixels ({len(pixels)*2} bytes)")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python3 convert_to_rgb565.py <input_image> <output_header>")
        sys.exit(1)
    convert_image(sys.argv[1], sys.argv[2])
