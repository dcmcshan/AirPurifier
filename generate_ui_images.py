#!/usr/bin/env python3
"""
Generate UI images for AirPurifier display (256x64 pixels)
Creates startup screen and runtime screen with AQI and fan speed
All images are monochrome white on black background
"""

from PIL import Image, ImageDraw, ImageFont
import os

def create_startup_screen():
    """Create startup screen for AirPurifier"""
    # Create 256x64 image with black background
    img = Image.new('RGB', (256, 64), color='black')
    draw = ImageDraw.Draw(img)
    
    # Try to use a system font, fallback to default
    try:
        # Try different font sizes to fit the display
        font_large = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 16)
        font_medium = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 12)
        font_small = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 10)
    except:
        # Fallback to default font
        font_large = ImageFont.load_default()
        font_medium = ImageFont.load_default()
        font_small = ImageFont.load_default()
    
    # Draw title
    title = "AirPurifier"
    title_bbox = draw.textbbox((0, 0), title, font=font_large)
    title_width = title_bbox[2] - title_bbox[0]
    title_x = (256 - title_width) // 2
    draw.text((title_x, 8), title, fill='white', font=font_large)
    
    # Draw subtitle
    subtitle = "Starting up..."
    subtitle_bbox = draw.textbbox((0, 0), subtitle, font=font_medium)
    subtitle_width = subtitle_bbox[2] - subtitle_bbox[0]
    subtitle_x = (256 - subtitle_width) // 2
    draw.text((subtitle_x, 30), subtitle, fill='white', font=font_medium)
    
    # Draw version info
    version = "v1.0"
    version_bbox = draw.textbbox((0, 0), version, font=font_small)
    version_width = version_bbox[2] - version_bbox[0]
    version_x = (256 - version_width) // 2
    draw.text((version_x, 48), version, fill='white', font=font_small)
    
    return img

def create_runtime_screen(aqi_value=45, fan_speed=2):
    """Create runtime screen with AQI and fan speed"""
    # Create 256x64 image with black background
    img = Image.new('RGB', (256, 64), color='black')
    draw = ImageDraw.Draw(img)
    
    try:
        font_large = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 20)
        font_medium = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 14)
        font_small = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 10)
    except:
        font_large = ImageFont.load_default()
        font_medium = ImageFont.load_default()
        font_small = ImageFont.load_default()
    
    # Determine AQI status based on value (monochrome display)
    if aqi_value <= 50:
        aqi_status = "Good"
    elif aqi_value <= 100:
        aqi_status = "Moderate"
    elif aqi_value <= 150:
        aqi_status = "Unhealthy"
    else:
        aqi_status = "Hazardous"
    
    # Draw AQI section (left side)
    aqi_text = f"AQI: {aqi_value}"
    aqi_bbox = draw.textbbox((0, 0), aqi_text, font=font_large)
    aqi_width = aqi_bbox[2] - aqi_bbox[0]
    draw.text((10, 8), aqi_text, fill='white', font=font_large)
    
    # Draw AQI status
    status_bbox = draw.textbbox((0, 0), aqi_status, font=font_medium)
    status_width = status_bbox[2] - status_bbox[0]
    draw.text((10, 32), aqi_status, fill='white', font=font_medium)
    
    # Draw fan speed section (right side)
    fan_text = f"Fan: {fan_speed}"
    fan_bbox = draw.textbbox((0, 0), fan_text, font=font_large)
    fan_width = fan_bbox[2] - fan_bbox[0]
    fan_x = 256 - fan_width - 10
    draw.text((fan_x, 8), fan_text, fill='white', font=font_large)
    
    # Draw fan speed bars
    bar_width = 4
    bar_spacing = 2
    bar_height = 8
    bar_y = 32
    max_bars = 5
    
    for i in range(max_bars):
        bar_x = fan_x + (i * (bar_width + bar_spacing))
        if i < fan_speed:
            draw.rectangle([bar_x, bar_y, bar_x + bar_width, bar_y + bar_height], fill='white')
        else:
            draw.rectangle([bar_x, bar_y, bar_x + bar_width, bar_y + bar_height], outline='white', width=1)
    
    # Draw status indicators at bottom
    draw.text((10, 50), "●", fill='white', font=font_small)  # Power indicator
    draw.text((20, 50), "ON", fill='white', font=font_small)
    
    return img

def main():
    """Generate all UI images"""
    # Create output directory
    os.makedirs('ui_images', exist_ok=True)
    
    # Generate startup screen
    startup_img = create_startup_screen()
    startup_img.save('ui_images/startup_screen.png')
    print("Generated startup_screen.png")
    
    # Generate runtime screens with different AQI values
    runtime_configs = [
        (25, 1, "good_aqi"),
        (75, 3, "moderate_aqi"),
        (120, 4, "unhealthy_aqi"),
        (180, 5, "hazardous_aqi")
    ]
    
    for aqi, fan, name in runtime_configs:
        runtime_img = create_runtime_screen(aqi, fan)
        runtime_img.save(f'ui_images/runtime_{name}.png')
        print(f"Generated runtime_{name}.png (AQI: {aqi}, Fan: {fan})")
    
    print("\nAll UI images generated successfully!")

if __name__ == "__main__":
    main()