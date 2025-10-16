#!/usr/bin/env python3
"""
Generate UI preview images for AirPurifier display documentation
Creates larger, preview-friendly versions of the UI screens with white borders
"""

from PIL import Image, ImageDraw, ImageFont
import os

def create_startup_screen_preview():
    """Create startup screen preview with white border"""
    # Create larger image for preview (512x128) with white border
    img = Image.new('RGB', (512, 128), color='white')
    draw = ImageDraw.Draw(img)
    
    # Draw black rectangle for the actual display area (scaled 2x)
    display_area = (16, 16, 496, 112)  # 256x64 scaled to 480x96 with border
    draw.rectangle(display_area, fill='black')
    
    try:
        # Scale fonts for the larger preview image
        font_large = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 32)
        font_medium = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 24)
        font_small = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 20)
        # Font Awesome for icons
        font_awesome = ImageFont.truetype("fontawesome-free-6.5.1-desktop/otfs/Font Awesome 6 Free-Solid-900.otf", 20)
    except:
        font_large = ImageFont.load_default()
        font_medium = ImageFont.load_default()
        font_small = ImageFont.load_default()
        font_awesome = ImageFont.load_default()
    
    # Draw title (scaled coordinates)
    title = "AirPurifier"
    title_bbox = draw.textbbox((0, 0), title, font=font_large)
    title_width = title_bbox[2] - title_bbox[0]
    title_x = 16 + (480 - title_width) // 2
    draw.text((title_x, 32), title, fill='white', font=font_large)
    
    # Draw subtitle (scaled coordinates)
    subtitle = "Starting up..."
    subtitle_bbox = draw.textbbox((0, 0), subtitle, font=font_medium)
    subtitle_width = subtitle_bbox[2] - subtitle_bbox[0]
    subtitle_x = 16 + (480 - subtitle_width) // 2
    draw.text((subtitle_x, 60), subtitle, fill='white', font=font_medium)
    
    # Draw version info (scaled coordinates)
    version = "v1.0"
    version_bbox = draw.textbbox((0, 0), version, font=font_small)
    version_width = version_bbox[2] - version_bbox[0]
    version_x = 16 + (480 - version_width) // 2
    draw.text((version_x, 88), version, fill='white', font=font_small)
    
    return img

