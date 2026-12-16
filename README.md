# Milo Speak

Release workspace for the standalone ESP32-S3 voice companion.

[Latest Wi-Fi preview and matching source](https://github.com/SimpliDesigns/Milo-Speak/releases/latest)

## Try Wi-Fi updates

> **USB dev1 known issue:** GitHub’s signed download redirect can overflow dev1’s HTTP request buffer. If Milo says it couldn’t reach the update releases, don’t change the SD card or Wi-Fi password to work around it. Install the corrected **1.31 dev3 USB bootstrap** first; dev1 cannot fetch this repair over Wi-Fi.

This is a development preview for ESP32-S3 N16R8 using the default Pico voice, not the optional Steer pack. Install the **1.31 dev3 USB bootstrap** once using desktop Chrome or Edge. USB 1.30 is USB-only. Keep the full 1.30 installer for serial recovery.

1. Save a plain-text file named `milo/ota-repo.txt` on the existing SD card, containing only `SimpliDesigns/Milo-Speak`. Restart Milo.
2. With working Wi-Fi and synchronized time, say **“Check for updates.”** Two soft purple pulses while idle indicate that a newer, compatible signed update is available.
3. Say **“Install update.”** Press Action after Milo asks to download, then again after verification to install and restart. Music and alarms take priority.

GitHub serves the release assets `milo-update.index` and `milo-update.bin`. The device checks that the signed build is newer and compatible. The corresponding source archive is attached to the release. Do not place the GitHub binary on the SD card or flash it directly via USB.

The firmware built and passed software checks. Download, slot switching, and rollback on a physical Milo have not yet been verified.

See [the development notes](docs/1.31-dev-preview.md) for build and verification details.
