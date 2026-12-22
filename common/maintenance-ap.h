#pragma once

#include <cstdint>
#include "esp_wifi.h"

namespace inverter {

// ESPHome owns the AP configuration and DHCP server. Only the AP interface
// is toggled here. The already active STA interface carries ESP-NOW.
class MaintenanceAp {
 public:
  void request(uint32_t now) {
    last_use_ = now;
    if (initialized_)
      open_requested_ = true;
  }

  void ota_started() { ota_active_ = true; }

  void ota_failed(uint32_t now) {
    ota_active_ = false;
    last_use_ = now;
  }

  void tick(uint32_t now) {
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) != ESP_OK)
      return;
    if (!initialized_) {
      // Wait for the normal boot sequence to bring up ESP-NOW's STA interface.
      if (mode != WIFI_MODE_APSTA)
        return;
      initialized_ = true;
      last_use_ = now;
    }

    if (open_requested_) {
      if (mode == WIFI_MODE_APSTA || (mode == WIFI_MODE_STA && esp_wifi_set_mode(WIFI_MODE_APSTA) == ESP_OK))
        open_requested_ = false;
      return;
    }
    if (mode != WIFI_MODE_APSTA || ota_active_)
      return;

    wifi_sta_list_t stations{};
    if (esp_wifi_ap_get_sta_list(&stations) != ESP_OK || stations.num != 0) {
      last_use_ = now;
      return;
    }
    if (now - last_use_ >= IDLE_WINDOW && esp_wifi_set_mode(WIFI_MODE_STA) == ESP_OK) {
      // Retain the same channel even if the driver changes its default
      // following AP_STOP. No STA scan or association is configured.
      uint8_t channel = 0;
      wifi_second_chan_t secondary = WIFI_SECOND_CHAN_NONE;
      if (esp_wifi_get_channel(&channel, &secondary) == ESP_OK && channel != CHANNEL)
        esp_wifi_set_channel(CHANNEL, WIFI_SECOND_CHAN_NONE);
    }
  }

 private:
  static constexpr uint32_t IDLE_WINDOW = 60000;
  static constexpr uint8_t CHANNEL = 6;
  uint32_t last_use_{0};
  bool initialized_{false};
  bool open_requested_{false};
  bool ota_active_{false};
};

inline MaintenanceAp &maintenance_ap() {
  static MaintenanceAp maintenance;
  return maintenance;
}

}  // namespace inverter
