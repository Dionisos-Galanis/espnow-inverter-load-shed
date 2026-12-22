#pragma once

#include <array>
#include <cstring>
#include <psa/crypto.h>
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esphome/components/espnow/espnow_component.h"

namespace inverter {

// Version, direction (1=request, 2=response), receiver slot, 128-bit nonce, HMAC.
constexpr size_t BODY_SIZE = 19;
constexpr size_t TAG_SIZE = 32;
using Frame = std::array<uint8_t, BODY_SIZE + TAG_SIZE>;

inline bool authenticate(const char *key, const uint8_t *body, uint8_t *tag) {
  if (std::strlen(key) != 64 || psa_crypto_init() != PSA_SUCCESS)
    return false;
  auto attributes = psa_key_attributes_init();
  psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
  psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE);
  psa_set_key_algorithm(&attributes, PSA_ALG_HMAC(PSA_ALG_SHA_256));
  mbedtls_svc_key_id_t id{};
  if (psa_import_key(&attributes, reinterpret_cast<const uint8_t *>(key), 64, &id) != PSA_SUCCESS)
    return false;
  size_t length = 0;
  const auto status = psa_mac_compute(id, PSA_ALG_HMAC(PSA_ALG_SHA_256),
                                      body, BODY_SIZE, tag, TAG_SIZE, &length);
  psa_destroy_key(id);
  return status == PSA_SUCCESS && length == TAG_SIZE;
}

class Heartbeat {
 public:
  void receive(const uint8_t *source, const uint8_t *data, size_t size,
               const char *first_key, const char *second_key) {
    if (size != Frame{}.size() || data[0] != 1 || data[1] != 1 || data[2] > 1)
      return;
    uint8_t expected[TAG_SIZE];
    if (!authenticate(data[2] == 0 ? first_key : second_key, data, expected))
      return;
    uint8_t difference = 0;
    for (size_t i = 0; i < TAG_SIZE; ++i)
      difference |= expected[i] ^ data[BODY_SIZE + i];
    if (difference != 0)
      return;
    auto &slot = slots_[data[2]];
    std::memcpy(slot.address.data(), source, slot.address.size());
    std::memcpy(slot.response.data(), data, BODY_SIZE);
    slot.response[1] = 2;
    slot.pending = true;
  }

  void send(esphome::espnow::ESPNowComponent &radio, const char *first_key, const char *second_key) {
    for (size_t i = 0; i < slots_.size(); ++i) {
      auto &slot = slots_[i];
      if (!slot.pending)
        continue;
      slot.pending = false;
      if (authenticate(i == 0 ? first_key : second_key, slot.response.data(),
                       slot.response.data() + BODY_SIZE)) {
        radio.send(slot.address.data(), slot.response.data(), slot.response.size(), [](esp_err_t) {});
      }
    }
  }

 private:
  struct Slot {
    std::array<uint8_t, 6> address{};
    Frame response{};
    bool pending{false};
  };
  std::array<Slot, 2> slots_{};
};

inline Heartbeat &heartbeat() {
  static Heartbeat instance;
  return instance;
}

}  // namespace inverter
