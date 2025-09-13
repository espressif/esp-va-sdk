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
 *
 * Enhanced Audio Architecture for ESP32-LyraTD-SYNA:
 * - CX20921 configured as DMIC device per Conexant CX2092X porting guide
 * - CX22721 codec with ASoC-compatible DAI format support
 * - Standard I2S Master/Slave configuration (CX20921 master, CX22721 slave)
 * - Follows Linux ASoC architecture patterns for better compatibility
 */

#ifndef __LYRATD_SYNA_BOARD_H__
#define __LYRATD_SYNA_BOARD_H__

#include <esp_types.h>
#include <driver/i2c.h>
#include <driver/i2s.h>
#include <driver/gpio.h>
#include "cx22721.h"
#include "cx20921.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ESP32-LyraTD-SYNA Board Pin Definitions */

/* I2C Configuration */
#define LYRATD_SYNA_I2C_SDA_PIN         GPIO_NUM_18
#define LYRATD_SYNA_I2C_SCL_PIN         GPIO_NUM_23

/* I2S Configuration */
#define LYRATD_SYNA_I2S_BCK_PIN         GPIO_NUM_5
#define LYRATD_SYNA_I2S_WS_PIN          GPIO_NUM_25  
#define LYRATD_SYNA_I2S_DATA_OUT_PIN    GPIO_NUM_26
#define LYRATD_SYNA_I2S_DATA_IN_PIN     GPIO_NUM_35

/* CX20921 DSP Pins */
#define LYRATD_SYNA_DSP_RST_PIN         GPIO_NUM_21
#define LYRATD_SYNA_DSP_WAKEUP_PIN      GPIO_NUM_2
#define LYRATD_SYNA_DSP_INT_PIN         GPIO_NUM_36

/* CX20921 SPI Pins (for firmware download) */
#define LYRATD_SYNA_SPI_MOSI_PIN        GPIO_NUM_19
#define LYRATD_SYNA_SPI_MISO_PIN        GPIO_NUM_27
#define LYRATD_SYNA_SPI_CLK_PIN         GPIO_NUM_13
#define LYRATD_SYNA_SPI_CS_PIN          GPIO_NUM_32

/* Other Board Pins */
#define LYRATD_SYNA_PA_ENABLE_PIN       GPIO_NUM_22  // Power amplifier enable

/* Audio Configuration */
#define LYRATD_SYNA_DEFAULT_SAMPLE_RATE 48000
#define LYRATD_SYNA_DEFAULT_CHANNELS    2
#define LYRATD_SYNA_DEFAULT_BITS        16

/**
 * @brief Initialize ESP32-LyraTD-SYNA board
 * 
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_board_init(void);

/**
 * @brief Deinitialize ESP32-LyraTD-SYNA board
 * 
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_board_deinit(void);

/**
 * @brief Get I2C pin configuration for LyraTD-SYNA
 * 
 * @param port_num I2C port number
 * @param i2c_config Pointer to I2C configuration structure
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_i2c_pin_config(int port_num, i2c_config_t *i2c_config);

/**
 * @brief Get I2S pin configuration for LyraTD-SYNA
 * 
 * @param port_num I2S port number  
 * @param i2s_pin Pointer to I2S pin configuration structure
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_i2s_pin_config(int port_num, i2s_pin_config_t *i2s_pin);

/**
 * @brief Get default I2S configuration for LyraTD-SYNA
 * 
 * @param i2s_config Pointer to I2S configuration structure
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_i2s_init_default(i2s_config_t *i2s_config);

/**
 * @brief Initialize CX22721 codec on LyraTD-SYNA board
 * 
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_codec_init(void);

/**
 * @brief Initialize CX20921 DSP on LyraTD-SYNA board
 * 
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_dsp_init(void);

/**
 * @brief Set codec volume
 * 
 * @param volume Volume level (0-100)
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_set_volume(int volume);

/**
 * @brief Enable/disable power amplifier
 * 
 * @param enable True to enable, false to disable
 * @return ESP_OK on success
 */
esp_err_t lyratd_syna_pa_enable(bool enable);

#ifdef __cplusplus
}
#endif

#endif /* __LYRATD_SYNA_BOARD_H__ */