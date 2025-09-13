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

#include <string.h>
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/i2s.h"
#include "esp32_lyratd_syna_board.h"

static const char *TAG = "ESP32_LYRATD_SYNA";

static bool g_board_initialized = false;

esp_err_t esp32_lyratd_syna_board_init(void)
{
    if (g_board_initialized) {
        ESP_LOGI(TAG, "Board already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing %s board...", BOARD_NAME);

    esp_err_t ret;

    // Initialize GPIO pins
    ret = esp32_lyratd_syna_gpio_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize GPIO");
        return ret;
    }

    // Initialize I2C bus
    ret = esp32_lyratd_syna_i2c_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize I2C");
        return ret;
    }

    // Power up codec
    ret = esp32_lyratd_syna_codec_power(true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to power up codec");
        return ret;
    }

    // Reset DSP
    ret = esp32_lyratd_syna_dsp_reset();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to reset DSP");
        return ret;
    }

    g_board_initialized = true;
    ESP_LOGI(TAG, "%s board initialization complete", BOARD_NAME);

    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_board_deinit(void)
{
    if (!g_board_initialized) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Deinitializing %s board", BOARD_NAME);

    // Power down components
    esp32_lyratd_syna_pa_power(false);
    esp32_lyratd_syna_codec_power(false);

    // Deinitialize I2C
    i2c_driver_delete(LYRATD_SYNA_I2C_PORT);

    g_board_initialized = false;
    ESP_LOGI(TAG, "%s board deinitialized", BOARD_NAME);

    return ESP_OK;
}

const char* esp32_lyratd_syna_get_board_name(void)
{
    return BOARD_NAME;
}

esp_err_t esp32_lyratd_syna_i2c_init(void)
{
    ESP_LOGI(TAG, "Initializing I2C bus (SDA: %d, SCL: %d)", 
             LYRATD_SYNA_I2C_SDA_PIN, LYRATD_SYNA_I2C_SCL_PIN);

    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = LYRATD_SYNA_I2C_SDA_PIN,
        .scl_io_num = LYRATD_SYNA_I2C_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = LYRATD_SYNA_I2C_SPEED,
    };

    esp_err_t ret = i2c_param_config(LYRATD_SYNA_I2C_PORT, &i2c_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure I2C parameters");
        return ret;
    }

    ret = i2c_driver_install(LYRATD_SYNA_I2C_PORT, i2c_config.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to install I2C driver");
        return ret;
    }

    ESP_LOGI(TAG, "I2C initialized successfully");
    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_i2s_init(i2s_config_t *i2s_config)
{
    ESP_LOGI(TAG, "Initializing I2S interface");

    if (!i2s_config) {
        // Use default configuration optimized for ESP32-LyraTD-SYNA
        static i2s_config_t default_config = {
            .mode = I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX,
            .sample_rate = LYRATD_SYNA_DEFAULT_SAMPLE_RATE,
            .bits_per_sample = LYRATD_SYNA_DEFAULT_BITS,
            .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
            .communication_format = I2S_COMM_FORMAT_STAND_I2S,
            .dma_buf_count = LYRATD_SYNA_DMA_BUF_COUNT,
            .dma_buf_len = LYRATD_SYNA_DMA_BUF_LEN,
            .use_apll = false,
            .tx_desc_auto_clear = true,
            .intr_alloc_flags = 0,
        };
        i2s_config = &default_config;
    }

    esp_err_t ret = i2s_driver_install(LYRATD_SYNA_I2S_NUM, i2s_config, 0, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to install I2S driver");
        return ret;
    }

    i2s_pin_config_t pin_config = {
        .bck_io_num = LYRATD_SYNA_I2S_BCLK_PIN,
        .ws_io_num = LYRATD_SYNA_I2S_LRCLK_PIN,
        .data_out_num = LYRATD_SYNA_I2S_DOUT_PIN,
        .data_in_num = LYRATD_SYNA_I2S_DIN_PIN,
        .mck_io_num = LYRATD_SYNA_I2S_MCLK_PIN,
    };

    ret = i2s_set_pin(LYRATD_SYNA_I2S_NUM, &pin_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set I2S pins");
        i2s_driver_uninstall(LYRATD_SYNA_I2S_NUM);
        return ret;
    }

    ESP_LOGI(TAG, "I2S initialized successfully");
    ESP_LOGI(TAG, "- Sample Rate: %d Hz", i2s_config->sample_rate);
    ESP_LOGI(TAG, "- Bit Depth: %d bits", (int)i2s_config->bits_per_sample);
    ESP_LOGI(TAG, "- Channels: %d", LYRATD_SYNA_DEFAULT_CHANNELS);

    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_gpio_init(void)
{
    ESP_LOGI(TAG, "Initializing GPIO pins");

    gpio_config_t io_conf = {0};

    // Configure power amplifier enable pin
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_PA_ENABLE_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    gpio_config(&io_conf);
    gpio_set_level(LYRATD_SYNA_PA_ENABLE_PIN, 0);  // Initially disabled

    // Configure codec power pin
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_CODEC_PWR_PIN);
    gpio_config(&io_conf);
    gpio_set_level(LYRATD_SYNA_CODEC_PWR_PIN, 0);  // Initially powered down

    // Configure codec reset pin
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_CODEC_RST_PIN);
    gpio_config(&io_conf);
    gpio_set_level(LYRATD_SYNA_CODEC_RST_PIN, 1);  // Keep out of reset

    // Configure DSP reset pin
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_DSP_RST_PIN);
    gpio_config(&io_conf);
    gpio_set_level(LYRATD_SYNA_DSP_RST_PIN, 1);    // Keep out of reset

    // Configure DSP wake-up pin
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_DSP_WAKEUP_PIN);
    gpio_config(&io_conf);
    gpio_set_level(LYRATD_SYNA_DSP_WAKEUP_PIN, 0); // Initially inactive

    // Configure button pins as inputs
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = 1;
    io_conf.pin_bit_mask = (1ULL << LYRATD_SYNA_BTN_REC_PIN) |
                           (1ULL << LYRATD_SYNA_BTN_MODE_PIN) |
                           (1ULL << LYRATD_SYNA_BTN_PLAY_PIN) |
                           (1ULL << LYRATD_SYNA_BTN_SET_PIN) |
                           (1ULL << LYRATD_SYNA_BTN_VOL_UP_PIN) |
                           (1ULL << LYRATD_SYNA_BTN_VOL_DN_PIN);
    gpio_config(&io_conf);

    ESP_LOGI(TAG, "GPIO initialization complete");
    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_pa_power(bool enable)
{
    ESP_LOGI(TAG, "%s power amplifier", enable ? "Enabling" : "Disabling");
    gpio_set_level(LYRATD_SYNA_PA_ENABLE_PIN, enable ? 1 : 0);
    
    if (enable) {
        // Small delay to allow PA to stabilize
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    
    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_codec_power(bool enable)
{
    ESP_LOGI(TAG, "%s codec power", enable ? "Enabling" : "Disabling");
    gpio_set_level(LYRATD_SYNA_CODEC_PWR_PIN, enable ? 1 : 0);
    
    if (enable) {
        // Delay to allow codec to power up
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    return ESP_OK;
}

esp_err_t esp32_lyratd_syna_dsp_reset(void)
{
    ESP_LOGI(TAG, "Resetting CX20921 DSP");
    
    // Pull reset low
    gpio_set_level(LYRATD_SYNA_DSP_RST_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Release reset
    gpio_set_level(LYRATD_SYNA_DSP_RST_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(50));
    
    ESP_LOGI(TAG, "DSP reset complete");
    return ESP_OK;
}