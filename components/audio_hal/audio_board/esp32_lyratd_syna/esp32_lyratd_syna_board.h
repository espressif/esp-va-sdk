/*
 * ESPRESSIF MIT License
 *
 * Copyright (c) 2024 <ESPRESSIF SYSTEMS (SHANGHAI) CO., LTD>
 *
 * Permission is hereby granted for use on all ESPRESSIF SYSTEMS products, in which case,
 * it is free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the Software is furnished
 * to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or
 * substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef __ESP32_LYRATD_SYNA_BOARD_H__
#define __ESP32_LYRATD_SYNA_BOARD_H__

/**
 * @file esp32_lyratd_syna_board.h
 * @brief Board Support Package for ESP32-LyraTD-SYNA Development Board
 * 
 * This board features:
 * - ESP32-WROVER-E module with PSRAM
 * - Synaptics CX22721 Audio Codec (replaces ES8311)
 * - Synaptics CX20921 AudioSmart Voice DSP (replaces DBMD5)
 * - Enhanced ASoC-compatible audio architecture
 * - Standard DMIC configuration per Conexant guidelines
 */

#include "esp_types.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/i2s.h"
#include "driver/spi_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                          ESP32-LyraTD-SYNA Board Info                      */
/* ========================================================================== */
#define BOARD_NAME                      "ESP32-LyraTD-SYNA"
#define BOARD_VENDOR                    "Espressif"
#define BOARD_VERSION                   "V1.2"

/* ========================================================================== */
/*                              GPIO Pin Definitions                          */
/* ========================================================================== */

/* I2C Configuration (Shared by CX22721 codec and CX20921 DSP) */
#define LYRATD_SYNA_I2C_SDA_PIN         GPIO_NUM_18
#define LYRATD_SYNA_I2C_SCL_PIN         GPIO_NUM_23
#define LYRATD_SYNA_I2C_SPEED           100000
#define LYRATD_SYNA_I2C_PORT            I2C_NUM_0

/* I2S Configuration (CX20921 Master -> CX22721 Slave) */
#define LYRATD_SYNA_I2S_BCLK_PIN        GPIO_NUM_5    // Bit Clock (from CX20921)
#define LYRATD_SYNA_I2S_LRCLK_PIN       GPIO_NUM_25   // LR Clock (from CX20921)
#define LYRATD_SYNA_I2S_DOUT_PIN        GPIO_NUM_26   // Data Out (to CX22721)
#define LYRATD_SYNA_I2S_DIN_PIN         GPIO_NUM_35   // Data In (from CX20921)
#define LYRATD_SYNA_I2S_MCLK_PIN        GPIO_NUM_0    // Master Clock

/* CX22721 Audio Codec Control Pins */
#define LYRATD_SYNA_CODEC_ADDR          0x14          // I2C address
#define LYRATD_SYNA_CODEC_PWR_PIN       GPIO_NUM_12   // Power control
#define LYRATD_SYNA_CODEC_RST_PIN       GPIO_NUM_19   // Reset pin

/* CX20921 AudioSmart DSP Control Pins */
#define LYRATD_SYNA_DSP_ADDR            0x41          // I2C address  
#define LYRATD_SYNA_DSP_RST_PIN         GPIO_NUM_21   // Reset pin
#define LYRATD_SYNA_DSP_WAKEUP_PIN      GPIO_NUM_2    // Wake-up pin
#define LYRATD_SYNA_DSP_INT_PIN         GPIO_NUM_36   // Interrupt pin

/* SPI Configuration for CX20921 Firmware Download */
#define LYRATD_SYNA_SPI_MOSI_PIN        GPIO_NUM_19
#define LYRATD_SYNA_SPI_MISO_PIN        GPIO_NUM_27
#define LYRATD_SYNA_SPI_CLK_PIN         GPIO_NUM_13
#define LYRATD_SYNA_SPI_CS_PIN          GPIO_NUM_32
#define LYRATD_SYNA_SPI_HOST            SPI2_HOST
#define LYRATD_SYNA_SPI_SPEED           1000000       // 1 MHz

/* Audio Amplifier Configuration */
#define LYRATD_SYNA_PA_ENABLE_PIN       GPIO_NUM_22   // Power Amplifier Enable
#define LYRATD_SYNA_AMP_CTRL_PIN        GPIO_NUM_21   // Amplifier Control

