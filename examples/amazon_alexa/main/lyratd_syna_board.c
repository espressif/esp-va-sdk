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
#include "driver/i2s.h"
#include "driver/gpio.h"
#include "lyratd_syna_board.h"

static const char *TAG = "LYRATD_SYNA_BOARD";

static bool g_board_initialized = false;
static bool g_codec_initialized = false;
static bool g_dsp_initialized = false;

esp_err_t lyratd_syna_board_init(void)
{
    if (g_board_initialized) {
        ESP_LOGI(TAG, "Board already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing ESP32-LyraTD-SYNA board...");

    // Configure power amplifier enable pin
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << LYRATD_SYNA_PA_ENABLE_PIN),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    
    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure PA enable pin");
        return ret;
    }

    // Disable PA initially
    gpio_set_level(LYRATD_SYNA_PA_ENABLE_PIN, 0);

    // Set MCLK output pin (GPIO0)
    PIN_FUNC_SELECT(PERIPHS_IO_MUX_GPIO0_U, FUNC_GPIO0_CLK_OUT1);
    SET_PERI_REG_BITS(PIN_CTRL, CLK_OUT1, 0, CLK_OUT1_S);

    g_board_initialized = true;
    ESP_LOGI(TAG, "ESP32-LyraTD-SYNA board initialized successfully");

    return ESP_OK;
}

esp_err_t lyratd_syna_board_deinit(void)
{
    ESP_LOGI(TAG, "Deinitializing ESP32-LyraTD-SYNA board");

    if (g_dsp_initialized) {
        cx20921_deinit();
        g_dsp_initialized = false;
    }

    if (g_codec_initialized) {
        cx22721_deinit();
        g_codec_initialized = false;
    }

    // Disable power amplifier
    gpio_set_level(LYRATD_SYNA_PA_ENABLE_PIN, 0);

    g_board_initialized = false;
    return ESP_OK;
}

