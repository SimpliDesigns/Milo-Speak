# Milo Speak

Private source and release workspace for the standalone ESP32-S3 voice companion.

## Update status

- USB 1.30 is a legacy USB-only build. Do not advertise it to devices as a Wi-Fi update.
- Current work: the update-ready LED renderer is implemented and host-tested. It is not yet included in any flashable build.
- The repository stays private. Before enabling direct, keyless downloads, choose a release endpoint and clear the exact distributed binaries and assets. Never embed a GitHub access token in Milo or store signing secrets in the repository.

## Release pair

After the Wi-Fi bootstrap is built and verified, each compatible version should have a tagged desktop USB installer and a matching signed Wi-Fi app update. Mark legacy or recovery-only versions USB-only. Do not offer unsupported versions on the device feed. Preserve the SD card and serial recovery path.

## Purple update indicator

[`firmware/update_heartbeat.hpp`](firmware/update_heartbeat.hpp) renders two soft purple pulses, once every three seconds, while the device is idle and has confirmed a newer compatible update. It never triggers from a failed lookup, an unsigned version claim, or a release for another board or flash layout. It yields to music, alarms, timers, mute and other active LED states.

Future firmware integration: the updater verifies the signed release metadata, checks board/layout and a strictly newer allowed version, then publishes a synchronized `UpdateNotice` to the LED task. Clear the snapshot on a confirmed withdrawal, successful install, or expiry; don't turn a network error into an available update. The LED task uses the existing idle-state arbitration, pixel order and brightness cap. Installation remains user-confirmed; the indicator does not download, flash, or reboot.

```sh
g++ -std=c++17 -Wall -Wextra -Werror tests/update_heartbeat_test.cpp -o /tmp/milo-heartbeat-test
/tmp/milo-heartbeat-test
```

## First Wi-Fi-capable firmware

Start with a desktop USB bootstrap chosen for the exact hardware and model layout. It needs a second app slot, a trusted signing public key and bootloader rollback. Verify that an interrupted download leaves the current version selected and that a failed health check on the next boot rolls back. Test both slots on real hardware before publishing. Keep automatic checks separate from installation, and never promote an unverified firmware release.
