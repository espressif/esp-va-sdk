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

/**
 * @file audio_board.c
 * @brief Audio Board implementation for ESP32-LyraTD-SYNA
 * 
 * This file provides the audio board abstraction layer for ESP32-LyraTD-SYNA
 * with integrated CX22721 codec and CX20921 DSP support following Conexant
 * guidelines for ASoC compatibility.
 */

#include <string.h>
#include "esp_log.h"
#include "audio_board.h"
#include "esp32_lyratd_syna_board.h"

/* Include our custom drivers */
#include "../../../main/cx22721.h"
#include "../../../main/cx20921.h"
#include "../../../main/lyratd_syna_board.h"

static const char *TAG = "AUDIO_BOARD_ESP32_LYRATD_SYNA";

static audio_board_handle_t g_audio_board_handle = NULL;
static bool g_audio_board_initialized = false;

/**
 * @brief Audio board configuration structure
 */
typedef struct {
    bool codec_initialized;
    bool dsp_initialized;
    media_hal_config_t codec_config;
    cx20921_config_t dsp_config;
} esp32_lyratd_syna_audio_config_t;

static esp32_lyratd_syna_audio_config_t g_audio_config = {0};

esp_err_t audio_board_init(void)
{
    if (g_audio_board_initialized) {
        ESP_LOGW(TAG, "Audio board already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing ESP32-LyraTD-SYNA audio board");

    esp_err_t ret;

    // Initialize board hardware
    ret = esp32_lyratd_syna_board_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize board hardware");
        return ret;
    }

    // Initialize CX22721 codec with ASoC compatibility
    ESP_LOGI(TAG, "Initializing CX22721 codec...");
    
    g_audio_config.codec_config.port_num = 0;
    g_audio_config.codec_config.dac_output = MEDIA_HAL_DAC_OUTPUT_ALL;
    g_audio_config.codec_config.adc_input = MEDIA_HAL_ADC_INPUT_LINE1;
    
    ret = cx22721_init(&g_audio_config.codec_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize CX22721 codec");
        return ret;
    }

    // Configure ASoC-compatible DAI format
    uint32_t dai_format = CX22721_DAI_FMT_I2S | CX22721_DAI_FMT_CBS_CFS | CX22721_DAI_FMT_NB_NF;
    ret = cx22721_set_dai_format(dai_format);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set codec DAI format");
        return ret;
    }

    // Configure hardware parameters
    ret = cx22721_set_hw_params(LYRATD_SYNA_DEFAULT_SAMPLE_RATE, 32);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set codec HW params");
        return ret;
    }

    g_audio_config.codec_initialized = true;

    // Initialize CX20921 DSP as DMIC device
    ESP_LOGI(TAG, "Initializing CX20921 DSP as DMIC device...");
    
    g_audio_config.dsp_config.rst_pin = LYRATD_SYNA_DSP_RST_PIN;
    g_audio_config.dsp_config.wakeup_pin = LYRATD_SYNA_DSP_WAKEUP_PIN;
    g_audio_config.dsp_config.int_pin = LYRATD_SYNA_DSP_INT_PIN;
    g_audio_config.dsp_config.spi_host = LYRATD_SYNA_SPI_HOST;
    g_audio_config.dsp_config.spi_mosi = LYRATD_SYNA_SPI_MOSI_PIN;
    g_audio_config.dsp_config.spi_miso = LYRATD_SYNA_SPI_MISO_PIN;
    g_audio_config.dsp_config.spi_clk = LYRATD_SYNA_SPI_CLK_PIN;
    g_audio_config.dsp_config.spi_cs = LYRATD_SYNA_SPI_CS_PIN;
    g_audio_config.dsp_config.spi_speed = LYRATD_SYNA_SPI_SPEED;
    g_audio_config.dsp_config.enable_wakeword = true;
    g_audio_config.dsp_config.sample_rate = LYRATD_SYNA_DEFAULT_SAMPLE_RATE;

    ret = cx20921_dmic_init(&g_audio_config.dsp_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize CX20921 DMIC");
        return ret;
    }

    // Set DMIC sample rate
    ret = cx20921_dmic_set_sample_rate(LYRATD_SYNA_DEFAULT_SAMPLE_RATE);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set DMIC sample rate");
        return ret;
    }

#ifdef CONFIG_ESP32_LYRATD_SYNA_DSP_WAKEWORD
    // Enable wake word detection if configured
    ret = cx20921_set_wake_word_detection(true);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to enable wake word detection");
    }
