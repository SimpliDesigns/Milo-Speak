# Milo Speak Startup — captive setup preview
ESP32-S3 prototype for the first screen of a future blank-board setup. It is NOT Milo Speak OS and does not install a release, permanently save Wi-Fi, or write files to SD. No device has been flashed. Do not flash this preview onto a working unit.

## Current packaging audit
Public v1.31-dev25 assets: milo-update.bin, milo-update.index, and corresponding source. The .bin is an application for an existing compatible installation; it is not a merged blank-board flash image. The current app maps separate oido and oido_lm flash partitions. It is not sufficient to copy those files to microSD without changing the app. GitHub's current release contains no separately installable SD pack. The older full USB installer is a distinct workflow; do not mix its OTA trust anchor with newer OTA assets without verification.

## Prototype
Milo-Setup-XXXXXX uses WPA3 and a fresh ten-digit password per window. Press + (GPIO15) to hear it. The browser can test 2.4 GHz Wi-Fi using the protected hotspot; credentials stay in RAM. The automatic captive pop-up is device-dependent; fallback http://192.168.4.1/. Hold Action (GPIO17) one second to reopen after timeout. Spoken digit files are not redistributed. Generate a local clip bank with make-digits.ps1 before building; public installers need independently cleared voice audio.

## Product integration
1. New hardware: one USB Web Serial install with bootloader, exact compatible partition table, startup app in an OTA slot and any distribution-cleared required flash model data; provision home Wi-Fi in the password-protected captive portal, not over USB. Keep the existing OTA update for deployed devices.
2. Startup joins Wi-Fi, validates the clock and TLS, checks a release signed by the deployed trust anchor, then streams the app to the inactive slot. Select only after exact image size, digest and ESP image checks pass. Preserve rollback; require real app startup, SD and model health before accepting it. No implicit firmware release should be promoted from a dev channel.
3. For each authorized SD asset, use a signed file manifest with bounded rooted paths, expected lengths and hashes, free-space preflight, a temporary file and publish-by-rename after validation; never overwrite user files or format on failure. Old or noncommercial variants must not be silently redistributed. Support reconnect/power-loss resume or clean retry.
4. Final firmware hosts first-run settings, authorizes writes with Action and shuts down the open AP when done. Keep the setup AP protected, access scoped to the setup interface, and no credentials in logs. Blank-board, interrupted download, wrong card size, and installed-device upgrade must be tested separately.

The included SD tools produce an unsigned starter ZIP and digest manifest from an explicit allowlist; they do not write the card or download models. The config_merge.c helper adds only missing release defaults, including defaults selected as true, without rewriting existing values. Recovery packaging and that helper are not yet connected to the running Milo OS.

Build in an ESP-IDF 5.5.6 terminal: idf.py set-target esp32s3; idf.py build. The prototype uses the ESP-IDF captive_portal DNS helper (CC0/public domain); source notice retained.



Generate the sample ZIP with `python pack_sd.py sd-example sd-example/catalog.json sd-defaults-example.zip`. It contains defaults and the release-feed setting, not a complete firmware or model bundle.

Host check (Linux, cJSON development headers):

`cc -Wall -Wextra -Werror $(pkg-config --cflags libcjson) main/config_merge.c test_config_merge.c $(pkg-config --libs libcjson) -o /tmp/milo-config-test && /tmp/milo-config-test`
