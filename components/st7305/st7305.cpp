#include "st7305.h"
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace st7305 {

static const char *const TAG = "st7305";

void ST7305::setup() {
  ESP_LOGCONFIG(TAG, "Setting up ST7305...");

  this->dc_pin_->setup();
  this->dc_pin_->digital_write(true);
  if (this->reset_pin_ != nullptr) {
    this->reset_pin_->setup();
  }
  if (this->te_pin_ != nullptr) {
    this->te_pin_->setup();
  }
  this->spi_setup();

  // Allocate framebuffer (prefer PSRAM)
  ExternalRAMAllocator<uint8_t> allocator(ExternalRAMAllocator<uint8_t>::ALLOW_FAILURE);
  this->buffer_ = allocator.allocate(BUFFER_SIZE);
  if (this->buffer_ == nullptr) {
    ESP_LOGE(TAG, "Failed to allocate display buffer (%u bytes)", BUFFER_SIZE);
    this->mark_failed();
    return;
  }
  memset(this->buffer_, 0xFF, BUFFER_SIZE);

  this->hardware_reset_();
  this->init_display_();
  ESP_LOGCONFIG(TAG, "ST7305 setup complete (%ux%u, buffer %u bytes)",
                DISPLAY_WIDTH, DISPLAY_HEIGHT, BUFFER_SIZE);
}

void ST7305::dump_config() {
  LOG_DISPLAY("", "ST7305", this);
  ESP_LOGCONFIG(TAG, "  Resolution: %ux%u", DISPLAY_WIDTH, DISPLAY_HEIGHT);
  ESP_LOGCONFIG(TAG, "  Column range: 0x%02X - 0x%02X", this->col_start_, this->col_end_);
  ESP_LOGCONFIG(TAG, "  Row range: 0x%02X - 0x%02X", this->row_start_, this->row_end_);
  ESP_LOGCONFIG(TAG, "  Gate lines: 0x%02X", this->gate_lines_);
  ESP_LOGCONFIG(TAG, "  TE pin: %s", this->te_pin_ != nullptr ? "configured" : "not used");
  LOG_PIN("  DC Pin: ", this->dc_pin_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  LOG_UPDATE_INTERVAL(this);
}

void ST7305::update() {
  this->do_update_();
  this->write_display_();
}

void ST7305::fill(Color color) {
  if (this->buffer_ == nullptr)
    return;
  uint8_t fill_byte = color.is_on() ? 0x00 : 0xFF;
  memset(this->buffer_, fill_byte, BUFFER_SIZE);
}

void ST7305::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT)
    return;

  // Landscape (x,y) -> native ST7305 (segment, gate) mapping
  // Native panel: 168 segments (sources) x 384 gates (commons)
  // MADCTL MX=1 reverses segment direction
  const uint16_t gate = static_cast<uint16_t>(x);
  const uint16_t seg = static_cast<uint16_t>(DISPLAY_HEIGHT - 1 - y);

  // Each cell = 12 segments x 2 gates = 24 pixels = 3 bytes
  // DO=1: gate lines are interleaved within each cell
  const uint16_t col_idx = seg / 12;
  const uint16_t row_idx = gate / 2;
  const uint8_t seg_in_cell = seg % 12;
  const uint8_t com_in_cell = gate % 2;

  const uint8_t pixel_pos = seg_in_cell * 2 + com_in_cell;
  const uint8_t byte_in_cell = pixel_pos / 8;
  const uint8_t bit_mask = 1 << (7 - (pixel_pos % 8));

  const uint16_t buffer_idx = row_idx * 42 + col_idx * 3 + byte_in_cell;

  if (buffer_idx >= BUFFER_SIZE)
    return;

  if (color.is_on()) {
    this->buffer_[buffer_idx] &= ~bit_mask;
  } else {
    this->buffer_[buffer_idx] |= bit_mask;
  }
}

// --- Hardware control ---

void ST7305::hardware_reset_() {
  if (this->reset_pin_ == nullptr)
    return;
  this->reset_pin_->digital_write(true);
  delay(50);
  this->reset_pin_->digital_write(false);
  delay(20);
  this->reset_pin_->digital_write(true);
  delay(50);
}

