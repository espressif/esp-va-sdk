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

#include <string.h>
#include "esp_log.h"
#include "driver/i2c.h"
#include "cx22721.h"
#include "audio_board.h"

static char *TAG = "CX22721_CODEC";

#define CX_ASSERT(a, format, b, ...) \
    if ((a) != 0) { \
        ESP_LOGE(TAG, format, ##__VA_ARGS__); \
        return b;\
    }

static esp_err_t cx22721_i2c_init(int i2c_port)
{
    int ret;
    i2c_config_t cx22721_i2c_conf = {0};

    ret = audio_board_i2c_pin_config(i2c_port, &cx22721_i2c_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get I2C pin config");
        return ret;
    }

    cx22721_i2c_conf.mode = I2C_MODE_MASTER;
    cx22721_i2c_conf.master.clk_speed = CX22721_I2C_MASTER_SPEED;
    
    ret = i2c_param_config(i2c_port, &cx22721_i2c_conf);
    CX_ASSERT(ret, "I2C config error", ESP_FAIL);
    
    ret = i2c_driver_install(i2c_port, I2C_MODE_MASTER, 0, 0, 0);
    CX_ASSERT(ret, "I2C install error", ESP_FAIL);
    
    ESP_LOGI(TAG, "CX22721 I2C initialized on port %d", i2c_port);
    return ESP_OK;
}

esp_err_t cx22721_write_reg(uint8_t reg_addr, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, CX22721_ADDR << 1 | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "CX22721 Write Reg 0x%02X error: %s", reg_addr, esp_err_to_name(ret));
    }
    
    return ret;
}

esp_err_t cx22721_read_reg(uint8_t reg_addr, uint8_t *data)
{
    if (!data) {
        return ESP_ERR_INVALID_ARG;
    }
    
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    
    // Write register address
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, CX22721_ADDR << 1 | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "CX22721 Write reg addr error: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Read data
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, CX22721_ADDR << 1 | I2C_MASTER_READ, true);
    i2c_master_read_byte(cmd, data, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "CX22721 Read Reg 0x%02X error: %s", reg_addr, esp_err_to_name(ret));
    }
    
    return ret;
}

esp_err_t cx22721_init(media_hal_config_t *media_hal_conf)
{
    if (!media_hal_conf) {
        ESP_LOGE(TAG, "Invalid media hal config");
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;
    int port_num = media_hal_conf->port_num;

    ESP_LOGI(TAG, "Initializing CX22721 codec...");

    // Initialize I2C
    ret = cx22721_i2c_init(port_num);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize I2C for CX22721");
        return ret;
    }

    // Try to communicate with CX22721
    uint8_t test_data;
    ret = cx22721_read_reg(CX22721_REG_POWER_CTRL, &test_data);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to communicate with CX22721 - check I2C connections and address");
        return ret;
    }
    
    ESP_LOGI(TAG, "CX22721 detected, power control register: 0x%02X", test_data);

    // Basic initialization sequence
    // Power up codec
    ret = cx22721_write_reg(CX22721_REG_POWER_CTRL, 
                            CX22721_POWER_ON | CX22721_ADC_POWER_ON | CX22721_DAC_POWER_ON);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to power up CX22721");
        return ret;
    }

    // Set I2S slave mode, 16-bit
    ret = cx22721_write_reg(CX22721_REG_I2S_CTRL, 
                            CX22721_I2S_SLAVE_MODE | CX22721_I2S_16BIT);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure CX22721 I2S");
        return ret;
    }

    // Set default volume (mid-level)
    ret = cx22721_write_reg(CX22721_REG_VOLUME_CTRL, 0x50);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set CX22721 volume");
        return ret;
    }

    ESP_LOGI(TAG, "CX22721 codec initialized successfully");
    return ESP_OK;
}

esp_err_t cx22721_deinit(void)
{
    ESP_LOGI(TAG, "Deinitializing CX22721 codec");
    
    // Power down codec
    esp_err_t ret = cx22721_write_reg(CX22721_REG_POWER_CTRL, 0x00);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to power down CX22721");
    }
    
    // Note: I2C driver is shared, so we don't uninstall it here
    return ret;
}

