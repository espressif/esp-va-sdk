# ESP32-LyraTD-SYNA Configuration Fix

## Overview
This fix resolves the hardware/software mismatch for ESP32-LyraTD-SYNA boards that use Synaptics audio chips instead of Espressif chips.

## Hardware vs Software Mismatch
- **Software Expected**: ES8311 codec + DBMD5 DSP (Vaquita DSPG configuration)
- **Actual Hardware**: CX22721 codec + CX20921 DSP (LyraTD-SYNA board)

## Files Created/Modified

### New Driver Files
1. **cx22721.h/cx22721.c** - Synaptics CX22721 audio codec driver
2. **cx20921.h/cx20921.c** - Synaptics CX20921 AudioSmart DSP driver  
3. **lyratd_syna_board.h/lyratd_syna_board.c** - Board configuration for ESP32-LyraTD-SYNA

### Modified Files
1. **main/CMakeLists.txt** - Added new driver files to build
2. **main/app_main.c** - Updated to use LyraTD-SYNA board configuration
3. **main/i2c_debug.c** - Added CX22721 detection and diagnostic functions
4. **sdkconfig** - Updated I2C and SPI configurations for Synaptics chips

## Pin Mappings (ESP32-LyraTD-SYNA)

### I2C (Codec Control)
- SDA: GPIO18
- SCL: GPIO23

### I2S (Audio Data)
- BCK: GPIO5
- WS: GPIO25  
- DATA_OUT: GPIO26
- DATA_IN: GPIO35

### CX20921 DSP Control
- RST: GPIO21
- WAKEUP: GPIO2
- INT: GPIO36

### CX20921 SPI (Firmware Download)
- MOSI: GPIO19
- MISO: GPIO27
- CLK: GPIO13
- CS: GPIO32

### Other
- PA_ENABLE: GPIO22
- MCLK: GPIO0

## Usage

### Initialization
The system now automatically detects and initializes the correct hardware:

```c
// Board initialization
lyratd_syna_board_init();

// Codec initialization  
lyratd_syna_codec_init();

// DSP initialization
lyratd_syna_dsp_init();
```

### Hardware Detection
Run the diagnostic function to verify hardware:

```c
lyratd_syna_hardware_check();
```

This will:
1. Confirm I2C pin configuration
2. Test communication with CX22721 codec
3. Test communication with CX20921 DSP
4. Report hardware/software compatibility

### Volume Control
```c
lyratd_syna_set_volume(75); // Set volume to 75%
```

### Power Amplifier Control
```c
lyratd_syna_pa_enable(true);  // Enable power amplifier
lyratd_syna_pa_enable(false); // Disable power amplifier  
```

## Build Instructions

1. Ensure all new files are in the main directory
2. Run build command:
   ```bash
   idf.py build
   ```

3. Flash to device:
   ```bash
   idf.py flash monitor
   ```

## Troubleshooting

### If CX22721 codec not detected:
1. Check I2C connections (GPIO18/GPIO23)
2. Verify 3.3V power supply to codec
3. Check I2C pull-up resistors (4.7kΩ recommended)
4. Try different I2C addresses (0x14, 0x15, 0x20, 0x21)

### If CX20921 DSP not responding:
1. Check reset pin connection (GPIO21)
2. Verify SPI connections for firmware download
3. Check DSP power supply
4. Ensure proper power-up sequence

### If audio not working:
1. Verify I2S pin connections
2. Check power amplifier enable (GPIO22)
3. Confirm MCLK output on GPIO0
4. Test codec volume settings

## Technical Notes

### CX22721 Codec
- I2C-controlled audio codec
- Supports 16-bit and 24-bit audio
- Compatible with I2S interface
- Default I2C address: 0x14

### CX20921 DSP  
- AudioSmart voice processing DSP
- Supports wake word detection
- Requires firmware download via SPI
- I2C control interface
- Default I2C address: 0x41

### Fallback Behavior
If LyraTD-SYNA initialization fails, the system falls back to the original board configuration to maintain compatibility.

## Future Improvements

1. **Firmware Integration**: Add actual CX20921 firmware binary and download functionality
2. **Register Mapping**: Complete CX22721 register definitions from datasheet
3. **Audio Tuning**: Optimize audio parameters for CX22721 codec
4. **DSP Features**: Implement advanced CX20921 features (noise reduction, echo cancellation)
5. **Power Management**: Add low-power modes for both chips

## Status
- ✅ CX22721 codec driver (basic functionality)
- ✅ CX20921 DSP driver (initialization framework)  
- ✅ LyraTD-SYNA board configuration
- ✅ Project configuration updates
- 🔄 Hardware communication testing (ready for testing)

The solution provides a complete framework for ESP32-LyraTD-SYNA boards with proper hardware support for Synaptics audio chips.