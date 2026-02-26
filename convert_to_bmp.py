"""
QiyamWatch - Convert Quran PNG images to BMP format
Run this script to convert all PNG images to BMP for LVGL compatibility

Requirements: pip install Pillow

Usage: python convert_to_bmp.py
"""

import os
from PIL import Image

# Paths
INPUT_DIR = "SD_CARD_CONTENT/quran"
OUTPUT_DIR = "SD_CARD_CONTENT/quran_bmp"

def convert_png_to_bmp():
    # Create output directory
    if not os.path.exists(OUTPUT_DIR):
        os.makedirs(OUTPUT_DIR)

    # Get all PNG files
    png_files = sorted([f for f in os.listdir(INPUT_DIR) if f.endswith('.png')])
    total = len(png_files)

    print(f"Found {total} PNG files to convert")
    print("-" * 40)

    for i, filename in enumerate(png_files):
        input_path = os.path.join(INPUT_DIR, filename)
        output_filename = filename.replace('.png', '.bmp')
        output_path = os.path.join(OUTPUT_DIR, output_filename)

        try:
            # Open image
            img = Image.open(input_path)

            # Convert to RGB (BMP doesn't support transparency)
            if img.mode in ('RGBA', 'LA', 'P'):
                # Create white background
                background = Image.new('RGB', img.size, (255, 255, 255))
                if img.mode == 'P':
                    img = img.convert('RGBA')
                background.paste(img, mask=img.split()[-1] if img.mode == 'RGBA' else None)
                img = background
            elif img.mode != 'RGB':
                img = img.convert('RGB')

            # Resize to screen size (240x320)
            img = img.resize((240, 320), Image.Resampling.LANCZOS)

            # Save as BMP (16-bit RGB565 for LVGL)
            img.save(output_path, 'BMP')

            print(f"[{i+1}/{total}] Converted: {filename} -> {output_filename}")

        except Exception as e:
            print(f"[{i+1}/{total}] ERROR: {filename} - {e}")

    print("-" * 40)
    print(f"Done! BMP files saved to: {OUTPUT_DIR}")
    print("\nNext steps:")
    print("1. Delete the 'quran' folder from SD card")
    print("2. Rename 'quran_bmp' to 'quran'")
    print("3. Copy 'quran' folder to SD card")

if __name__ == "__main__":
    convert_png_to_bmp()
