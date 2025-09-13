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
 * CONNECTION WITH SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */

#ifndef __CX20921_H__
#define __CX20921_H__

#include "esp_types.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* CX20921 AudioSmart Voice Input Processor 
 * Based on Conexant CX2092X porting guide - operates as DMIC device
 * Acts as I2S Master providing bit clock and frame sync
 */
#define CX20921_I2C_ADDR        0x41  // Default I2C address for CX20921
#define CX20921_I2C_SPEED       100000

/* GPIO Pin Definitions (ESP32-LyraTD-SYNA specific) */
#define CX20921_RST_PIN         GPIO_NUM_21  // Reset pin
#define CX20921_WAKEUP_PIN      GPIO_NUM_2   // GPIO wake-up pin
#define CX20921_INT_PIN         GPIO_NUM_36  // Interrupt pin

/* SPI Configuration for firmware download */
#define CX20921_SPI_MOSI        GPIO_NUM_19
#define CX20921_SPI_MISO        GPIO_NUM_27  
#define CX20921_SPI_CLK         GPIO_NUM_13
#define CX20921_SPI_CS          GPIO_NUM_32

/* CX20921 Specifications (per Conexant guide):
 * - I2S interface (as master)
 * - I2C control interface  
 * - 2-microphone input (CX20921) / 4-microphone (CX20924)
 * - GPIO wake-up pin
 * - Dual core 32-bits hardware DSP
 * - Firmware configures I2S format automatically
 */

/* Standard ASoC DAI Format Configuration (per Conexant guide)
 * CX20921/20924 must be configured as I2S master
 * Format: SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_CBM_CFM | SND_SOC_DAIFMT_NB_NF
 */
#define CX20921_DAI_FORMAT_I2S          (1 << 0)  // I2S mode
#define CX20921_DAI_FORMAT_CBM_CFM      (1 << 1)  // CX20921 is I2S master  
#define CX20921_DAI_FORMAT_NB_NF        (1 << 2)  // Normal bit clock + frame sync

/* CX20921 DMIC Device Configuration */
#define CX20921_DMIC_CHANNELS           2         // 2-microphone input
#define CX20921_SAMPLE_RATE_DEFAULT     16000     // Default sample rate
#define CX20921_SAMPLE_RATE_MAX         48000     // Maximum sample rate
#define CX20921_BIT_DEPTH_DEFAULT       32        // 32-bit samples

/* CX20921 Commands (placeholder - need actual command set) */
#define CX20921_CMD_RESET       0x01
#define CX20921_CMD_BOOT        0x02
#define CX20921_CMD_STATUS      0x03
#define CX20921_CMD_AUDIO_CFG   0x04

/* DSP States */
typedef enum {
    CX20921_STATE_RESET = 0,
    CX20921_STATE_BOOT,
    CX20921_STATE_IDLE,
    CX20921_STATE_ACTIVE,
    CX20921_STATE_ERROR
} cx20921_state_t;

/* DSP Configuration Structure */
typedef struct {
    gpio_num_t rst_pin;
    gpio_num_t wakeup_pin;
    gpio_num_t int_pin;
    int spi_host;
    gpio_num_t spi_mosi;
    gpio_num_t spi_miso;
    gpio_num_t spi_clk;
    gpio_num_t spi_cs;
    uint32_t spi_speed;
    bool enable_wakeword;
    int sample_rate;
} cx20921_config_t;

/**
 * @brief Initialize CX20921 AudioSmart DSP
 * 
 * @param config DSP configuration
 * @return ESP_OK on success
 */
esp_err_t cx20921_init(cx20921_config_t *config);

/**
 * @brief Deinitialize CX20921 DSP
 * 
 * @return ESP_OK on success  
 */
esp_err_t cx20921_deinit(void);

/**
 * @brief Reset CX20921 DSP
 * 
 * @return ESP_OK on success
 */
esp_err_t cx20921_reset(void);

/**
 * @brief Boot CX20921 DSP with firmware
 * 
 * @param firmware_data Firmware binary data
 * @param firmware_size Size of firmware in bytes
 * @return ESP_OK on success
 */
esp_err_t cx20921_boot_firmware(const uint8_t *firmware_data, size_t firmware_size);

/**
 * @brief Get CX20921 DSP status
 * 
 * @return Current DSP state
 */
cx20921_state_t cx20921_get_state(void);

/**
 * @brief Configure audio settings
 * 
 * @param sample_rate Audio sample rate
 * @param channels Number of audio channels
 * @return ESP_OK on success
 */
esp_err_t cx20921_configure_audio(int sample_rate, int channels);

/**
 * @brief Enable/disable wake word detection
 * 
 * @param enable True to enable, false to disable
 * @return ESP_OK on success
 */
esp_err_t cx20921_set_wake_word_detection(bool enable);

/**
 * @brief Initialize CX20921 as DMIC device (per Conexant guide)
 * CX20921 acts as I2S master providing bit clock and frame sync
 * 
 * @param config DMIC configuration
 * @return ESP_OK on success
 */
esp_err_t cx20921_dmic_init(cx20921_config_t *config);

/**
 * @brief Configure DMIC sample rate
 * 
 * @param sample_rate Target sample rate (16kHz, 48kHz supported)
 * @return ESP_OK on success
 */
esp_err_t cx20921_dmic_set_sample_rate(uint32_t sample_rate);

/**
 * @brief Enable/disable DMIC capture
 * 
 * @param enable True to start capture, false to stop
 * @return ESP_OK on success
 */
esp_err_t cx20921_dmic_enable(bool enable);

/**
 * @brief Check if DMIC is ready for capture
 * 
 * @return True if ready, false otherwise
 */
bool cx20921_dmic_is_ready(void);
esp_err_t cx20921_set_wakeword_detection(bool enable);

/**
 * @brief Send command to CX20921 via I2C
 * 
 * @param cmd Command byte
 * @param data Data buffer  
 * @param len Data length
 * @return ESP_OK on success
 */
esp_err_t cx20921_send_command(uint8_t cmd, const uint8_t *data, size_t len);

/**
 * @brief Read data from CX20921 via I2C
 * 
 * @param data Buffer to store read data
 * @param len Number of bytes to read
 * @return ESP_OK on success
 */
esp_err_t cx20921_read_data(uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* __CX20921_H__ */