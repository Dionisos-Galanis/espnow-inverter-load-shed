# Build and configure

Start with the exact ESP32-C3 models listed in the README. Confirm the revision and use a documented installation method to get a compatible ESPHome baseline on each device. Save device-specific recovery data before replacing stock firmware and keep it private. An application OTA image is not a factory or full-flash image. Verify the existing OTA layout before uploading. Keep all outlets empty during initial setup.

## 1. Collect identities and keys

Use the **station MAC address** of each device, as reported by its previous firmware or by the router when it was connected. An AP's BSSID can differ. Slots on the air are 0 and 1. Slot 0 uses the transmitter's `receiver_1_key`; slot 1 uses `receiver_2_key`. For a one-receiver build, leave the unused slot on an unused locally administered MAC and give it a separate random key.

Install the tested ESPHome version in an isolated Python environment:

```sh
python -m pip install esphome==2026.10.0
```

The following Python commands print a fresh pairing key and OTA key respectively. Run each as often as needed and keep the output private.

```sh
python -c "import secrets; print(secrets.token_hex(32))"
python -c "import base64,secrets; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

## 2. Build the transmitter

Copy `transmitter/secrets.example.yaml` to `transmitter/secrets.yaml`. Set the receiver MACs, their two distinct 64-character hexadecimal keys, a unique AP password, and a random 32-byte base64 OTA key. For the supplied build-time substitutions, use an ASCII AP password of 16–32 letters and digits. Run:

```sh
python -m esphome compile transmitter/basic-r4.yaml
```

Use the generated **application OTA** image if uploading to an existing compatible ESPHome install. Use the OTA credentials of the **running** firmware in the upload client. After boot, the new AP is `Inverter-BASIC-R4` and the new device key applies.

## 3. Bootstrap each receiver once

Copy `receivers/secrets.example.yaml` to `receivers/secrets.yaml`. Enter that receiver's station MAC, the BASIC R4 station MAC, the slot number, and its matching pairing key. Choose a distinct AP name, AP password, and random OTA key. Use ASCII letters, digits or hyphens in the AP name and letters or digits in the password as above. Compile and save this per-device application OTA image under a private name before changing the secrets for another receiver.

```sh
python -m esphome compile receivers/s60tpf-bootstrap.yaml
```

The bootstrap records settings in the existing NVS partition and reads them back. It checks the actual MAC before writing and will not replace an existing valid record with different values. Its management AP and heartbeat come up only when the stored record is usable. Once provisioned, retain the two private receiver settings files so you can select the correct OTA key on the PC later.

For a baseline that requires different OTA credentials, use a separate upload-only YAML with those credentials and ESPHome's `upload --device <confirmed-ip> --file <built-image>`. The supplied client template is for the **new** encrypted OTA key, after bootstrap. A trusted legacy baseline without OTA encryption may need a documented one-time migration on an isolated link. [ESPHome native OTA migration](https://esphome.io/components/ota/esphome/).

## 4. Use one OTA file for future receiver updates

```sh
python -m esphome compile receivers/s60tpf-universal.yaml
python -m esphome upload receivers/ota-client.secret.yaml --device 192.168.4.1 --file <universal-ota-file>
```

Before the second command, copy `receivers/ota-client.secret.yaml.example` to `receivers/ota-client.secret.yaml`, select the target receiver's private `secrets.yaml`, and connect to that receiver's AP. Hold its button for about 3 seconds with the device already powered. Both receivers use the same AP-side IP, so verify the SSID and BSSID before each write. Keep the device powered during OTA. Ordinary app OTA leaves the NVS record in place. Missing, invalid, or erased settings leave the relay and management AP off in the universal image. A new bootstrap is then needed through a separately available recovery path. The universal image's constant is a code-generation sentinel; the management AP is enabled only after replacing it with a validated per-device OTA key.

The current implementation stores keys in ordinary NVS, not encrypted storage. Keep all dumps and per-device output binaries private. Do not erase flash or replace the partition table as part of an ordinary update.
