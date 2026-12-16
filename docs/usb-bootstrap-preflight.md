# USB bootstrap preflight (development only)

The verified USB 1.30 installer contains a compiled app and one OTA app slot. It does not include editable source. Its app is 2,264,592 bytes; the existing 0x240000 slot leaves 94,704 bytes before linking a download client and verification. Adding a second slot requires installing a compatible partition table and rollback-enabled bootloader over USB.

ESP-IDF's partition generator accepted both development layouts for 16 MiB:
- Keep the Oído recognition images at their existing offsets. Make the optional SteerTTS area a second 0x240000 application slot. This is not suitable for a device that must retain SteerTTS.
- A roomier layout uses two 0x2f0000 slots, but requires moving both Oído model images and dropping the optional Steer flash layout. This is a different signed compatibility target, not a drop-in replacement.

Neither layout has a shipped compatible application. Do not flash a partition file alone, chip-erase the user device, or take a build made from older sources and label it a 1.30-compatible release.

The onboard music light component is separate from the update heartbeat. Integrate it in automatic light-show mode on the onboard LED only. Supply feature cues from synchronized playback, reset on show-stop or track change, preserve the external strip rendering and normal status/volume priorities. Normal music without light-show mode is unchanged. Its host test covers transient response, hue, recovery, pulse spacing and output cap. No device validation has been done.

The release feed, trust key, signed packages, hardware recovery and final USB installer remain pending.
