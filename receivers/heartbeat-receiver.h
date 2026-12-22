#pragma once

#include "esp_random.h"
#include "heartbeat.h"

namespace inverter {

class BenchReceiver {
 public:
  explicit BenchReceiver(uint8_t slot, std::array<uint8_t, 6> transmitter)
      : slot_(slot), transmitter_(transmitter) {}
  void tick(esphome::espnow::ESPNowComponent &radio, const char *key, uint32_t now) {
    if (valid_count_ != 0 && now - last_valid_ >= HEARTBEAT_TIMEOUT)
      valid_count_ = 0;
    if (pending_ && now - request_at_ >= CHALLENGE_TIMEOUT)
      pending_ = false;
    if (pending_ || now - request_at_ < REQUEST_INTERVAL)
      return;

    request_at_ = now;
    request_[0] = 1;
    request_[1] = 1;
    request_[2] = slot_;
    esp_fill_random(request_.data() + 3, 16);
    if (!authenticate(key, request_.data(), request_.data() + BODY_SIZE))
      return;
    pending_ = radio.send(transmitter_.data(), request_.data(), request_.size()) == ESP_OK;
  }

  void receive(const uint8_t *data, size_t size, const char *key, uint32_t now) {
    if (!pending_ || now - request_at_ >= CHALLENGE_TIMEOUT || size != request_.size() ||
        data[0] != 1 || data[1] != 2 || data[2] != request_[2] ||
        std::memcmp(data + 3, request_.data() + 3, 16) != 0)
      return;

    uint8_t tag[TAG_SIZE];
    if (!authenticate(key, data, tag))
      return;
    uint8_t difference = 0;
    for (size_t i = 0; i < TAG_SIZE; ++i)
      difference |= tag[i] ^ data[BODY_SIZE + i];
    if (difference != 0)
      return;

    pending_ = false;
    if (valid_count_ != 0 && now - last_valid_ >= HEARTBEAT_TIMEOUT)
      valid_count_ = 0;
    last_valid_ = now;
    if (valid_count_ < QUALIFY_COUNT && ++valid_count_ == QUALIFY_COUNT)
      qualified_at_ = now;
  }

  bool led_on(uint32_t now) const {
    const auto age = now - last_valid_;
    if (valid_count_ == 0 || age >= HEARTBEAT_TIMEOUT)
      return false;
    return age < 300 || qualified(now);
  }

  bool qualified(uint32_t now) const {
    return valid_count_ == QUALIFY_COUNT && now - last_valid_ < HEARTBEAT_TIMEOUT &&
           now - qualified_at_ >= RESTORE_DELAY;
  }

 private:
  static constexpr uint32_t HEARTBEAT_TIMEOUT = 3500;
  static constexpr uint32_t RESTORE_DELAY = 60000;
  static constexpr uint32_t REQUEST_INTERVAL = 1000;
  static constexpr uint32_t CHALLENGE_TIMEOUT = 1600;
  static constexpr uint8_t QUALIFY_COUNT = 10;
  const uint8_t slot_;
  const std::array<uint8_t, 6> transmitter_;
  Frame request_{};
  uint32_t request_at_{0};
  uint32_t last_valid_{0};
  uint32_t qualified_at_{0};
  uint8_t valid_count_{0};
  bool pending_{false};
};

}  // namespace inverter
