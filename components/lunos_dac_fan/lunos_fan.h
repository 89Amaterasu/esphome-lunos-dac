#pragma once

#include <vector>
#include <string>
#include <type_traits>
#include <utility>

#include "esphome/core/component.h"
#include "esphome/components/fan/fan.h"
#include "esphome/components/i2c/i2c.h"
#include "DFRobot_GP8403.h"

namespace esphome {
namespace lunos_dac_fan {

class LunosDACFan : public fan::Fan, public Component, public i2c::I2CDevice {
 protected:
  DFRobot_GP8403 dac_;
  int boot_speed_;
  bool boot_oscillation_;
  std::string boot_preset_{"Auto"};
  std::string current_preset_{"Auto"};
  fan::FanTraits traits_;

  const uint16_t mv_osc[9] = {750, 1250, 1750, 2250, 2750, 3250, 3750, 4250, 4750};
  const uint16_t mv_sum[9] = {750, 6250, 6750, 7250, 7750, 8250, 8750, 9250, 9750};

  // Preset modes moved in ESPHome 2026.11: they are now stored on the Fan entity and only
  // referenced by FanTraits, so FanTraits::set_supported_preset_modes() no longer exists.
  // Newer ESPHome: set them on the Fan and wire them into our traits.
  template<typename T = LunosDACFan>
  auto setup_presets_(int)
      -> decltype(std::declval<T &>().set_supported_preset_modes({"Auto", "Manual"}),
                  std::declval<T &>().wire_preset_modes_(std::declval<fan::FanTraits &>()), void()) {
    static_cast<T *>(this)->set_supported_preset_modes({"Auto", "Manual"});
    static_cast<T *>(this)->wire_preset_modes_(static_cast<T *>(this)->traits_);
  }
  // Older ESPHome: the preset modes live in the traits.
  template<typename T = LunosDACFan> void setup_presets_(long) {
    static_cast<T *>(this)->traits_.set_supported_preset_modes({"Auto", "Manual"});
  }

 public:
  LunosDACFan() : dac_(&Wire, 0x58) {}

  void set_boot_speed(int speed) { this->boot_speed_ = speed; }
  void set_boot_oscillation(bool osc) { this->boot_oscillation_ = osc; }
  void set_boot_preset(const std::string &preset) { this->boot_preset_ = preset; this->current_preset_ = preset; }

  void setup() override {
    dac_ = DFRobot_GP8403(&Wire, this->address_);

    if (dac_.begin() != 0) {
      ESP_LOGE("lunos", "GP8403 DAC not found at address 0x%02X", this->address_);
    }
    dac_.setDACOutRange(dac_.eOutputRange10V);

    this->traits_.set_oscillation(true);
    this->traits_.set_speed(true);
    this->traits_.set_supported_speed_count(8);
    this->setup_presets_(0);

    this->state = true;
    this->speed = this->boot_speed_;
    this->oscillating = this->boot_oscillation_;

    // Set initial preset via traits lookup so the pointer is valid
    this->set_preset_mode_(this->boot_preset_);

    uint16_t boot_mv = this->oscillating ? mv_osc[this->speed] : mv_sum[this->speed];
    dac_.setDACOutVoltage(boot_mv, 0);
    this->publish_state();
  }

  fan::FanTraits get_traits() override { return this->traits_; }

  void control(const fan::FanCall &call) override {
    if (call.get_state().has_value()) this->state = *call.get_state();
    if (call.get_speed().has_value()) this->speed = *call.get_speed();
    if (call.get_oscillating().has_value()) this->oscillating = *call.get_oscillating();

    // If preset is explicitly changed, remember it; otherwise restore current preset
    if (call.get_preset_mode() != nullptr) {
      this->current_preset_ = call.get_preset_mode();
    }
    this->set_preset_mode_(this->current_preset_);

    uint16_t voltage_mv = 750;
    if (this->state && this->speed > 0) {
      voltage_mv = this->oscillating ? mv_osc[this->speed] : mv_sum[this->speed];
    }
    dac_.setDACOutVoltage(voltage_mv, 0);
    this->publish_state();
  }
};

}  // namespace lunos_dac_fan
}  // namespace esphome
