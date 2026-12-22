#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include "esp_mac.h"
#include "nvs.h"
#include "mbedtls/base64.h"
#include "heartbeat-receiver.h"
#include "esphome/components/wifi/wifi_component.h"

namespace inverter {

struct ReceiverSettings {
  uint8_t version{};
  uint8_t slot{};
  std::array<uint8_t, 6> owner{};
  std::array<uint8_t, 6> transmitter{};
  char ap_name[33]{};
  char ap_password[64]{};
  char pair_key[65]{};
  std::array<uint8_t, 32> ota_key{};
};

inline ReceiverSettings &receiver_settings() {
  static ReceiverSettings settings;
  return settings;
}

inline BenchReceiver &configured_receiver() {
  const auto &s = receiver_settings();
  static BenchReceiver instance(s.slot, s.transmitter);
  return instance;
}

inline bool valid_settings(const ReceiverSettings &s) {
  std::array<uint8_t, 6> mac{};
  return s.version == 1 && s.slot < 2 && esp_read_mac(mac.data(), ESP_MAC_WIFI_STA) == ESP_OK &&
         s.owner == mac && (s.transmitter[0] & 1) == 0 &&
         std::any_of(s.transmitter.begin(), s.transmitter.end(), [](uint8_t v) { return v != 0; }) &&
         strnlen(s.ap_name, sizeof(s.ap_name)) > 0 &&
         strnlen(s.ap_name, sizeof(s.ap_name)) <= 32 &&
         strnlen(s.ap_password, sizeof(s.ap_password)) >= 8 &&
         strnlen(s.ap_password, sizeof(s.ap_password)) <= 63 &&
         strnlen(s.pair_key, sizeof(s.pair_key)) == 64 &&
         std::all_of(s.pair_key, s.pair_key + 64, [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
         }) &&
         std::any_of(s.ota_key.begin(), s.ota_key.end(), [](uint8_t v) { return v != 0; });
}

inline bool read_settings(ReceiverSettings &s) {
  nvs_handle_t handle;
  if (nvs_open("inv_receiver", NVS_READONLY, &handle) != ESP_OK)
    return false;
  size_t size = sizeof(s);
  const auto result = nvs_get_blob(handle, "config_v1", &s, &size);
  nvs_close(handle);
  return result == ESP_OK && size == sizeof(s) && valid_settings(s);
}

template<typename Ota> bool configure_receiver_management(Ota &ota) {
  auto &cfg = receiver_settings();
  if (!read_settings(cfg))
    return false;
  auto old = esphome::global_preferences->make_preference<esphome::wifi::SavedWifiSettings>(88491487UL, true);
  esphome::wifi::SavedWifiSettings previous{};
  if (old.load(&previous))
    return false;
  esphome::wifi::WiFiAP ap;
  ap.set_ssid(cfg.ap_name);
  ap.set_password(cfg.ap_password);
  ap.set_channel(6);
  esphome::wifi::global_wifi_component->set_ap(ap);
  ota.set_noise_psk(cfg.ota_key.data());
  return true;
}

inline bool migrate_settings(uint8_t slot, const std::array<uint8_t, 6> &owner,
                             const std::array<uint8_t, 6> &tx, const char *ap,
                             const char *password, const char *pair, const char *ota) {
  ReceiverSettings s{};
  s.version = 1;
  s.slot = slot;
  s.owner = owner;
  s.transmitter = tx;
  if (strlen(ap) >= sizeof(s.ap_name) || strlen(password) >= sizeof(s.ap_password) ||
      strlen(pair) >= sizeof(s.pair_key))
    return false;
  strcpy(s.ap_name, ap);
  strcpy(s.ap_password, password);
  strcpy(s.pair_key, pair);
  size_t ota_length = 0;
  if (mbedtls_base64_decode(s.ota_key.data(), s.ota_key.size(), &ota_length,
                           reinterpret_cast<const uint8_t *>(ota), strlen(ota)) != 0 ||
      ota_length != s.ota_key.size() || !valid_settings(s))
    return false;

  ReceiverSettings check{};
  if (read_settings(check))
    return std::memcmp(&check, &s, sizeof(s)) == 0;
  nvs_handle_t handle;
  if (nvs_open("inv_receiver", NVS_READWRITE, &handle) != ESP_OK)
    return false;
  const bool saved = nvs_set_blob(handle, "config_v1", &s, sizeof(s)) == ESP_OK &&
                     nvs_commit(handle) == ESP_OK;
  nvs_close(handle);
  return saved && read_settings(check) && std::memcmp(&check, &s, sizeof(s)) == 0;
}

inline bool parse_mac(const char *text, std::array<uint8_t, 6> &address) {
  if (strlen(text) != 17)
    return false;
  unsigned bytes[6]{};
  int consumed = 0;
  if (sscanf(text, "%2x:%2x:%2x:%2x:%2x:%2x%n", &bytes[0], &bytes[1], &bytes[2],
             &bytes[3], &bytes[4], &bytes[5], &consumed) != 6 || consumed != 17)
    return false;
  for (size_t i = 0; i < address.size(); ++i)
    address[i] = static_cast<uint8_t>(bytes[i]);
  return true;
}

}  // namespace inverter