def create_runtime_screen_preview(aqi_value=45, fan_speed=2):
    """Create runtime screen preview with white border"""
    # Create larger image for preview (512x128) with white border
    img = Image.new('RGB', (512, 128), color='white')
    draw = ImageDraw.Draw(img)
    
    # Draw black rectangle for the actual display area (scaled 2x)
    display_area = (16, 16, 496, 112)  # 256x64 scaled to 480x96 with border
    draw.rectangle(display_area, fill='black')
    
    try:
        # Scale fonts for the larger preview image
        font_large = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 40)
        font_medium = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 28)
        font_small = ImageFont.truetype("/System/Library/Fonts/Arial.ttf", 20)
        # Font Awesome for icons
        font_awesome = ImageFont.truetype("fontawesome-free-6.5.1-desktop/otfs/Font Awesome 6 Free-Solid-900.otf", 20)
    except:
        font_large = ImageFont.load_default()
        font_medium = ImageFont.load_default()
        font_small = ImageFont.load_default()
        font_awesome = ImageFont.load_default()
    
    # Determine AQI status based on value
    if aqi_value <= 50:
        aqi_status = "Good"
    elif aqi_value <= 100:
        aqi_status = "Moderate"
    elif aqi_value <= 150:
        aqi_status = "Unhealthy"
    else:
        aqi_status = "Hazardous"
    
    # Draw AQI graph on the left side (3 days of data) - full height with increased top margin
    margin = 5
    top_margin = 15  # Increased top margin
    graph_left = 16 + margin  # 5px margin from left edge
    graph_top = 16 + top_margin   # 15px margin from top edge
    graph_width = 144  # 48px × 3 days = 144px wide graph
    graph_height = 96 - top_margin - margin  # Full height minus top and bottom margins
    
    # Generate sample AQI data for past 3 days (30-minute intervals for external, 40-minute for display)
    import random
    random.seed(42)  # For consistent results
    days = 3
    hours = days * 24  # 72 hours total
    minutes_per_point = 40  # Every 40 minutes for display
    total_points = (hours * 60) // minutes_per_point  # 108 data points
    
    # External data comes every 30 minutes, so we have fewer external data points
    external_interval_minutes = 30
    external_points = (hours * 60) // external_interval_minutes  # 144 external data points
    
    indoor_aqi_data = []
    outdoor_aqi_data = []
    
    # Start with outdoor AQI (hazardous) and show indoor improvement over time
    start_outdoor_aqi = 150 + random.uniform(-10, 10)  # Start around 150 (hazardous)
    start_indoor_aqi = start_outdoor_aqi  # Indoor starts at outdoor level
    
    # Generate external AQI data (every 30 minutes)
    for i in range(external_points):
        # Convert point index to hours (30-minute intervals)
        hours_elapsed = (i * external_interval_minutes) / 60
        
        # Outdoor AQI: Generally rising over time (pollution increasing)
        outdoor_rise = hours_elapsed * 2  # Gradual rise of ~2 AQI per hour
        outdoor_variation = random.uniform(-8, 8)  # Some fluctuation
        outdoor_aqi = max(150, min(200, start_outdoor_aqi + outdoor_rise + outdoor_variation))
        outdoor_aqi_data.append(outdoor_aqi)
    
    # Generate indoor AQI data (every 40 minutes for display)
    for i in range(total_points):
        # Convert point index to hours (40-minute intervals)
        hours_elapsed = (i * minutes_per_point) / 60
        
        # Indoor AQI: Starts at outdoor level, slopes down and plateaus
        if i == 0:
            # First point: indoor matches outdoor
            indoor_aqi = start_indoor_aqi
        else:
            # Subsequent points: indoor improves as purifier works
            target_aqi = aqi_value  # Target is current display value
            time_factor = hours_elapsed / hours  # Progress from start to now
            
            # Use exponential decay to create slope down and plateau effect
            # Fast initial improvement, then levels off
            decay_factor = 0.3  # Controls how quickly it approaches target
            improvement = (start_indoor_aqi - target_aqi) * (1 - (1 - time_factor) ** (1/decay_factor))
            
            # Indoor AQI decreases from outdoor level toward target with plateau
            indoor_aqi = start_indoor_aqi - improvement
            
            # Add some small variation
            indoor_variation = random.uniform(-3, 3)
            indoor_aqi = max(0, min(200, indoor_aqi + indoor_variation))
        
        indoor_aqi_data.append(indoor_aqi)
    
    # Draw graph background
    draw.rectangle([graph_left, graph_top, graph_left + graph_width, graph_top + graph_height], outline='white', width=1)
    
    # Draw tick marks every 12.4 hours (approximately every day)
    tick_interval_hours = 12.4
    tick_interval_points = (tick_interval_hours * 60) // minutes_per_point  # Convert to display points
    
    for tick_num in range(1, int(hours / tick_interval_hours) + 1):
        tick_x = graph_left + (tick_num * tick_interval_points * graph_width) // total_points
        if tick_x <= graph_left + graph_width:
            # Draw vertical tick mark
            draw.line([tick_x, graph_top + graph_height - 3, tick_x, graph_top + graph_height], fill='white', width=1)
            # Draw small horizontal line at bottom
            draw.line([tick_x - 2, graph_top + graph_height, tick_x + 2, graph_top + graph_height], fill='white', width=1)
    
    # Draw indoor AQI line graph (solid line)
    if len(indoor_aqi_data) > 1:
        indoor_points = []
        for i, aqi in enumerate(indoor_aqi_data):
            x = graph_left + (i * graph_width) // (len(indoor_aqi_data) - 1)
            # Scale AQI (0-200) to graph height, with some padding
            y = graph_top + graph_height - 4 - int((aqi / 200) * (graph_height - 8))
            indoor_points.append((x, y))
        
        # Draw the indoor line (solid)
        for i in range(len(indoor_points) - 1):
            draw.line([indoor_points[i], indoor_points[i + 1]], fill='white', width=2)
        
        # Draw indoor data points (filled circles)
        for point in indoor_points:
            draw.ellipse([point[0] - 1, point[1] - 1, point[0] + 1, point[1] + 1], fill='white')
    
    # Draw outdoor AQI line graph (dotted line)
    if len(outdoor_aqi_data) > 1:
        outdoor_points = []
        for i, aqi in enumerate(outdoor_aqi_data):
            x = graph_left + (i * graph_width) // (len(outdoor_aqi_data) - 1)
            # Scale AQI (0-200) to graph height, with some padding
            y = graph_top + graph_height - 4 - int((aqi / 200) * (graph_height - 8))
            outdoor_points.append((x, y))
        
        # Draw the outdoor line (dotted effect using individual dots)
        for i in range(len(outdoor_points) - 1):
            start_x, start_y = outdoor_points[i]
            end_x, end_y = outdoor_points[i + 1]
            # Create dotted effect
            dot_spacing = 3
            total_length = ((end_x - start_x)**2 + (end_y - start_y)**2)**0.5
            num_dots = int(total_length / dot_spacing)
            
            for j in range(num_dots):
                t = j * dot_spacing / total_length
                if t > 1:
                    t = 1
                
                dot_x = start_x + t * (end_x - start_x)
                dot_y = start_y + t * (end_y - start_y)
                
                # Draw small dot
                draw.ellipse([dot_x - 1, dot_y - 1, dot_x + 1, dot_y + 1], fill='white')
        
        # Draw outdoor data points (hollow circles)
        for point in outdoor_points:
            draw.ellipse([point[0] - 1, point[1] - 1, point[0] + 1, point[1] + 1], outline='white', width=1)
    
    # Calculate vertical center of the text area (right side of display)
    text_area_top = top_margin
    text_area_bottom = 96 - margin  # Bottom margin
    text_area_height = text_area_bottom - text_area_top
    text_center_y = text_area_top + text_area_height // 2
    
    # Draw outdoor AQI value (small, above main AQI) - make it hazardous
    outdoor_aqi = int(aqi_value * random.uniform(2.0, 3.0))  # Make outdoor AQI hazardous (150+)
    outdoor_aqi_text = f"Out: {outdoor_aqi}"
    outdoor_bbox = draw.textbbox((0, 0), outdoor_aqi_text, font=font_small)
    outdoor_width = outdoor_bbox[2] - outdoor_bbox[0]
    outdoor_height = outdoor_bbox[3] - outdoor_bbox[1]
    outdoor_x = 16 + (480 - outdoor_width) // 2  # Centered horizontally
    outdoor_y = text_center_y - 20 - outdoor_height // 2  # Above center
    draw.text((outdoor_x, outdoor_y), outdoor_aqi_text, fill='white', font=font_small)
    
    # Draw large indoor AQI value (main focus, centered)
    indoor_aqi_text = f"{aqi_value}"
    indoor_bbox = draw.textbbox((0, 0), indoor_aqi_text, font=font_large)
    indoor_width = indoor_bbox[2] - indoor_bbox[0]
    indoor_height = indoor_bbox[3] - indoor_bbox[1]
    indoor_x = 16 + (480 - indoor_width) // 2  # Centered horizontally
    indoor_y = text_center_y - indoor_height // 2  # Vertically centered
    draw.text((indoor_x, indoor_y), indoor_aqi_text, fill='white', font=font_large)
    
    # Draw AQI status (centered, below main AQI)
    status_bbox = draw.textbbox((0, 0), aqi_status, font=font_medium)
    status_width = status_bbox[2] - status_bbox[0]
    status_height = status_bbox[3] - status_bbox[1]
    status_x = 16 + (480 - status_width) // 2  # Centered horizontally
    status_y = text_center_y + 40 - status_height // 2  # Moved up 10px
    draw.text((status_x, status_y), aqi_status, fill='white', font=font_medium)
    
    # Draw WiFi and fan icons horizontally aligned in top right
    icons_y = 8 + top_margin  # Top area with increased top margin
    icon_spacing = 20  # Space between icons
    
    # WiFi icon (left of fan)
    wifi_icon = "\uf1eb"  # Font Awesome fa-wifi Unicode
    wifi_bbox = draw.textbbox((0, 0), wifi_icon, font=font_awesome)
    wifi_width = wifi_bbox[2] - wifi_bbox[0]
    wifi_x = 496 - 26 - margin - wifi_width - icon_spacing  # Position to the left with margin
    draw.text((wifi_x, icons_y), wifi_icon, fill='white', font=font_awesome)
    
    # Fan icon (right of WiFi)
    fan_icon = "\uf863"  # Font Awesome fa-fan Unicode
    fan_bbox = draw.textbbox((0, 0), fan_icon, font=font_awesome)
    fan_width = fan_bbox[2] - fan_bbox[0]
    fan_x = 496 - 26 - margin - fan_width  # Rightmost position with margin
    draw.text((fan_x, icons_y), fan_icon, fill='white', font=font_awesome)
    
    # Draw fan speed dots below fan icon
    dot_size = 2
    dot_spacing = 3
    max_dots = 5
    fan_center_x = fan_x + fan_width // 2
    dots_start_x = fan_center_x - ((max_dots * dot_size + (max_dots - 1) * dot_spacing) // 2)
    
    for i in range(max_dots):
        dot_x = dots_start_x + (i * (dot_size + dot_spacing))
        if i < fan_speed:
            # Active dots - filled
            draw.ellipse([dot_x, icons_y + 16, dot_x + dot_size, icons_y + 16 + dot_size], fill='white')
        else:
            # Inactive dots - outline only
            draw.ellipse([dot_x, icons_y + 16, dot_x + dot_size, icons_y + 16 + dot_size], outline='white', width=1)
    
    return img

def main():
    """Generate all UI preview images"""
    # Create output directory
    os.makedirs('ui_images', exist_ok=True)
    
    # Generate startup screen preview
    startup_img = create_startup_screen_preview()
    startup_img.save('ui_images/startup_screen_preview.png')
    print("Generated startup_screen_preview.png")
    
    # Generate runtime screen previews with different AQI values
    runtime_configs = [
        (25, 1, "good_aqi"),
        (75, 3, "moderate_aqi"),
        (120, 4, "unhealthy_aqi"),
        (180, 5, "hazardous_aqi")
    ]
    
    for aqi, fan, name in runtime_configs:
        runtime_img = create_runtime_screen_preview(aqi, fan)
        runtime_img.save(f'ui_images/runtime_{name}_preview.png')
        print(f"Generated runtime_{name}_preview.png (AQI: {aqi}, Fan: {fan})")
    
    print("\nAll UI preview images generated successfully!")

if __name__ == "__main__":
    main()
