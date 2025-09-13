/*
 * I2C Debug Helper for ES8311 Codec
 * 
 * This file contains diagnostic functions to help debug I2C communication
 * issues with the ES8311 audio codec.
 */

#ifndef I2C_DEBUG_H
#define I2C_DEBUG_H

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Scan I2C bus for devices
 * @param port I2C port number (usually 0)
 * @return ESP_OK on success
 */
esp_err_t i2c_scan_devices(int port);

/**
 * @brief Test ES8311 communication
 * @param port I2C port number (usually 0)
 * @return ESP_OK if ES8311 responds
 */
esp_err_t test_es8311_communication(int port);

/**
 * @brief Initialize I2C with debug info
 * @param port I2C port number (usually 0)
 * @return ESP_OK on success
 */
esp_err_t i2c_debug_init(int port);

/**
 * @brief Test multiple I2C pin configurations for LyraTD-SYNA
 * @return ESP_OK if ES8311 found on any configuration
 */
esp_err_t test_lyratd_syna_i2c_pins(void);

/**
 * @brief Comprehensive LyraTD-SYNA hardware diagnostic
 * @return ESP_OK if everything checks out
 */
esp_err_t lyratd_syna_hardware_check(void);

/**
 * @brief Test CX22721 Synaptics codec communication
 * @param port I2C port number
 * @return ESP_OK if CX22721 responds
 */
esp_err_t test_cx22721_communication(int port);

#ifdef __cplusplus
}
#endif

#endif /* I2C_DEBUG_H */