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
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "cx20921.h"

static const char *TAG = "CX20921_DMIC";  // Updated to reflect DMIC nature

static cx20921_config_t *g_cx20921_config = NULL;
static cx20921_state_t g_cx20921_state = CX20921_STATE_RESET;
static spi_device_handle_t g_spi_device = NULL;

/* DMIC device state tracking (per Conexant guide) */
static bool g_cx20921_dmic_enabled = false;
static uint32_t g_cx20921_sample_rate = CX20921_SAMPLE_RATE_DEFAULT;

#define CX_ASSERT(a, format, b, ...) \
    if ((a) != 0) { \
        ESP_LOGE(TAG, format, ##__VA_ARGS__); \
        return b;\
    }

static esp_err_t cx20921_gpio_init(cx20921_config_t *config)
{
    esp_err_t ret;

    // Configure reset pin
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << config->rst_pin),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    ret = gpio_config(&io_conf);
    CX_ASSERT(ret, "Failed to configure reset pin", ESP_FAIL);

    // Configure wakeup pin
    io_conf.pin_bit_mask = (1ULL << config->wakeup_pin);
    ret = gpio_config(&io_conf);
    CX_ASSERT(ret, "Failed to configure wakeup pin", ESP_FAIL);

    // Configure interrupt pin (input)
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << config->int_pin);
    io_conf.pull_up_en = 1;
    ret = gpio_config(&io_conf);
    CX_ASSERT(ret, "Failed to configure interrupt pin", ESP_FAIL);

    // Set initial pin states
    gpio_set_level(config->rst_pin, 0);     // Hold in reset initially
    gpio_set_level(config->wakeup_pin, 0);  // Keep asleep initially

    ESP_LOGI(TAG, "GPIO initialized: RST=%d, WAKE=%d, INT=%d", 
             config->rst_pin, config->wakeup_pin, config->int_pin);

    return ESP_OK;
}

static esp_err_t cx20921_spi_init(cx20921_config_t *config)
{
    esp_err_t ret;

    spi_bus_config_t buscfg = {
        .miso_io_num = config->spi_miso,
        .mosi_io_num = config->spi_mosi,
        .sclk_io_num = config->spi_clk,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };

    ret = spi_bus_initialize(config->spi_host, &buscfg, 1);  // Use DMA channel 1 for ESP-IDF v4.2.5
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return ret;
    }

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = config->spi_speed,
        .mode = 0,  // SPI mode 0
        .spics_io_num = config->spi_cs,
        .queue_size = 7,
    };

    ret = spi_bus_add_device(config->spi_host, &devcfg, &g_spi_device);
    CX_ASSERT(ret, "Failed to add SPI device", ESP_FAIL);

    ESP_LOGI(TAG, "SPI initialized on host %d", config->spi_host);
    return ESP_OK;
}

esp_err_t cx20921_init(cx20921_config_t *config)
{
    if (!config) {
        ESP_LOGE(TAG, "Invalid config parameter");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Initializing CX20921 AudioSmart DSP...");

    g_cx20921_config = config;
    g_cx20921_state = CX20921_STATE_RESET;

    // Initialize GPIO pins
    esp_err_t ret = cx20921_gpio_init(config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize GPIO");
        return ret;
    }

    // Initialize SPI for firmware download
    ret = cx20921_spi_init(config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI");
        return ret;
    }

    // Initialize I2C for control commands
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = GPIO_NUM_18,  // Use standard I2C pins
        .scl_io_num = GPIO_NUM_23,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = CX20921_I2C_SPEED,
    };

    ret = i2c_param_config(I2C_NUM_0, &i2c_conf);
    if (ret == ESP_OK) {
        ret = i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
        if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
            ESP_LOGE(TAG, "Failed to install I2C driver: %s", esp_err_to_name(ret));
            return ret;
        }
    }

    ESP_LOGI(TAG, "CX20921 DSP initialized successfully");
    return ESP_OK;
}

