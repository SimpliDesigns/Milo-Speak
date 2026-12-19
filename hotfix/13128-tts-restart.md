# Candidate TTS restart correction, build 13128
Status: source candidate, not a tested device image or a published release.
Reported regression: reset during spoken answer on 13127 (including asking for the time).
Exact serial reset reason/backtrace is not yet available. Candidate mitigates two
new risks without modifying the trusted OTA public key, partitions, wake model,
Pico data files, or the core voice-command model:
- Explicit on-demand Matter startup, deferred until voice is idle, with
  increased heap admission reserves, plus an admission check after worker creation.
  First pairing/control command after boot may request startup; repeat it when
  ready. During active Matter operations only, automatic playback wake is paused.
- The microphone task now has 8192 bytes rather than 5120 of stack, and its
  2.5 KiB PCM/frame scratch lives in PSRAM. A stack high-water guard protects
  playback-wake inference, and the task yields even during DMA backlog.
- Serial diagnostic logs identify reset reason, speech start/end, and memory/stack
  headroom without printing input audio, words, network credentials or pairing code.
- Host Matter policy and echo/handoff tests passed. Native build, actual speech,
  power/brownout checking, playback-wake, Matter commissioning, and OTA signing
  remain required. Do not present this source candidate as a verified firmware fix.
Build: pinned ESP-IDF 5.5.x as in corresponding 13127 source. Run reconfigure with
-D MILO_PICO_ONLY=ON -D MILO_OTA_BUILD=13128, apply tools/patch_matter_sdk.py, then build.
Verify unchanged partition table and public trust key. Sign in the existing local
Windows signing workflow; never export the private key. Publish only after checks.