esp_err_t cx22721_codec_mode_config(media_hal_codec_mode_t mode, media_hal_sel_state_t media_hal_state)
{
    esp_err_t ret = ESP_OK;
    uint8_t power_reg = CX22721_POWER_ON;

    ESP_LOGI(TAG, "CX22721 mode config: mode=%d, state=%d", mode, media_hal_state);

    if (media_hal_state == MEDIA_HAL_START_STATE) {
        switch (mode) {
            case MEDIA_HAL_CODEC_MODE_ENCODE:
                power_reg |= CX22721_ADC_POWER_ON | CX22721_MIC_POWER_ON;
                break;
            case MEDIA_HAL_CODEC_MODE_DECODE:
                power_reg |= CX22721_DAC_POWER_ON;
                break;
            case MEDIA_HAL_CODEC_MODE_BOTH:
                power_reg |= CX22721_ADC_POWER_ON | CX22721_DAC_POWER_ON | CX22721_MIC_POWER_ON;
                break;
            default:
                ESP_LOGE(TAG, "Invalid codec mode");
                return ESP_ERR_INVALID_ARG;
        }
        
        ret = cx22721_write_reg(CX22721_REG_POWER_CTRL, power_reg);
    } else {
        // Stop state - power down
        ret = cx22721_write_reg(CX22721_REG_POWER_CTRL, 0x00);
    }

    return ret;
}

esp_err_t cx22721_i2s_config_set(media_hal_codec_mode_t mode, media_hal_bit_length_t bits_per_sample)
{
    uint8_t i2s_ctrl = CX22721_I2S_SLAVE_MODE;

    ESP_LOGI(TAG, "CX22721 I2S config: mode=%d, bits=%d", mode, bits_per_sample);

    switch (bits_per_sample) {
        case MEDIA_HAL_BIT_LENGTH_16BITS:
            i2s_ctrl |= CX22721_I2S_16BIT;
            break;
        case MEDIA_HAL_BIT_LENGTH_24BITS:
            i2s_ctrl |= CX22721_I2S_24BIT;
            break;
        default:
            ESP_LOGE(TAG, "Unsupported bit length");
            return ESP_ERR_INVALID_ARG;
    }

    return cx22721_write_reg(CX22721_REG_I2S_CTRL, i2s_ctrl);
}

esp_err_t cx22721_set_adc_dac_volume(int mode, int volume)
{
    if (volume < 0 || volume > 100) {
        ESP_LOGE(TAG, "Invalid volume level: %d", volume);
        return ESP_ERR_INVALID_ARG;
    }

    // Convert 0-100 to register value (0x00-0xFF)
    uint8_t vol_reg = (uint8_t)((volume * 255) / 100);
    
    ESP_LOGI(TAG, "Setting CX22721 volume: %d%% (reg=0x%02X)", volume, vol_reg);
    
    return cx22721_write_reg(CX22721_REG_VOLUME_CTRL, vol_reg);
}

int cx22721_get_adc_dac_volume(int mode)
{
    uint8_t vol_reg;
    esp_err_t ret = cx22721_read_reg(CX22721_REG_VOLUME_CTRL, &vol_reg);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read volume register");
        return -1;
    }
    
    // Convert register value to 0-100
    return (int)((vol_reg * 100) / 255);
}

esp_err_t cx22721_set_mute(bool mute)
{
    ESP_LOGI(TAG, "CX22721 mute: %s", mute ? "ON" : "OFF");
    
    if (mute) {
        return cx22721_write_reg(CX22721_REG_VOLUME_CTRL, 0x00);
    } else {
        // Restore default volume
        return cx22721_write_reg(CX22721_REG_VOLUME_CTRL, 0x50);
    }
}

/* Enhanced ASoC compatibility functions */

esp_err_t cx22721_set_dai_format(uint32_t dai_format)
{
    ESP_LOGI(TAG, "Setting DAI format: 0x%x", dai_format);
    
    uint8_t i2s_ctrl = 0;
    
    // Configure audio data format
    if (dai_format & CX22721_DAI_FMT_I2S) {
        i2s_ctrl |= CX22721_I2S_FORMAT_I2S;
        ESP_LOGI(TAG, "Using I2S format");
    } else if (dai_format & CX22721_DAI_FMT_LEFT_J) {
        i2s_ctrl |= CX22721_I2S_FORMAT_LEFT;
        ESP_LOGI(TAG, "Using Left Justified format");
    } else if (dai_format & CX22721_DAI_FMT_RIGHT_J) {
        i2s_ctrl |= CX22721_I2S_FORMAT_RIGHT;
        ESP_LOGI(TAG, "Using Right Justified format");
    }
    
    // Configure master/slave mode
    if (dai_format & CX22721_DAI_FMT_CBM_CFM) {
        i2s_ctrl |= CX22721_I2S_MASTER_MODE;
        ESP_LOGI(TAG, "Codec Master mode (provides BCLK/LRCLK)");
    } else if (dai_format & CX22721_DAI_FMT_CBS_CFS) {
        i2s_ctrl |= CX22721_I2S_SLAVE_MODE;
        ESP_LOGI(TAG, "Codec Slave mode");
    }
    
    return cx22721_write_reg(CX22721_REG_I2S_CTRL, i2s_ctrl);
}