/* LED Configuration */
#define LYRATD_SYNA_LED_1_PIN           GPIO_NUM_22   // LED Ring or Status
#define LYRATD_SYNA_LED_2_PIN           GPIO_NUM_23   // Additional LED
#define LYRATD_SYNA_LED_NUM             12            // Number of LEDs in ring

/* Button Configuration */
#define LYRATD_SYNA_BTN_REC_PIN         GPIO_NUM_36   // Record button
#define LYRATD_SYNA_BTN_MODE_PIN        GPIO_NUM_39   // Mode button  
#define LYRATD_SYNA_BTN_PLAY_PIN        GPIO_NUM_0    // Play button
#define LYRATD_SYNA_BTN_SET_PIN         GPIO_NUM_4    // Set button
#define LYRATD_SYNA_BTN_VOL_UP_PIN      GPIO_NUM_16   // Volume Up
#define LYRATD_SYNA_BTN_VOL_DN_PIN      GPIO_NUM_17   // Volume Down

/* ========================================================================== */
/*                            Audio Configuration                             */
/* ========================================================================== */

/* Audio Specifications */
#define LYRATD_SYNA_DEFAULT_SAMPLE_RATE 16000         // Optimized for voice
#define LYRATD_SYNA_DEFAULT_BITS        I2S_BITS_PER_SAMPLE_32BIT
#define LYRATD_SYNA_DEFAULT_CHANNELS    2             // Stereo
#define LYRATD_SYNA_MIC_CHANNELS        2             // 2-mic array (CX20921)

/* I2S Port Configuration */
#define LYRATD_SYNA_I2S_NUM             I2S_NUM_0     // I2S port number

/* Audio Buffer Configuration */
#define LYRATD_SYNA_DMA_BUF_COUNT       5
#define LYRATD_SYNA_DMA_BUF_LEN         600

/* ========================================================================== */
/*                         Board Hardware Capabilities                        */
/* ========================================================================== */

/* Audio Processing Features */
#define LYRATD_SYNA_SUPPORT_DMIC        1             // Digital microphone support
#define LYRATD_SYNA_SUPPORT_WAKEWORD    1             // Wake word detection
#define LYRATD_SYNA_SUPPORT_AEC         1             // Acoustic Echo Cancellation
#define LYRATD_SYNA_SUPPORT_NS          1             // Noise Suppression
#define LYRATD_SYNA_SUPPORT_AGC         1             // Automatic Gain Control

/* Codec Capabilities */
#define LYRATD_SYNA_ADC_CHANNELS        2             // CX22721 ADC channels
#define LYRATD_SYNA_DAC_CHANNELS        2             // CX22721 DAC channels
#define LYRATD_SYNA_MAX_SAMPLE_RATE     48000         // Maximum sample rate
#define LYRATD_SYNA_MIN_SAMPLE_RATE     8000          // Minimum sample rate

/* DSP Capabilities */ 
#define LYRATD_SYNA_DSP_CHANNELS        2             // CX20921 processing channels
#define LYRATD_SYNA_DSP_CORES           2             // Dual-core DSP
#define LYRATD_SYNA_MIC_ARRAY_SIZE      2             // 2-microphone array

/* ========================================================================== */
/*                           Function Prototypes                             */
/* ========================================================================== */

/**
 * @brief Initialize ESP32-LyraTD-SYNA board
 * 
 * @return ESP_OK on success, error code on failure
 */
esp_err_t esp32_lyratd_syna_board_init(void);

/**
 * @brief Deinitialize ESP32-LyraTD-SYNA board
 * 
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_board_deinit(void);

/**
 * @brief Get board information
 * 
 * @return Pointer to board info structure
 */
const char* esp32_lyratd_syna_get_board_name(void);

/**
 * @brief Initialize I2C bus for audio components
 * 
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_i2c_init(void);

/**
 * @brief Initialize I2S interface 
 * 
 * @param i2s_config I2S configuration structure
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_i2s_init(i2s_config_t *i2s_config);

/**
 * @brief Initialize GPIO pins for board control
 * 
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_gpio_init(void);

/**
 * @brief Control power amplifier
 * 
 * @param enable True to enable, false to disable
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_pa_power(bool enable);

/**
 * @brief Control codec power
 * 
 * @param enable True to enable, false to disable  
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_codec_power(bool enable);

/**
 * @brief Reset DSP
 * 
 * @return ESP_OK on success
 */
esp_err_t esp32_lyratd_syna_dsp_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* __ESP32_LYRATD_SYNA_BOARD_H__ */