esp_err_t lyratd_syna_i2c_pin_config(int port_num, i2c_config_t *i2c_config)
{
    if (!i2c_config) {
        ESP_LOGE(TAG, "Invalid I2C config parameter");
        return ESP_ERR_INVALID_ARG;
    }

    switch (port_num) {
        case 0:
            i2c_config->sda_io_num = LYRATD_SYNA_I2C_SDA_PIN;
            i2c_config->scl_io_num = LYRATD_SYNA_I2C_SCL_PIN;
            i2c_config->sda_pullup_en = GPIO_PULLUP_ENABLE;
            i2c_config->scl_pullup_en = GPIO_PULLUP_ENABLE;
            break;
        case 1:
            i2c_config->sda_io_num = LYRATD_SYNA_I2C_SDA_PIN;
            i2c_config->scl_io_num = LYRATD_SYNA_I2C_SCL_PIN;
            i2c_config->sda_pullup_en = GPIO_PULLUP_ENABLE;
            i2c_config->scl_pullup_en = GPIO_PULLUP_ENABLE;
            break;
        default:
            ESP_LOGE(TAG, "Invalid I2C port number: %d", port_num);
            return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t lyratd_syna_i2s_pin_config(int port_num, i2s_pin_config_t *i2s_pin)
{
    if (!i2s_pin) {
        ESP_LOGE(TAG, "Invalid I2S pin config parameter");
        return ESP_ERR_INVALID_ARG;
    }

    switch (port_num) {
        case 0:
            i2s_pin->bck_io_num = LYRATD_SYNA_I2S_BCK_PIN;
            i2s_pin->ws_io_num = LYRATD_SYNA_I2S_WS_PIN;
            i2s_pin->data_out_num = LYRATD_SYNA_I2S_DATA_OUT_PIN;
            i2s_pin->data_in_num = LYRATD_SYNA_I2S_DATA_IN_PIN;
            break;
        case 1:
            i2s_pin->bck_io_num = LYRATD_SYNA_I2S_BCK_PIN;
            i2s_pin->ws_io_num = LYRATD_SYNA_I2S_WS_PIN;
            i2s_pin->data_out_num = LYRATD_SYNA_I2S_DATA_OUT_PIN;
            i2s_pin->data_in_num = LYRATD_SYNA_I2S_DATA_IN_PIN;
            break;
        default:
            ESP_LOGE(TAG, "Invalid I2S port number: %d", port_num);
            return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t lyratd_syna_i2s_init_default(i2s_config_t *i2s_config)
{
    if (!i2s_config) {
        ESP_LOGE(TAG, "Invalid I2S config parameter");
        return ESP_ERR_INVALID_ARG;
    }

    i2s_config->mode = I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX;
    i2s_config->sample_rate = LYRATD_SYNA_DEFAULT_SAMPLE_RATE;
    i2s_config->bits_per_sample = LYRATD_SYNA_DEFAULT_BITS;
    i2s_config->channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    i2s_config->communication_format = I2S_COMM_FORMAT_STAND_I2S;  // Use non-deprecated constant
    i2s_config->dma_buf_count = 5;
    i2s_config->dma_buf_len = 600;
    i2s_config->intr_alloc_flags = 0;
    i2s_config->use_apll = 0;
    i2s_config->tx_desc_auto_clear = true;

    return ESP_OK;
}

esp_err_t lyratd_syna_codec_init(void)
{
    if (g_codec_initialized) {
        ESP_LOGI(TAG, "Codec already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing CX22721 codec with ASoC compatibility...");

    media_hal_config_t codec_config = {
        .port_num = 0,
        .dac_output = MEDIA_HAL_DAC_OUTPUT_ALL,
    };

    esp_err_t ret = cx22721_init(&codec_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize CX22721 codec");
        return ret;
    }

    // Configure ASoC-compatible DAI format (per Conexant guide)
    // CX22721 as I2S slave, CX20921 provides clocks
    uint32_t dai_format = CX22721_DAI_FMT_I2S | CX22721_DAI_FMT_CBS_CFS | CX22721_DAI_FMT_NB_NF;
    ret = cx22721_set_dai_format(dai_format);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set DAI format");
        return ret;
    }

    // Configure hardware parameters for voice applications
    ret = cx22721_set_hw_params(16000, 32);  // 16kHz, 32-bit for voice
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set HW parameters");
        return ret;
    }

    // Configure clock (slave mode, CX20921 provides clocks)
    ret = cx22721_set_clock_config(false, 12288000);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure clock");
        return ret;
    }

    g_codec_initialized = true;
    ESP_LOGI(TAG, "CX22721 codec initialized with ASoC compatibility");

    return ESP_OK;
}

esp_err_t lyratd_syna_dsp_init(void)
{
    if (g_dsp_initialized) {
        ESP_LOGI(TAG, "DSP already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing CX20921 as DMIC device (per Conexant guide)...");

    cx20921_config_t dsp_config = {
        .rst_pin = LYRATD_SYNA_DSP_RST_PIN,
        .wakeup_pin = LYRATD_SYNA_DSP_WAKEUP_PIN,
        .int_pin = LYRATD_SYNA_DSP_INT_PIN,
        .spi_host = SPI2_HOST,
        .spi_mosi = LYRATD_SYNA_SPI_MOSI_PIN,
        .spi_miso = LYRATD_SYNA_SPI_MISO_PIN,
        .spi_clk = LYRATD_SYNA_SPI_CLK_PIN,
        .spi_cs = LYRATD_SYNA_SPI_CS_PIN,
        .spi_speed = 1000000,  // 1 MHz
        .enable_wakeword = true,
        .sample_rate = LYRATD_SYNA_DEFAULT_SAMPLE_RATE,
    };

    // Use new DMIC initialization per Conexant CX2092X guide
    esp_err_t ret = cx20921_dmic_init(&dsp_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize CX20921 DMIC");
        return ret;
    }

    // Configure DMIC sample rate for voice processing
    ret = cx20921_dmic_set_sample_rate(16000);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set DMIC sample rate");
        return ret;
    }

    // Enable wake word detection
    ret = cx20921_set_wake_word_detection(true);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to enable wake word detection");
        // Continue initialization
    }

    // Configure DSP for audio processing
    ret = cx20921_configure_audio(LYRATD_SYNA_DEFAULT_SAMPLE_RATE, LYRATD_SYNA_DEFAULT_CHANNELS);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to configure DSP audio settings");
    }

    g_dsp_initialized = true;
    ESP_LOGI(TAG, "CX20921 DSP initialized successfully");

    return ESP_OK;
}

esp_err_t lyratd_syna_set_volume(int volume)
{
    if (!g_codec_initialized) {
        ESP_LOGE(TAG, "Codec not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (volume < 0 || volume > 100) {
        ESP_LOGE(TAG, "Invalid volume level: %d", volume);
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Setting volume to %d%%", volume);
    return cx22721_set_adc_dac_volume(MEDIA_HAL_CODEC_MODE_BOTH, volume);
}

esp_err_t lyratd_syna_pa_enable(bool enable)
{
    if (!g_board_initialized) {
        ESP_LOGE(TAG, "Board not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Power amplifier: %s", enable ? "ENABLED" : "DISABLED");
    gpio_set_level(LYRATD_SYNA_PA_ENABLE_PIN, enable ? 1 : 0);

    return ESP_OK;
}