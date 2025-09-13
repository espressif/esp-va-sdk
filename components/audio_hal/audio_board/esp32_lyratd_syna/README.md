# ESP32-LyraTD-SYNA Board Support Package

## 概述

ESP32-LyraTD-SYNA是一个增强版的ESP32语音开发板，配备了Synaptics公司的CX22721音频编解码器和CX20921 AudioSmart语音DSP，专为语音助手应用优化。

## 硬件特性

### 主要组件
- **主控**: ESP32-WROVER-E (带PSRAM)
- **音频编解码器**: Synaptics CX22721 (替代ES8311)
- **语音DSP**: Synaptics CX20921 AudioSmart (替代DBMD5)
- **麦克风阵列**: 2麦克风线性阵列
- **扬声器输出**: 立体声输出
- **LED**: 12个可编程LED环

### 音频架构
```
ESP32 ←→ I2S ←→ CX20921 (DSP Master) ←→ I2S ←→ CX22721 (Codec Slave)
                     ↓                              ↓
               2-mic数字输入                    DAC/ADC处理
               唤醒词检测                      音频播放/录制
               降噪/回声消除                    音量控制
```

### ASoC兼容性
本BSP遵循Linux ALSA SoC (ASoC) 架构标准：
- **CX20921**: 配置为DMIC设备，I2S主模式
- **CX22721**: 配置为ASoC兼容编解码器，I2S从模式
- **DAI格式**: I2S | CBM_CFM | NB_NF (符合Conexant移植指南)

## 引脚配置

### I2C接口 (共享)
| 信号 | GPIO | 描述 |
|------|------|------|
| SDA  | 18   | I2C数据线 |
| SCL  | 23   | I2C时钟线 |

### I2S接口
| 信号  | GPIO | 描述 |
|-------|------|------|
| BCLK  | 5    | 位时钟 (CX20921提供) |
| LRCLK | 25   | 左右时钟 (CX20921提供) |
| DOUT  | 26   | 数据输出 (到CX22721) |
| DIN   | 35   | 数据输入 (来自CX20921) |
| MCLK  | 0    | 主时钟 |

### 控制引脚
| 功能 | GPIO | 描述 |
|------|------|------|
| Codec Power | 12 | CX22721电源控制 |
| Codec Reset | 19 | CX22721复位 |
| DSP Reset | 21 | CX20921复位 |
| DSP Wakeup | 2 | CX20921唤醒 |
| PA Enable | 22 | 功放使能 |

### SPI接口 (DSP固件下载)
| 信号 | GPIO | 描述 |
|------|------|------|
| MOSI | 19   | SPI数据输出 |
| MISO | 27   | SPI数据输入 |
| CLK  | 13   | SPI时钟 |
| CS   | 32   | SPI片选 |

## 使用方法

### 1. 配置项目使用ESP32-LyraTD-SYNA

在项目根目录的`CMakeLists.txt`中添加：
```cmake
set(AUDIO_BOARD "esp32_lyratd_syna")
```

### 2. 使用menuconfig配置
```bash
idf.py menuconfig
```

导航到 `Audio HAL` -> `Audio Board` -> 选择 `ESP32-LyraTD-SYNA`

### 3. 在代码中使用

```c
#include "audio_board.h"
#include "esp32_lyratd_syna_board.h"

void app_main() {
    // 初始化音频板
    ESP_ERROR_CHECK(audio_board_init());
    
    // 获取板名
    const char* board_name = esp32_lyratd_syna_get_board_name();
    printf("Using board: %s\\n", board_name);
    
    // 控制功放
    ESP_ERROR_CHECK(esp32_lyratd_syna_pa_power(true));
    
    // 您的应用代码...
}
```

### 4. 使用预配置的默认设置

复制`sdkconfig.defaults`到您的项目根目录：
```bash
cp components/audio_hal/audio_board/esp32_lyratd_syna/sdkconfig.defaults .
```

## API参考

### 板级初始化
```c
esp_err_t esp32_lyratd_syna_board_init(void);
esp_err_t esp32_lyratd_syna_board_deinit(void);
```

### I2S配置
```c
esp_err_t esp32_lyratd_syna_i2s_init(i2s_config_t *i2s_config);
```

### 电源管理
```c
esp_err_t esp32_lyratd_syna_pa_power(bool enable);
esp_err_t esp32_lyratd_syna_codec_power(bool enable);
```

### DSP控制
```c
esp_err_t esp32_lyratd_syna_dsp_reset(void);
```

## 音频驱动

### CX22721 编解码器
- ASoC兼容的DAI接口
- 支持16/24/32位采样深度
- 支持8kHz-48kHz采样率
- I2S从模式操作
- 立体声输入/输出

### CX20921 语音DSP
- DMIC设备模式（符合Conexant指南）
- I2S主模式（提供时钟）
- 2麦克风阵列处理
- 内置唤醒词检测
- 噪声抑制和回声消除

## 配置选项

所有配置选项可通过`idf.py menuconfig`在以下路径找到：
```
ESP32-LyraTD-SYNA Board Configuration
├── Audio Codec Configuration
├── DSP Configuration  
├── I2S Audio Configuration
├── GPIO Pin Configuration
└── Advanced Configuration
```

## 兼容性

- **ESP-IDF**: v4.2.5+
- **ESP-VA-SDK**: 最新版本
- **Alexa SDK**: 支持
- **Linux ASoC**: 架构兼容

## 故障排除

### 常见问题

1. **I2C通信失败**
   - 检查SDA/SCL引脚连接
   - 确认上拉电阻
   - 验证I2C地址配置

2. **音频输出无声**
   - 检查功放使能引脚
   - 确认I2S引脚配置
   - 验证编解码器电源

3. **DSP初始化失败**
   - 检查复位引脚时序
   - 确认SPI固件下载
   - 验证唤醒引脚状态

### 调试日志
设置日志级别为DEBUG以获取详细信息：
```c
esp_log_level_set("ESP32_LYRATD_SYNA", ESP_LOG_DEBUG);
esp_log_level_set("CX22721_CODEC", ESP_LOG_DEBUG);
esp_log_level_set("CX20921_DMIC", ESP_LOG_DEBUG);
```

## 许可证

本BSP采用Espressif MIT许可证。详见各源文件头部的许可证声明。

## 支持

如需技术支持，请联系：
- Espressif技术支持
- 提交GitHub Issues
- 参考ESP-VA-SDK文档