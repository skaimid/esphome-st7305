# ESPHome ST7305 Display Component

ESPHome 外部组件，驱动基于 ST7305 控制器的 **鱼鹰光电 (Osprey Optoelectronics) 2.9" 384×168 单色 TFT** 屏幕。

## 特性

- 384×168 单色显示 (1bpp)，支持 ESPHome 全部绘图 API（文字、线条、图形等）
- SPI 接口，10MHz 时钟
- TE (Tearing Effect) 同步，消除画面撕裂
- 支持 HPM/LPM 电源模式切换和 sleep/wake 控制

## 硬件接线

| 屏幕引脚 | ESP32-S3 GPIO | 说明 |
|----------|---------------|------|
| CLK      | GPIO13        | SPI 时钟 |
| SDA/MOSI | GPIO12        | SPI 数据 |
| CS       | GPIO9         | 片选 |
| DC       | GPIO10        | 数据/命令选择 |
| RST      | GPIO11        | 硬件复位 |
| TE       | GPIO46        | 帧同步信号（可选） |

> 引脚编号仅供参考，可根据实际硬件修改。

## 快速开始

```yaml
external_components:
  - source: github://skaimid/esphome-st7305@main
    components: [st7305]

spi:
  clk_pin: GPIO13
  mosi_pin: GPIO12

display:
  - platform: st7305
    cs_pin: GPIO9
    dc_pin: GPIO10
    reset_pin: GPIO11
    te_pin:
      number: GPIO46
      mode:
        input: true
        pullup: true
    update_interval: 1s
    lambda: |-
      it.printf(192, 84, id(my_font), TextAlign::CENTER, "Hello!");
```

## 配置项

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `cs_pin` | **必填** | SPI 片选 |
| `dc_pin` | **必填** | 数据/命令选择 |
| `reset_pin` | 可选 | 硬件复位引脚 |
| `te_pin` | 可选 | TE 帧同步引脚，建议配置以消除撕裂 |
| `update_interval` | `1s` | 刷新间隔 |
| `col_start` | `0x17` | 列起始地址 |
| `col_end` | `0x24` | 列结束地址 |
| `row_start` | `0x00` | 行起始地址 |
| `row_end` | `0xBF` | 行结束地址 |
| `gate_lines` | `0x60` | Gate line 数量寄存器值 |

> 地址参数默认值已适配鱼鹰光电 2.9" 面板，一般不需要修改。

## 完整示例

参见 [examples/clock.yaml](examples/clock.yaml) — 一个基于 ESP32-S3 的 NTP 时钟示例。

## License

MIT
