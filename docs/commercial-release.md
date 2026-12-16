# Commercial release gate

**No software check guarantees lawsuit immunity or certifies a product.**
This is a required Milo Speak release step, not a declaration that a build or
device is commercially cleared. Private experiments can be built but must not
be uploaded to the public update feed or distributed as retail software.

## Every build we intend to ship

1. Stage the exact customer files in a new directory. Inventory all firmware
   images, USB installers (including embedded payloads), SD files, source,
   bundled sounds/art/docs, and the origin of linked or embedded assets. Do
   not copy the prototype SD folder wholesale. For opaque binaries or inline
   assets, capture compiler/linker and asset-generation records; a file hash
   alone cannot identify embedded dependencies.
2. Record each input's version, SHA-256, upstream terms and notice files, and
   a human review that permits **both commercial use and redistribution** in
   the intended package. Check engine, weights, tokenizer, voice, datasets and
   recordings separately, including earlier fine-tuning stages. Do not infer
   weight rights from a code license, or give an unreviewed dependency a new
   license. Keep proof of the exact source and license. Add missing proof
   before shipping; remove or replace anything noncommercial/unclear.
3. Compile the exact source, produce its source archive, and include terms,
   attribution, and instructions for installing modified firmware where
   required. Keep firmware secrets and signing private keys out of every
   archive. Use the existing two-slot Wi-Fi layout, verify the signed app/index
   pair independently, and bench-test the announced update and recovery.
   Follow the [voice and Guide checklist](release-checklist.md).
4. Bind the recorded reviews to the exact staged files using the JSON
   manifest below. Run the gate **before uploading anything**, holding the
   old latest release until anonymous downloads of the new signed files
   match. Do not rename an unsuccessful release a commercial preview to
   sidestep the gate. A GitHub test passing on code changes is not permission
   to upload an unrelated binary.
5. For sales, use the `retail` channel for the exact customer package and
   verify final board power, heat, and electrical safety, applicable radio and
   labeling requirements in each market, and clearance of the brand and
   third-party names. Hardware and product evidence is separate from software
   compliance. Do not list commercial hardware until these checks are done.
   See [US FCC equipment rules](https://docs.fcc.gov/public/attachments/FCC-23-113A1_Rcd.pdf#page=2)
   and [USPTO clearance guidance](https://www.uspto.gov/trademarks/search/comprehensive-clearance-search-similar-trademarks).

## Gate invocation and manifest

```sh
python3 tools/commercial_gate.py ota path/to/final-staging path/to/review.json
```

Use `usb` for an installer/SD distribution and `retail` for a finished-device
package. The review JSON stays **outside** the staging folder (such as in a
private retained release record); do not put private reviewer records online.
The example template intentionally cannot pass. Fill:

- `channel` and monotone firmware `build`.
- `files`: relative-path → SHA-256 for every staged file, including each ZIP
  member with the literal syntax `name.zip!/path/inside`. Nested archives are
  not supported; use a flat staging package with one ZIP level. Filenames and
  SHA checks are guardrails, not an inspection of all bytes hidden in firmware
  or HTML installers.
- `inputs`: immutable component/model ID → license, exact input SHA-256,
  `source` and `license_evidence` HTTPS URLs, commercial and redistribution
  decisions, and paths to the packaged notice files in `files`. List every
  linked library, model, artwork, audio and other embedded input. For opaque
  binaries attach input/build-map evidence to the review. Retain the actual
  corresponding source under its own terms. A manifest assertion is not a
  substitute for reviewing the source and license.
- `checks`: status, reviewer, and SHA-256 of the retained evidence for each
  required review. Populate these with real completed reviews. Keep the
  supporting reports and the exact package together; if any bit, BOM,
  intended market, or dependency changes, recheck what changed.

The local validator fails closed on missing/extra/changed files, nested ZIPs,
certain known restricted model paths, obvious secrets, unsupported licenses,
missing notice files, absent recorded reviews, and wrong OTA app/index pairs.
It checks the OTA digest and format, **not** the signing certificate;
independently verify the existing cryptographic signature before upload.
GitHub owners who could publish assets manually must not bypass the check.
This change does not itself enforce branch protection or replace hardware lab
or legal review.

## Model decisions for the current Pico candidate

- Keep Pico, not optional Ito or SteerTTS. Do not publish their models or a
  runtime that lacks permission for the combined release.
- Keep Oído V2A and its separate LM **only from the original**
  [b5c8cd0 source](https://github.com/lokutor-ai/oido/tree/b5c8cd036d9c615dd3190add145482f0a28bebd4/models),
  with exact hashes pinned in the gate and
  [the original notices](https://github.com/lokutor-ai/oido/blob/b5c8cd036d9c615dd3190add145482f0a28bebd4/NOTICE).
  The acoustic file is CC BY-SA 4.0 and the LM is CC BY 4.0. The later upstream
  license expressly retains terms for earlier copies; do not fetch a floating
  latest asset or replace the original notices.
- Remove TinyTalk and its tokenizer from the customer image and disable their
  loader in the firmware. Keep Milo Guide and command routing separately.
- Exact microWakeWord bytes, embedded Milo models, audio samples, logos, and
  anything added later each require independent recorded review. No blanket
  approval for any repository or all files in any GitHub release.
- User-owned music is not a shipped asset. Review actual music and directory
  integrations, product labels and documentation before a retail release.