esp_err_t cx22721_set_hw_params(uint32_t sample_rate, uint8_t bit_depth)
{
    ESP_LOGI(TAG, "Setting HW params: %d Hz, %d bits", sample_rate, bit_depth);
    
    esp_err_t ret;
    uint8_t clock_ctrl = 0;
    uint8_t i2s_ctrl_bits = 0;
    
    // Configure sample rate (clock control)
    switch (sample_rate) {
        case 8000:
            clock_ctrl = 0x01;
            break;
        case 16000:
            clock_ctrl = 0x02;
            break;
        case 44100:
            clock_ctrl = 0x04;
            break;
        case 48000:
            clock_ctrl = 0x08;
            break;
        default:
            ESP_LOGE(TAG, "Unsupported sample rate: %d", sample_rate);
            return ESP_ERR_INVALID_ARG;
    }
    
    // Configure bit depth
    switch (bit_depth) {
        case 16:
            i2s_ctrl_bits = CX22721_I2S_16BIT;
            break;
        case 24:
            i2s_ctrl_bits = CX22721_I2S_24BIT;
            break;
        case 32:
            i2s_ctrl_bits = CX22721_I2S_32BIT;
            break;
        default:
            ESP_LOGE(TAG, "Unsupported bit depth: %d", bit_depth);
            return ESP_ERR_INVALID_ARG;
    }
    
    // Apply clock configuration
    ret = cx22721_write_reg(CX22721_REG_CLOCK_CTRL, clock_ctrl);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set clock control");
        return ret;
    }
    
    // Update I2S control register with bit depth
    uint8_t current_i2s_ctrl;
    ret = cx22721_read_reg(CX22721_REG_I2S_CTRL, &current_i2s_ctrl);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read I2S control register");
        return ret;
    }
    
    // Clear bit depth bits and set new ones
    current_i2s_ctrl &= ~(CX22721_I2S_16BIT | CX22721_I2S_24BIT | CX22721_I2S_32BIT);
    current_i2s_ctrl |= i2s_ctrl_bits;
    
    ret = cx22721_write_reg(CX22721_REG_I2S_CTRL, current_i2s_ctrl);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to update I2S control register");
        return ret;
    }
    
    ESP_LOGI(TAG, "HW params configured successfully");
    return ESP_OK;
}

esp_err_t cx22721_audio_enable(bool enable, int stream_type)
{
    ESP_LOGI(TAG, "%s %s stream", 
             enable ? "Enabling" : "Disabling",
             stream_type == 0 ? "playback" : "capture");
    
    uint8_t power_ctrl;
    esp_err_t ret = cx22721_read_reg(CX22721_REG_POWER_CTRL, &power_ctrl);
    if (ret != ESP_OK) {
        return ret;
    }
    
    if (enable) {
        power_ctrl |= CX22721_POWER_ON;
        if (stream_type == 0) {
            power_ctrl |= CX22721_DAC_POWER_ON;
        } else {
            power_ctrl |= CX22721_ADC_POWER_ON;
        }
    } else {
        if (stream_type == 0) {
            power_ctrl &= ~CX22721_DAC_POWER_ON;
        } else {
            power_ctrl &= ~CX22721_ADC_POWER_ON;
        }
        
        // If both ADC and DAC are off, turn off main power
        if (!(power_ctrl & (CX22721_ADC_POWER_ON | CX22721_DAC_POWER_ON))) {
            power_ctrl &= ~CX22721_POWER_ON;
        }
    }
    
    return cx22721_write_reg(CX22721_REG_POWER_CTRL, power_ctrl);
}

esp_err_t cx22721_set_clock_config(bool is_master, uint32_t mclk_freq)
{
    ESP_LOGI(TAG, "Setting clock config: %s mode, MCLK: %d Hz",
             is_master ? "Master" : "Slave", mclk_freq);
    
    uint8_t clock_ctrl;
    esp_err_t ret = cx22721_read_reg(CX22721_REG_CLOCK_CTRL, &clock_ctrl);
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Configure PLL based on MCLK frequency
    if (is_master) {
        clock_ctrl |= CX22721_PLL_POWER_ON;
        
        // Configure PLL multiplier based on MCLK
        if (mclk_freq == 12288000 || mclk_freq == 24576000) {
            // Standard audio frequencies
            clock_ctrl |= 0x10;
        } else {
            ESP_LOGW(TAG, "Non-standard MCLK frequency: %d", mclk_freq);
        }
    }
    
    return cx22721_write_reg(CX22721_REG_CLOCK_CTRL, clock_ctrl);
}