void ST7305::init_display_() {
  this->send_command_(0xD6);  // NVM Load Control
  this->send_data_(0x17);
  this->send_data_(0x02);

  this->send_command_(0xD1);  // Booster Enable
  this->send_data_(0x01);

  this->send_command_(0xC0);  // Gate Voltage (VGH=12V, VGL=-5V)
  this->send_data_(0x08);
  this->send_data_(0x06);

  this->send_command_(0xC1);  // VSHP (4.8V)
  for (int i = 0; i < 4; i++) this->send_data_(0x3C);

  this->send_command_(0xC2);  // VSLP (0.98V)
  for (int i = 0; i < 4; i++) this->send_data_(0x23);

  this->send_command_(0xC4);  // VSHN (-3.6V)
  for (int i = 0; i < 4; i++) this->send_data_(0x5A);

  this->send_command_(0xC5);  // VSLN (0.22V)
  for (int i = 0; i < 4; i++) this->send_data_(0x37);

  this->send_command_(0xD8);  // OSC Setting
  this->send_data_(0xA6);
  this->send_data_(0xE9);

  this->send_command_(0xB2);  // Frame Rate (HPM=32Hz, LPM=1Hz)
  this->send_data_(0x12);

  this->send_command_(0xB3);  // Gate EQ (HPM)
  static const uint8_t eq_hpm[] = {0xE5, 0xF6, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45};
  for (uint8_t v : eq_hpm) this->send_data_(v);

  this->send_command_(0xB4);  // Gate EQ (LPM)
  static const uint8_t eq_lpm[] = {0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45};
  for (uint8_t v : eq_lpm) this->send_data_(v);

  this->send_command_(0x62);  // Gate Timing
  this->send_data_(0x32);
  this->send_data_(0x03);
  this->send_data_(0x1F);

  this->send_command_(0xB7);  // Source EQ Enable
  this->send_data_(0x13);

  this->send_command_(0xB0);  // Gate Lines
  this->send_data_(this->gate_lines_);

  this->send_command_(0x11);  // Sleep Out
  delay(255);

  this->send_command_(0xC9);  // Source Voltage Select
  this->send_data_(0x00);

  this->send_command_(0x36);  // MADCTL (MX=1, DO=1)
  this->send_data_(0x48);

  this->send_command_(0x3A);  // Data Format (3-write / 24-bit mono)
  this->send_data_(0x11);

  this->send_command_(0xB9);  // Gamma Mode (monochrome)
  this->send_data_(0x20);

  this->send_command_(0xB8);  // Panel Setting (dot inversion + frame inversion)
  this->send_data_(0x29);

  this->send_command_(0x2A);  // Column Address
  this->send_data_(this->col_start_);
  this->send_data_(this->col_end_);

  this->send_command_(0x2B);  // Row Address
  this->send_data_(this->row_start_);
  this->send_data_(this->row_end_);

  this->send_command_(0x35);  // Tearing Effect On
  this->send_data_(0x00);

  this->send_command_(0xD0);  // Auto Power Down
  this->send_data_(0xFF);

  this->send_command_(0x38);  // High Power Mode
  this->send_command_(0x29);  // Display On
}

// --- Display write ---

void ST7305::wait_for_te_() {
  if (this->te_pin_ == nullptr)
    return;

  const uint32_t timeout_us = 50000;
  uint32_t start = micros();

  while (this->te_pin_->digital_read()) {
    if ((micros() - start) > timeout_us)
      return;
  }

  while (!this->te_pin_->digital_read()) {
    if ((micros() - start) > timeout_us)
      return;
  }
}

void ST7305::write_display_() {
  if (this->buffer_ == nullptr)
    return;

  this->send_command_(0x2A);
  this->send_data_(this->col_start_);
  this->send_data_(this->col_end_);
  this->send_command_(0x2B);
  this->send_data_(this->row_start_);
  this->send_data_(this->row_end_);

  this->wait_for_te_();

  this->dc_pin_->digital_write(false);
  this->enable();
  this->write_byte(0x2C);
  this->dc_pin_->digital_write(true);
  this->write_array(this->buffer_, BUFFER_SIZE);
  this->disable();
}

// --- SPI helpers ---

void ST7305::send_command_(uint8_t cmd) {
  this->dc_pin_->digital_write(false);
  this->enable();
  this->write_byte(cmd);
  this->disable();
}

void ST7305::send_data_(uint8_t data) {
  this->dc_pin_->digital_write(true);
  this->enable();
  this->write_byte(data);
  this->disable();
}

// --- Power control ---

void ST7305::sleep() { this->send_command_(0x10); }

void ST7305::wake() {
  this->send_command_(0x11);
  delay(120);
}

void ST7305::low_power_mode() { this->send_command_(0x39); }
void ST7305::high_power_mode() { this->send_command_(0x38); }
void ST7305::display_on() { this->send_command_(0x29); }
void ST7305::display_off() { this->send_command_(0x28); }

}  // namespace st7305
}  // namespace esphome
