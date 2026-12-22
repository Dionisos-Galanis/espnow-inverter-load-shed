# ESP-NOW inverter load shedding

[Українською](README.uk.md)

Each SONOFF S60TPF receiver sends an ESP-NOW challenge to the mains-powered SONOFF BASIC R4. The BASIC R4 sends an authenticated heartbeat reply to that receiver. When mains power disappears, valid replies stop and the receivers switch their outlets off. When mains power returns, each receiver qualifies the link again before energizing its relay. A router, cloud account, or Home Assistant server is unnecessary during normal operation.

```text
Power: mains side → BASIC R4; inverter-backed supply → S60TPF receivers
ESP-NOW channel 6: S60TPF → challenge → BASIC R4
                   BASIC R4 → heartbeat reply → S60TPF
```

This diagram describes roles, not electrical wiring. The transmitter relay is held OFF, and its power source must reflect the actual transition to backup power. The outlets must remain powered for the receiver logic to operate.

## What was tested

- One SONOFF BASIC R4 and two SONOFF S60TPF, all ESP32-C3, with ESPHome 2026.10.0 and ESP-IDF 5.5.6.
- Approximately 3–4 s visually observed from transmitter power loss to receiver indication going OFF. The configured deadline is 3.5 s after the last valid heartbeat.
- Receiver startup and recovery require ten valid answers followed by 60 s without a heartbeat timeout. Relay switching was tested on the bench, including with a test load. The observed timing is approximate.
- One receiver firmware for both units, per-device settings in NVS, authenticated heartbeat and encrypted OTA. The separate maintenance access points open for about a minute after boot or after holding the button for about three seconds. The button does not control the relay.

This release provides source and build instructions. Firmware images, credentials, device dumps, and user-specific data are kept out of the repository.

## Get started

1. Read the [setup and provisioning guide](docs/setup.md).
2. Register each device's own Wi-Fi station MAC and create private keys. Build the transmitter and a one-time bootstrap image per receiver. Both configured receivers can subsequently use the same universal OTA file.
3. Follow the [bench checks](docs/testing.md) with the outputs empty before using any load.

Remote switching is outside the scope of this version. This project is a load-management aid. Mains work, overcurrent protection, load suitability and safe installation require independent assessment by a qualified person.

Original project code is [MIT licensed](LICENSE). See [third-party notices](THIRD_PARTY.md) before redistributing anything built with ESPHome.
