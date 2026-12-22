# Milo Speak

Release workspace for the standalone ESP32-S3 voice companion.

[Latest signed firmware and matching source](https://github.com/SimpliDesigns/Milo-Speak/releases/latest)

## Updates are cumulative

Every compatible Wi-Fi release contains a **complete Milo Speak OS application**, not a patch that depends on installing previous releases. The device downloads the latest `milo-update.index` and `milo-update.bin`, checks the signed build number, compatible layout/profile, image length and SHA-256, and writes the entire application to its inactive firmware slot. It then reboots into that application and validates its boot health.

You can skip intermediate releases. For example, an installation on build 13135 can update directly to 13138. You do not need to install builds 13136 or 13137 first. This applies to already compatible installations using the current signed update trust key and partition layout.

Updates do **not** erase the entire ESP32-S3, its internal preferences, provisioned speech model partitions, or your SD card. Music, reminders, notes, configuration and other personal data are kept. The current bootloader and separately provisioned model assets remain unless a future release explicitly requires a compatible migration or recovery installer. Do not attempt a whole-chip erase or write the OTA binary over arbitrary flash addresses.

## Install an update

Milo Speak uses the ESP32-S3 N16R8 with 16 MB flash, 8 MB PSRAM and the current Pico voice profile.

1. For a device already able to receive signed Wi-Fi updates, keep `milo/ota-repo.txt` on the existing SD card with the single line `SimpliDesigns/Milo-Speak`.
2. Connect Milo to Wi-Fi and wait for its clock to synchronize. Leave it idle, with no music or active timer.
3. Double-tap Action to check, download and install the latest compatible signed firmware. Keep power connected until Milo restarts. A slow purple chase (or purple heartbeat with one LED) means an update is available. Milo checks automatically about every five minutes when idle and online.
4. Ask **“What version are you running?”** to check the installed build.

Alternatively, say **“Check for updates,”** then **“Install update.”** Follow the physical Action-button confirmation prompts.

If Milo cannot connect to Wi-Fi, a compatible **USB firmware install** can update the application without erasing SD files or internal data. The USB recovery/bootstrap procedure depends on the installed partition layout and signing enrollment; use the matching installer, not a whole-chip erase.

> Older USB-only builds or dev1's original HTTP redirect bug may require a one-time compatible USB bootstrap. See [the historical development notes](docs/1.31-dev-preview.md).

## Settings and listening

Starting with build 13138 (v1.31-dev30), valid explicit brightness, volume and voice values in `milo/config.json` are used at startup instead of stale internal preferences. Live adjustments update only the changed levels while keeping other keys. Shut down Milo before removing or editing its SD card, then restart it to apply the edited settings.

The current firmware includes playback-reference echo cancellation for wake-word detection during music and speech. It is not a separate update or downloadable add-on. With `action_only` disabled, the firmware attempts to suppress its own audio and detect the wake word in the remaining microphone signal. The algorithm has passed host-level tests, but reliable interruption while audible music is playing still requires physical acoustic testing; its presence does not guarantee successful wake detection at every volume.

## Release files

- `milo-update.bin` — full compatible firmware app image.
- `milo-update.index` — signed manifest checked by the device.
- Matching named source ZIP — exact build source, attached to each release. GitHub's automatically generated source archives reflect the repository tag rather than this supplied build source.

Build 13138 passed the native compile, signed-image verification and on-device USB boot-health gate. The latest compatible release is always linked above. Firmware files are not a replacement for existing SD-card user data or a factory-provisioning image.
