#!/bin/bash

# ESP32-LyraTD-SYNA Board Configuration Script
# This script helps quickly configure a project to use ESP32-LyraTD-SYNA board

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(pwd)"

echo "ESP32-LyraTD-SYNA Board Configuration Script"
echo "============================================"

# Check if we're in a valid ESP-IDF project
if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: Not in an ESP-IDF project directory"
    echo "Please run this script from your project root directory"
    exit 1
fi

echo "Configuring project for ESP32-LyraTD-SYNA board..."

# Copy default configuration
if [ -f "${SCRIPT_DIR}/sdkconfig.defaults" ]; then
    echo "Copying default SDK configuration..."
    cp "${SCRIPT_DIR}/sdkconfig.defaults" "${PROJECT_DIR}/"
    echo "✓ sdkconfig.defaults copied"
else
    echo "Warning: sdkconfig.defaults not found"
fi

# Update CMakeLists.txt to include audio board
if grep -q "AUDIO_BOARD" CMakeLists.txt; then
    echo "Updating existing AUDIO_BOARD setting..."
    sed -i 's/set(AUDIO_BOARD .*/set(AUDIO_BOARD "esp32_lyratd_syna")/' CMakeLists.txt
else
    echo "Adding AUDIO_BOARD setting to CMakeLists.txt..."
    # Insert after cmake_minimum_required
    sed -i '/cmake_minimum_required/a\\nset(AUDIO_BOARD "esp32_lyratd_syna")' CMakeLists.txt
fi

# Create main component update suggestion
echo ""
echo "Configuration complete! Next steps:"
echo ""
echo "1. Clean and reconfigure project:"
echo "   idf.py fullclean"
echo "   idf.py menuconfig"
echo ""
echo "2. In menuconfig, navigate to:"
echo "   Audio HAL -> Audio Board -> Select ESP32-LyraTD-SYNA"
echo ""
echo "3. Update your main.c to use the board API:"
echo "   #include \"audio_board.h\""
echo "   #include \"esp32_lyratd_syna_board.h\""
echo ""
echo "4. Initialize in app_main():"
echo "   ESP_ERROR_CHECK(audio_board_init());"
echo ""
echo "5. Build and flash:"
echo "   idf.py build"
echo "   idf.py flash monitor"
echo ""

# Check if example main.c exists and offer to update it
if [ -f "main/app_main.c" ] || [ -f "main/main.c" ]; then
    echo "Found main source file. Would you like to add board initialization code? (y/n)"
    read -r response
    if [[ "$response" =~ ^[Yy]$ ]]; then
        MAIN_FILE=""
        if [ -f "main/app_main.c" ]; then
            MAIN_FILE="main/app_main.c"
        elif [ -f "main/main.c" ]; then
            MAIN_FILE="main/main.c"
        fi
        
        if [ -n "$MAIN_FILE" ]; then
            # Check if includes already exist
            if ! grep -q "audio_board.h" "$MAIN_FILE"; then
                # Add includes after existing includes
                sed -i '/^#include/a #include "audio_board.h"\n#include "esp32_lyratd_syna_board.h"' "$MAIN_FILE"
            fi
            
            # Add board initialization in app_main
            if ! grep -q "audio_board_init" "$MAIN_FILE"; then
                sed -i '/app_main/,/^{/a\\n    // Initialize ESP32-LyraTD-SYNA board\n    ESP_ERROR_CHECK(audio_board_init());\n    ESP_LOGI("MAIN", "Board: %s", esp32_lyratd_syna_get_board_name());' "$MAIN_FILE"
            fi
            echo "✓ Updated $MAIN_FILE with board initialization"
        fi
    fi
fi

echo ""
echo "ESP32-LyraTD-SYNA board configuration completed successfully!"
echo "Happy coding! 🎉"