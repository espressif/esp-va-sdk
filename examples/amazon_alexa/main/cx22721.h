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
 */

#ifndef __CX22721_H__
#define __CX22721_H__

#include "esp_types.h"
#include "driver/i2c.h"
#include "media_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* CX22721 I2C Address */
#define CX22721_ADDR 0x14  // Default I2C address for CX22721

/* CX22721 Register Definitions */
/* Enhanced for ASoC compatibility and standard audio formats */
#define CX22721_REG_POWER_CTRL      0x00
#define CX22721_REG_CLOCK_CTRL      0x01
#define CX22721_REG_I2S_CTRL        0x02
#define CX22721_REG_ADC_CTRL        0x03
#define CX22721_REG_DAC_CTRL        0x04
#define CX22721_REG_VOLUME_CTRL     0x05
#define CX22721_REG_MIC_CTRL        0x06
#define CX22721_REG_GPIO_CTRL       0x07
#define CX22721_REG_STATUS          0x08
#define CX22721_REG_INTERRUPT       0x09

/* Power Control Register bits */
#define CX22721_POWER_ON            0x01
#define CX22721_ADC_POWER_ON        0x02
#define CX22721_DAC_POWER_ON        0x04
#define CX22721_MIC_POWER_ON        0x08
#define CX22721_PLL_POWER_ON        0x10
#define CX22721_VREF_POWER_ON       0x20

/* I2S Control Register bits - ASoC compatible */
#define CX22721_I2S_SLAVE_MODE      0x00
#define CX22721_I2S_MASTER_MODE     0x01
#define CX22721_I2S_FORMAT_I2S      0x00  // Standard I2S format
#define CX22721_I2S_FORMAT_LEFT     0x02  // Left justified
#define CX22721_I2S_FORMAT_RIGHT    0x04  // Right justified
#define CX22721_I2S_16BIT           0x00
#define CX22721_I2S_24BIT           0x08
#define CX22721_I2S_32BIT           0x10

/* ASoC DAI Format Support (matching Linux ASoC standards) */
#define CX22721_DAI_FMT_I2S         (1 << 0)
#define CX22721_DAI_FMT_RIGHT_J     (1 << 1)  
#define CX22721_DAI_FMT_LEFT_J      (1 << 2)
#define CX22721_DAI_FMT_CBM_CFM     (1 << 3)  // Codec bit/frame master
#define CX22721_DAI_FMT_CBS_CFS     (1 << 4)  // Codec bit/frame slave
#define CX22721_DAI_FMT_NB_NF       (1 << 5)  // Normal bit/frame clock
#define CX22721_DAI_FMT_IB_IF       (1 << 6)  // Inverted bit/frame clock

/* Default I2C speed for CX22721 */
#define CX22721_I2C_MASTER_SPEED    100000

/**
 * @brief Initialize CX22721 codec
 * 
 * @param media_hal_conf Configuration structure
 * @return ESP_OK on success
 */
esp_err_t cx22721_init(media_hal_config_t *media_hal_conf);

/**
 * @brief Set DAI format for ASoC compatibility
 * Supports standard ASoC format combinations per Conexant guide
 * 
 * @param dai_format DAI format flags (e.g., CX22721_DAI_FMT_I2S | CX22721_DAI_FMT_CBS_CFS)
 * @return ESP_OK on success
 */
esp_err_t cx22721_set_dai_format(uint32_t dai_format);

/**
 * @brief Configure sample rate and bit depth
 * 
 * @param sample_rate Sample rate in Hz (8000, 16000, 44100, 48000)
 * @param bit_depth Bit depth (16, 24, 32)
 * @return ESP_OK on success
 */
esp_err_t cx22721_set_hw_params(uint32_t sample_rate, uint8_t bit_depth);

/**
 * @brief Start/stop audio stream
 * 
 * @param enable True to start, false to stop
 * @param stream_type 0=playback, 1=capture
 * @return ESP_OK on success
 */
esp_err_t cx22721_audio_enable(bool enable, int stream_type);

/**
 * @brief Set clock configuration for master/slave mode
 * 
 * @param is_master True for master mode, false for slave
 * @param mclk_freq Master clock frequency
 * @return ESP_OK on success
 */
esp_err_t cx22721_set_clock_config(bool is_master, uint32_t mclk_freq);

/**
 * @brief Deinitialize CX22721 codec
 * 
 * @return ESP_OK on success
 */
esp_err_t cx22721_deinit(void);

/**
 * @brief Set CX22721 codec mode
 * 
 * @param mode Codec mode (encode/decode/both)
 * @param media_hal_state State (start/stop)
 * @return ESP_OK on success
 */
esp_err_t cx22721_codec_mode_config(media_hal_codec_mode_t mode, media_hal_sel_state_t media_hal_state);

/**
 * @brief Set CX22721 I2S configuration
 * 
 * @param mode I2S mode
 * @param bits_per_sample Bits per sample
 * @return ESP_OK on success
 */
esp_err_t cx22721_i2s_config_set(media_hal_codec_mode_t mode, media_hal_bit_length_t bits_per_sample);

/**
 * @brief Set CX22721 volume
 * 
 * @param mode Volume mode
 * @param volume Volume level (0-100)
 * @return ESP_OK on success
 */
esp_err_t cx22721_set_adc_dac_volume(int mode, int volume);

/**
 * @brief Get CX22721 volume
 * 
 * @param mode Volume mode
 * @return Volume level or error code
 */
int cx22721_get_adc_dac_volume(int mode);

/**
 * @brief Set CX22721 mute state
 * 
 * @param mute True to mute, false to unmute
 * @return ESP_OK on success
 */
esp_err_t cx22721_set_mute(bool mute);

/**
 * @brief Write register to CX22721
 * 
 * @param reg_addr Register address
 * @param data Data to write
 * @return ESP_OK on success
 */
esp_err_t cx22721_write_reg(uint8_t reg_addr, uint8_t data);

/**
 * @brief Read register from CX22721
 * 
 * @param reg_addr Register address
 * @param data Pointer to store read data
 * @return ESP_OK on success
 */
esp_err_t cx22721_read_reg(uint8_t reg_addr, uint8_t *data);

#ifdef __cplusplus
}
#endif

#endif /* __CX22721_H__ */