#endif

    g_audio_config.dsp_initialized = true;

    // Initialize I2S with optimized configuration
    i2s_config_t i2s_config = {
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

    ret = esp32_lyratd_syna_i2s_init(&i2s_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize I2S");
        return ret;
    }

    g_audio_board_initialized = true;
    
    ESP_LOGI(TAG, "ESP32-LyraTD-SYNA audio board initialized successfully");
    ESP_LOGI(TAG, "- Board: %s", esp32_lyratd_syna_get_board_name());
    ESP_LOGI(TAG, "- Codec: CX22721 (ASoC compatible)");
    ESP_LOGI(TAG, "- DSP: CX20921 (DMIC mode)");
    ESP_LOGI(TAG, "- Sample Rate: %d Hz", LYRATD_SYNA_DEFAULT_SAMPLE_RATE);
    ESP_LOGI(TAG, "- Channels: %d", LYRATD_SYNA_DEFAULT_CHANNELS);

    return ESP_OK;
}

esp_err_t audio_board_deinit(void)
{
    if (!g_audio_board_initialized) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Deinitializing ESP32-LyraTD-SYNA audio board");

    // Deinitialize DSP
    if (g_audio_config.dsp_initialized) {
        cx20921_deinit();
        g_audio_config.dsp_initialized = false;
    }

    // Deinitialize codec
    if (g_audio_config.codec_initialized) {
        cx22721_deinit();
        g_audio_config.codec_initialized = false;
    }

    // Deinitialize I2S
    i2s_driver_uninstall(LYRATD_SYNA_I2S_NUM);

    // Deinitialize board
    esp32_lyratd_syna_board_deinit();

    g_audio_board_initialized = false;
    ESP_LOGI(TAG, "Audio board deinitialized");

    return ESP_OK;
}

audio_board_handle_t audio_board_get_handle(void)
{
    return g_audio_board_handle;
}

esp_err_t audio_board_i2s_init_default(i2s_config_t *i2s_cfg)
{
    if (i2s_cfg == NULL) {
        ESP_LOGE(TAG, "I2S configuration is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    // Configure for ESP32-LyraTD-SYNA optimized settings
    i2s_cfg->mode = I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX;
    i2s_cfg->sample_rate = LYRATD_SYNA_DEFAULT_SAMPLE_RATE;
    i2s_cfg->bits_per_sample = LYRATD_SYNA_DEFAULT_BITS;
    i2s_cfg->channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    i2s_cfg->communication_format = I2S_COMM_FORMAT_STAND_I2S;
    i2s_cfg->dma_buf_count = LYRATD_SYNA_DMA_BUF_COUNT;
    i2s_cfg->dma_buf_len = LYRATD_SYNA_DMA_BUF_LEN;
    i2s_cfg->use_apll = false;
    i2s_cfg->tx_desc_auto_clear = true;
    i2s_cfg->intr_alloc_flags = 0;

    return ESP_OK;
}

esp_err_t audio_board_i2s_pin_config(int port_num, i2s_pin_config_t *pf_i2s_pin)
{
    if (pf_i2s_pin == NULL) {
        ESP_LOGE(TAG, "I2S pin configuration is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (port_num != LYRATD_SYNA_I2S_NUM) {
        ESP_LOGE(TAG, "Invalid I2S port number: %d", port_num);
        return ESP_ERR_INVALID_ARG;
    }

    // Configure I2S pins for ESP32-LyraTD-SYNA
    pf_i2s_pin->bck_io_num = LYRATD_SYNA_I2S_BCLK_PIN;
    pf_i2s_pin->ws_io_num = LYRATD_SYNA_I2S_LRCLK_PIN;
    pf_i2s_pin->data_out_num = LYRATD_SYNA_I2S_DOUT_PIN;
    pf_i2s_pin->data_in_num = LYRATD_SYNA_I2S_DIN_PIN;
    pf_i2s_pin->mck_io_num = LYRATD_SYNA_I2S_MCLK_PIN;

    return ESP_OK;
}

esp_err_t audio_board_i2c_pin_config(int port_num, i2c_config_t *pf_i2c_pin)
{
    if (pf_i2c_pin == NULL) {
        ESP_LOGE(TAG, "I2C configuration is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (port_num != LYRATD_SYNA_I2C_PORT) {
        ESP_LOGE(TAG, "Invalid I2C port number: %d", port_num);
        return ESP_ERR_INVALID_ARG;
    }

    // Configure I2C pins for ESP32-LyraTD-SYNA
    pf_i2c_pin->mode = I2C_MODE_MASTER;
    pf_i2c_pin->sda_io_num = LYRATD_SYNA_I2C_SDA_PIN;
    pf_i2c_pin->scl_io_num = LYRATD_SYNA_I2C_SCL_PIN;
    pf_i2c_pin->sda_pullup_en = GPIO_PULLUP_ENABLE;
    pf_i2c_pin->scl_pullup_en = GPIO_PULLUP_ENABLE;
    pf_i2c_pin->master.clk_speed = LYRATD_SYNA_I2C_SPEED;

    return ESP_OK;
}