# Pico-only licensing cleanup candidate (build 13112, not released)

Apply `pico-commercial-cleanup.patch` at the root of the
[dev4 corresponding source](https://github.com/SimpliDesigns/Milo-Speak/releases/tag/v1.31-dev4)
(`MiloSpeakOS/`, using `patch -p1`). Build with ESP-IDF 5.5.1 and
`idf.py -D MILO_PICO_ONLY=ON -D MILO_OTA_BUILD=13112 build`.
The patch disables and removes the TinyTalk runtime loader and its two model
references. It also removes the special prerecorded food replies from the app;
Pico reads the same replies instead. Do not include the unused
`main/food_clips.inc` in the new source archive. Hand-written short stories remain. Milo Guide, device commands,
Pico, and both OTA partitions are retained. Any caller asking for freeform chat
gets an explicit unavailable response. Future replacement models need a new
provenance review, not an exception.

Do not include the following files in any newly produced release SD image:
`milo/models/model_neo_q4.bin` and `milo/models/tok_neo.bin`. Never overwrite
owners' SD cards to enforce this: the candidate ignores those older files.
Do not create a customer image from an old private/prototype SD folder.
The clean candidate compiled to 2,055,376 bytes, fits either 3,080,192-byte OTA
slot, and its generated partition table is byte-identical to dev4's. No board
install, audio output, Wi-Fi transfer or rollback was verified. The published
update feed was not changed. Before a binary upload, complete the
[commercial release gate](../docs/commercial-release.md) on the exact staged
artifacts, supported by real hardware and package evidence.

## Persistent light show
Say “start light show” (also “start lightshow”) or name a style. This sets the
preference even when there is no song. It is retained across tracks, after
stopping music, and across restart. Say “stop light show” to turn it off
persistently. This does not start/stop/resume music. No show runs when there
is no music playing, and each track's choreography data is still discarded.
Milo Guide documents both commands. No SD card updates are required.
Legacy device behavior is unchanged unless it receives a new build.

The routed host test `bash tests/run.sh --light-preference` passed idle enable,
track skip, stop, saved preference reload, off, negation, keeping playback
paused, and reporting storage failure. Real ESP32 NVS persistence and listening
are not yet bench-tested.

Hands-free wake during music is still an experimental **opt-in**: add the JSON
boolean `"experimental_music_wake": true` inside `milo/config.json`, reboot,
say the selected wake phrase and wait for the listening indication. The robust
fallback during music is Action, then the command directly. This change does
not promote the experimental wake feature or change its default.

## Experimental playback wake buffer fix
Firmware now serializes the small speaker-reference writes and snapshots.
Previously a writer racing a snapshot discarded a block and reset the
entire 160 ms history, which could repeatedly leave the wake detector without
a usable playback reference. The wake threshold and option default are
unchanged. The host contention test fails against dev4 and passes with this
patch. It does **not** prove acoustic wake recall on the real board.

In serial, the `MiloBarge` lines report the loaded setting, when the speaker
reference is ready, and whether a wake hypothesis passed the echo guard.
No microphone audio or Wi-Fi credentials are included in these lines.

## Spoken update commands
The updater accepts “install up date” and similar exact split-word variants
in addition to “update Milo”. Guide recognizes them too. Disconnected Wi-Fi
and an unsynced clock produce different replies. The physical confirmations
are unchanged. No SD changes are required.
