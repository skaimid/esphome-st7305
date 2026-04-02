#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/components/spi/spi.h"
#include "esphome/components/display/display_buffer.h"

namespace esphome {
namespace st7305 {

// Osprey Optoelectronics 2.9" TFT: 384×168, 1bpp monochrome
static constexpr uint16_t DISPLAY_WIDTH = 384;
static constexpr uint16_t DISPLAY_HEIGHT = 168;
static constexpr size_t BUFFER_SIZE = (DISPLAY_WIDTH * DISPLAY_HEIGHT) / 8;  // 8064

class ST7305 : public display::DisplayBuffer,
                public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW,
                                      spi::CLOCK_PHASE_LEADING, spi::DATA_RATE_10MHZ> {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;
  void fill(Color color) override;

  void set_dc_pin(GPIOPin *pin) { this->dc_pin_ = pin; }
  void set_reset_pin(GPIOPin *pin) { this->reset_pin_ = pin; }
  void set_te_pin(InternalGPIOPin *pin) { this->te_pin_ = pin; }
  void set_col_start(uint8_t val) { this->col_start_ = val; }
  void set_col_end(uint8_t val) { this->col_end_ = val; }
  void set_row_start(uint8_t val) { this->row_start_ = val; }
  void set_row_end(uint8_t val) { this->row_end_ = val; }
  void set_gate_lines(uint8_t val) { this->gate_lines_ = val; }

  void sleep();
  void wake();
  void low_power_mode();
  void high_power_mode();
  void display_on();
  void display_off();

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_BINARY; }

 protected:
  void draw_absolute_pixel_internal(int x, int y, Color color) override;
  int get_width_internal() override { return DISPLAY_WIDTH; }
  int get_height_internal() override { return DISPLAY_HEIGHT; }
  size_t get_buffer_length_() { return BUFFER_SIZE; }

  void hardware_reset_();
  void init_display_();
  void write_display_();
  void wait_for_te_();
  void send_command_(uint8_t cmd);
  void send_data_(uint8_t data);

  GPIOPin *dc_pin_{nullptr};
  GPIOPin *reset_pin_{nullptr};
  InternalGPIOPin *te_pin_{nullptr};

  uint8_t col_start_{0x17};
  uint8_t col_end_{0x24};
  uint8_t row_start_{0x00};
  uint8_t row_end_{0xBF};
  uint8_t gate_lines_{0x60};
};

}  // namespace st7305
}  // namespace esphome