esp_err_t cx20921_deinit(void)
{
    ESP_LOGI(TAG, "Deinitializing CX20921 DSP");

    if (g_cx20921_config) {
        // Put DSP in reset
        gpio_set_level(g_cx20921_config->rst_pin, 0);
        gpio_set_level(g_cx20921_config->wakeup_pin, 0);
    }

    if (g_spi_device) {
        spi_bus_remove_device(g_spi_device);
        g_spi_device = NULL;
    }

    g_cx20921_state = CX20921_STATE_RESET;
    g_cx20921_config = NULL;

    return ESP_OK;
}

esp_err_t cx20921_reset(void)
{
    if (!g_cx20921_config) {
        ESP_LOGE(TAG, "CX20921 not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Resetting CX20921 DSP...");

    // Assert reset
    gpio_set_level(g_cx20921_config->rst_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(10));

    // Release reset
    gpio_set_level(g_cx20921_config->rst_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(100));  // Wait for DSP to boot

    g_cx20921_state = CX20921_STATE_BOOT;
    ESP_LOGI(TAG, "CX20921 reset complete");

    return ESP_OK;
}

esp_err_t cx20921_boot_firmware(const uint8_t *firmware_data, size_t firmware_size)
{
    if (!firmware_data || firmware_size == 0) {
        ESP_LOGE(TAG, "Invalid firmware data");
        return ESP_ERR_INVALID_ARG;
    }

    if (!g_spi_device) {
        ESP_LOGE(TAG, "SPI not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Booting CX20921 firmware (%d bytes)...", firmware_size);

    // Reset DSP first
    esp_err_t ret = cx20921_reset();
    if (ret != ESP_OK) {
        return ret;
    }

    // TODO: Implement actual firmware download via SPI
    // This is a placeholder - actual implementation would transfer
    // the firmware binary to the DSP via SPI protocol
    
    ESP_LOGI(TAG, "Firmware download not implemented - placeholder");
    ESP_LOGI(TAG, "CX20921 DSP would be booted with %d byte firmware", firmware_size);
    
    g_cx20921_state = CX20921_STATE_IDLE;
    return ESP_OK;
}

cx20921_state_t cx20921_get_state(void)
{
    return g_cx20921_state;
}

esp_err_t cx20921_configure_audio(int sample_rate, int channels)
{
    if (!g_cx20921_config) {
        ESP_LOGE(TAG, "CX20921 not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Configuring audio: %d Hz, %d channels", sample_rate, channels);

    // TODO: Send actual audio configuration commands to DSP
    // This would involve I2C or SPI commands to configure:
    // - Sample rate
    // - Number of channels  
    // - Audio format
    // - Processing parameters

    g_cx20921_config->sample_rate = sample_rate;
    g_cx20921_state = CX20921_STATE_ACTIVE;

    return ESP_OK;
}

esp_err_t cx20921_set_wakeword_detection(bool enable)
{
    if (!g_cx20921_config) {
        ESP_LOGE(TAG, "CX20921 not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Wake word detection: %s", enable ? "ENABLED" : "DISABLED");

    g_cx20921_config->enable_wakeword = enable;
    
    // Control wakeup pin
    gpio_set_level(g_cx20921_config->wakeup_pin, enable ? 1 : 0);

    return ESP_OK;
}

esp_err_t cx20921_send_command(uint8_t cmd, const uint8_t *data, size_t len)
{
    if (len > 0 && !data) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_cmd_handle_t i2c_cmd = i2c_cmd_link_create();
    i2c_master_start(i2c_cmd);
    i2c_master_write_byte(i2c_cmd, (CX20921_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(i2c_cmd, cmd, true);
    
    if (len > 0) {
        i2c_master_write(i2c_cmd, (uint8_t*)data, len, true);  // Cast to remove const qualifier
    }
    
    i2c_master_stop(i2c_cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, i2c_cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(i2c_cmd);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send command 0x%02X: %s", cmd, esp_err_to_name(ret));
    }
    
    return ret;
}

esp_err_t cx20921_read_data(uint8_t *data, size_t len)
{
    if (!data || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_cmd_handle_t i2c_cmd = i2c_cmd_link_create();
    i2c_master_start(i2c_cmd);
    i2c_master_write_byte(i2c_cmd, (CX20921_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(i2c_cmd, data, len, I2C_MASTER_LAST_NACK);
    i2c_master_stop(i2c_cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, i2c_cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(i2c_cmd);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read data: %s", esp_err_to_name(ret));
    }
    
    return ret;
}

/* DMIC-specific functions (per Conexant CX2092X porting guide) */

esp_err_t cx20921_dmic_init(cx20921_config_t *config)
{
    ESP_LOGI(TAG, "Initializing CX20921 as DMIC device (I2S Master mode)");
    
    // Standard CX20921 initialization
    esp_err_t ret = cx20921_init(config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize CX20921 hardware");
        return ret;
    }
    
    // Configure as DMIC device per Conexant guide
    // CX20921 firmware automatically configures I2S format
    // Set as I2S master (CBM_CFM mode)
    g_cx20921_sample_rate = CX20921_SAMPLE_RATE_DEFAULT;
    g_cx20921_dmic_enabled = false;
    
    ESP_LOGI(TAG, "CX20921 DMIC initialization complete");
    ESP_LOGI(TAG, "- Channels: %d", CX20921_DMIC_CHANNELS);
    ESP_LOGI(TAG, "- Sample Rate: %d Hz", g_cx20921_sample_rate);
    ESP_LOGI(TAG, "- Bit Depth: %d", CX20921_BIT_DEPTH_DEFAULT);
    ESP_LOGI(TAG, "- I2S Mode: Master (provides BCLK and LRCLK)");
    
    return ESP_OK;
}

esp_err_t cx20921_dmic_set_sample_rate(uint32_t sample_rate)
{
    if (sample_rate != 16000 && sample_rate != 48000) {
        ESP_LOGE(TAG, "Unsupported sample rate: %d Hz", sample_rate);
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Setting DMIC sample rate to %d Hz", sample_rate);
    
    // Send sample rate configuration command to DSP
    uint8_t cmd_data[4];
    cmd_data[0] = (sample_rate >> 24) & 0xFF;
    cmd_data[1] = (sample_rate >> 16) & 0xFF; 
    cmd_data[2] = (sample_rate >> 8) & 0xFF;
    cmd_data[3] = sample_rate & 0xFF;
    
    esp_err_t ret = cx20921_send_command(CX20921_CMD_AUDIO_CFG, cmd_data, sizeof(cmd_data));
    if (ret == ESP_OK) {
        g_cx20921_sample_rate = sample_rate;
        ESP_LOGI(TAG, "Sample rate configured successfully");
    }
    
    return ret;
}

esp_err_t cx20921_dmic_enable(bool enable)
{
    ESP_LOGI(TAG, "%s DMIC capture", enable ? "Enabling" : "Disabling");
    
    if (enable && g_cx20921_state != CX20921_STATE_ACTIVE) {
        ESP_LOGW(TAG, "CX20921 not in active state, current state: %d", g_cx20921_state);
        return ESP_ERR_INVALID_STATE;
    }
    
    // Configure wake-up pin for capture control
    gpio_set_level(CX20921_WAKEUP_PIN, enable ? 1 : 0);
    
    g_cx20921_dmic_enabled = enable;
    
    ESP_LOGI(TAG, "DMIC capture %s", enable ? "enabled" : "disabled");
    return ESP_OK;
}

bool cx20921_dmic_is_ready(void)
{
    return (g_cx20921_state == CX20921_STATE_ACTIVE) && g_cx20921_dmic_enabled;
}

esp_err_t cx20921_set_wake_word_detection(bool enable)
{
    ESP_LOGI(TAG, "%s wake word detection", enable ? "Enabling" : "Disabling");
    
    uint8_t cmd_data = enable ? 0x01 : 0x00;
    return cx20921_send_command(CX20921_CMD_AUDIO_CFG, &cmd_data, 1);
}