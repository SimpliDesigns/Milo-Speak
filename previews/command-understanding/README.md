# Build 13134 candidate: offline command matching

The embedded recognizer/model and command handlers are retained. A compact
whole-phrase table with composable request frames expands complete, recognized
command wording without storing thousands of strings. “Playing music” maps
to “play music” (same SD-first request, not a song named “playing music”).
The structured keyword table remains available for short action + object
pairs, and extended multi-word matching compares bounded spelling edits
with intact words as anchors.

A fuzzy whole-phrase correction only maps to an allowlisted action when the
best canonical command is sufficiently ahead of a different runner-up.
For state changes this is a proposal, not execution: an explicit “yes” is
required and an in-progress track must still match. Protected operations
such as update installation and device pairing are not newly inferred.
Song titles, paired-device aliases, numbers, and other argument text are not
filled in by the new whole-phrase matching. Existing action-specific parsers
retain their own validation and safeguards. Timers still require a duration
with units; a missing duration produces a follow-up instead of creating a
timer. Milo Guide and the spoken keyword list describe the new behavior.

## Verification
- Standalone grammar/keyword regression:
  `g++ -std=c++17 -O2 -Wall -Wextra -Werror -Imain tests/command_lookup133.cpp -o /tmp/lookup && /tmp/lookup`
- Production-route test: `IDF_PATH=<SDK> bash tests/run.sh --command-lookup`.
- `--lookup-probe` exercises the actual routing logic with reset state per line
  for the held-out baseline/candidate comparison. Host stubs don't test
  voice acoustics, device radios, or the physical ESP32.

Release gate: not approved for OTA. Before the final title-prompt correction,
the standalone matcher handled 21,672 unique composed aliases. The fresh
30-positive blind suite tied dev25 at 14/30; measured hard negatives improved
from 14/15 to 15/15, including invalid volume language. Previously exposed
cases are regression tests, not evidence of blind generalization. The host
fixture does not have the named music tracks and cannot fully assess catalog
payload routing. Rerun after each source change and require a separate native
ESP32 build and hardware verification. Do not interpret grammar count as
speech recognition accuracy or as every known command.

## Second pass: alternatives and music fixture
An optional recovery uses only closely scored final alternate transcripts
from the same activated turn. It does not rewrite a duration, level,
recipient or title from an alternative transcript. A contradictory or
protected interpretation vetoes the alternative. State changes still use
the user's explicit confirmation; a read-only level report does not set volume.
Use `tests/run.sh --beam-lookup` for the simulated alternate routing test.
This is not an acoustic evaluation of actual alternate transcripts.

A local catalog of synthetic WAV fixtures was added to the test harness, not
to the firmware. The hardest transcript-only blind set then scored 15/30 on
dev25 and 16/30 on the expanded candidate, with 14/15 vs 15/15 safe negatives.
The difference is modest, so these results still do not clear a release gate.

## Phonetic recovery and latest host checks
Closed word-level phonetic aliases can propose an existing full action without
editing the payload. Split “timer” forms still require exact full durations and
a separate yes. On the 32-case realistic transcript suite, baseline identified
10, and the first blind candidate identified 15 (12 direct, 3 confirmation).
After inspecting the errors, the refined candidate identified 20 of those same
32 (16 direct, 4 confirmation); this later score is a regression result, not
blind. All 15 hard negatives in that suite preserved tracked state. The older
30-case suite now identifies 26 in regression and avoids all 15 unsafe inputs.
Passed production route checks for music aliases, timer parse and speech
recovery, reminder, keyword, appearance lights, built-in apps, and controlled
alternate transcripts. Target native build and physical recognition remain
separate and unverified for this candidate.

## Applying this source candidate
Apply the included patch with `patch -p1` at the root of the official
[dev25 corresponding source](https://github.com/SimpliDesigns/Milo-Speak/releases/tag/v1.31-dev25)
(MiloSpeakOS-13133-Corresponding-Source.zip, SHA-256
`9fec9561d4e1b61ec3f450ec932b5e432a168d4ed935adb99197d0cb95096ad2`).
No binaries, model weights or release signing materials are part of this patch.
This changes command interpretation after speech recognition; it does not
claim to fix wake-word detection over audible playback.
