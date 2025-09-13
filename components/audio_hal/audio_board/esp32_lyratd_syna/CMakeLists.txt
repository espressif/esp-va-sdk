# ESP32-LyraTD-SYNA Audio Board Component
# 
# This component provides board support package (BSP) for ESP32-LyraTD-SYNA
# development board with CX22721 codec and CX20921 DSP.

set(COMPONENT_SRCS 
    "esp32_lyratd_syna_board.c"
    "audio_board.c"
)

set(COMPONENT_ADD_INCLUDEDIRS 
    "."
)

set(COMPONENT_REQUIRES 
    "driver" 
    "esp_common"
    "audio_hal"
    "media_hal"
)

set(COMPONENT_PRIV_REQUIRES 
    "freertos"
    "esp_system"
)

# Register component
register_component()

# Add component-specific compile definitions
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    -DAUDIO_BOARD_ESP32_LYRATD_SYNA=1
    -DBOARD_NAME="ESP32-LyraTD-SYNA"
    -DBOARD_VENDOR="Espressif"
)

# Add conditional compilation based on Kconfig
if(CONFIG_ESP32_LYRATD_SYNA_CODEC_CX22721)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        -DCODEC_CX22721_ENABLED=1
        -DCODEC_I2C_ADDR=${CONFIG_ESP32_LYRATD_SYNA_CODEC_I2C_ADDR}
    )
endif()

if(CONFIG_ESP32_LYRATD_SYNA_DSP_CX20921)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        -DDSP_CX20921_ENABLED=1
        -DDSP_I2C_ADDR=${CONFIG_ESP32_LYRATD_SYNA_DSP_I2C_ADDR}
    )
endif()

if(CONFIG_ESP32_LYRATD_SYNA_DSP_DMIC_MODE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        -DDSP_DMIC_MODE_ENABLED=1
    )
endif()

if(CONFIG_ESP32_LYRATD_SYNA_DSP_WAKEWORD)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        -DWAKEWORD_DETECTION_ENABLED=1
    )
endif()

# GPIO Pin definitions from Kconfig
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    -DI2C_SDA_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2C_SDA_PIN}
    -DI2C_SCL_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2C_SCL_PIN}
    -DI2S_BCLK_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2S_BCLK_PIN}
    -DI2S_LRCLK_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2S_LRCLK_PIN}
    -DI2S_DOUT_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2S_DOUT_PIN}
    -DI2S_DIN_PIN=${CONFIG_ESP32_LYRATD_SYNA_I2S_DIN_PIN}
    -DPA_ENABLE_PIN=${CONFIG_ESP32_LYRATD_SYNA_PA_ENABLE_PIN}
    -DCODEC_PWR_PIN=${CONFIG_ESP32_LYRATD_SYNA_CODEC_PWR_PIN}
    -DDSP_RST_PIN=${CONFIG_ESP32_LYRATD_SYNA_DSP_RST_PIN}
    -DDSP_WAKEUP_PIN=${CONFIG_ESP32_LYRATD_SYNA_DSP_WAKEUP_PIN}
)

# I2S Configuration from Kconfig
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    -DDEFAULT_SAMPLE_RATE=${CONFIG_ESP32_LYRATD_SYNA_I2S_SAMPLE_RATE}
    -DDEFAULT_CHANNELS=${CONFIG_ESP32_LYRATD_SYNA_I2S_CHANNELS}
)

# Set bit depth based on Kconfig choice
if(CONFIG_ESP32_LYRATD_SYNA_I2S_BITS_16)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE -DDEFAULT_BIT_DEPTH=16)
elseif(CONFIG_ESP32_LYRATD_SYNA_I2S_BITS_24)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE -DDEFAULT_BIT_DEPTH=24)
elseif(CONFIG_ESP32_LYRATD_SYNA_I2S_BITS_32)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE -DDEFAULT_BIT_DEPTH=32)
endif()

# LED Configuration
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    -DLED_NUM=${CONFIG_ESP32_LYRATD_SYNA_LED_NUM}
)