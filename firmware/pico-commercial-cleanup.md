# Pico-only licensing cleanup candidate (build 13108, not released)

Apply `pico-commercial-cleanup.patch` at the root of the
[dev4 corresponding source](https://github.com/SimpliDesigns/Milo-Speak/releases/tag/v1.31-dev4)
(`MiloSpeakOS/`, using `patch -p1`). Build with ESP-IDF 5.5.1 and
`idf.py -D MILO_PICO_ONLY=ON -D MILO_OTA_BUILD=13108 build`.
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
The clean candidate compiled to 2,053,888 bytes, fits either 3,080,192-byte OTA
slot, and its generated partition table is byte-identical to dev4's. No board
install, audio output, Wi-Fi transfer or rollback was verified. The published
update feed was not changed. Before a binary upload, complete the
[commercial release gate](../docs/commercial-release.md) on the exact staged
artifacts, supported by real hardware and package evidence.
