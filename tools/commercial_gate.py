#!/usr/bin/env python3
"""Fail closed on unreviewed commercial release bytes. This is not legal clearance."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import stat
import sys
import zipfile

MAX = 128 * 1024 * 1024
MAX_FILES = 10000
CHANNELS = {"ota", "usb", "retail"}
LICENSES = {
    "MIT", "Apache-2.0", "BSD-2-Clause", "BSD-3-Clause", "ISC", "Zlib",
    "CC0-1.0", "CC-BY-4.0", "CC-BY-SA-4.0", "GPL-3.0-only",
    "GPL-3.0-or-later", "LGPL-2.1-or-later", "LGPL-3.0-or-later",
    "LicenseRef-Public-Domain", "LicenseRef-Milo-Original",
    "LicenseRef-Espressif-Reviewed-Exception",
}
CORE_INPUTS = {"application-code", "pico-voice", "oido-v2a-original", "oido-v2-lm-original"}
BASE_CHECKS = {"linked_and_embedded_inputs", "model_and_dataset_provenance",
               "license_compatibility_and_notices", "source_and_installation",
               "no_credentials_or_private_keys", "ota_and_rollback", "guide_and_keywords"}
RETAIL = {"final_hardware_safety", "radio_and_labeling", "brand_clearance",
          "market_and_product_review"}
PIN = {
 "oido-v2a-original": ("CC-BY-SA-4.0","401db1f5e7789cef76c2953c108778539eb668aef9524e82bff7ea3e265c07ef"),
 "oido-v2-lm-original": ("CC-BY-4.0","8329a4c94992653f6d1592be1d7747f2d3009473767d0d25c81c17a72af91283"),
}
OLD_OIDO = "b5c8cd036d9c615dd3190add145482f0a28bebd4"
DENIED = re.compile(r'(?:^|[/_. !-])(?:steertts|tiny[-_]?talk|lokutor[-_]?ito)(?:$|[/_. !-])',re.I)
DENIED_FILE = {"model_neo_q4.bin", "tok_neo.bin", "ito_female.pt", "ito_male.pt",
               "ito_female_esp32s3.bin", "ito_male_esp32s3.bin"}
SECRET = re.compile(br"-----BEGIN (?:[A-Z0-9]+ )*PRIVATE KEY-----|github_pat_[A-Za-z0-9_]{30,}|gh[pousr]_[A-Za-z0-9]{35,}")
SHA = re.compile(r'^[a-f0-9]{64}$')

def must(condition, what):
    if not condition:
        raise ValueError(what)

def valid_path(name):
    return (isinstance(name,str) and 0 < len(name) <= 280
            and all(x not in name for x in ('\\', '\x00', ':'))
            and not name.startswith('/') and
            all(x not in ('','.','..') for x in name.split('/')))

# Mbed TLS key parsers can link empty, NUL-terminated format markers into the
# exact flash image. A marker followed by a newline and PEM data is not exempt.
PARSER_CONSTANT = re.compile(
    br"-----BEGIN (?:(?:RSA|EC|ENCRYPTED) )?PRIVATE KEY-----"
    br"\x00{1,3}-----END (?:(?:(?:RSA|EC|ENCRYPTED) )?PRIVATE|RSA PUBLIC) KEY-----"
)

def read_digest(f, *, app_image=False):
    h=hashlib.sha256(); seen=0; overlap=b''
    while block := f.read(1<<20):
        seen+=len(block)
        must(seen<=MAX, "file exceeds gate size limit")
        scan = overlap + block
        for hit in SECRET.finditer(scan):
            # Ignore neither token strings nor textual PEM, even in an app image.
            if app_image and PARSER_CONSTANT.match(scan, hit.start()):
                continue
            raise ValueError("possible secret material in package")
        overlap=block[-200:]
        h.update(block)
    return h.hexdigest()

def safe_payload(name):
    must(valid_path(name), f"unsafe release path: {name!r}")
    leaf=PurePosixPath(name).name.lower()
    documentary=leaf.endswith((".md",".txt")) and any(x in leaf for x in ("license","notice","terms","readme"))
    must(leaf not in DENIED_FILE and (documentary or not DENIED.search(name)),f"restricted dependency: {name}")

def inventory(root):
    actual={}; folded=set()
    def record(key,stream):
        safe_payload(key)
        must(key.casefold() not in folded, f"duplicate release path: {key}")
        folded.add(key.casefold())
        must(len(actual)<MAX_FILES,"release contains too many entries")
        actual[key]=read_digest(stream, app_image=(key=="milo-update.bin"))
    must(root.is_dir() and not root.is_symlink(),"artifact directory must not be a symlink")
    for p in sorted(root.rglob('*')):
        must(not p.is_symlink(),f"symlink in artifact tree: {p.name}")
        if p.is_dir():continue
        must(p.is_file(),f"not a regular release file: {p.name}")
        name=p.relative_to(root).as_posix()
        with p.open("rb") as f: record(name,f)
        if p.suffix.lower()==".zip":
            with zipfile.ZipFile(p) as z:
                members=z.infolist()
                must(len(members)<=MAX_FILES and sum(x.file_size for x in members)<=MAX,
                     f"ZIP exceeds review limit: {name}")
                for x in members:
                    safe_payload(x.filename.rstrip('/'))
                    must(not stat.S_ISLNK(x.external_attr>>16),f"ZIP symlink: {x.filename}")
                    if x.is_dir():continue
                    must(not x.filename.lower().endswith(('.zip','.tar','.tgz','.gz','.7z','.rar')),
                         f"nested archives are not accepted: {x.filename}")
                    with z.open(x) as f: record(name+"!/"+x.filename,f)
    return actual

def https(s):
    return isinstance(s,str) and bool(re.fullmatch(r'https://[^\s/]+/[^\s]+',s))

def digest(s):
    return isinstance(s,str) and bool(SHA.fullmatch(s))

def load(path):
    def unique(pairs):
        d={}
        for k,v in pairs:
            must(k not in d,f"duplicate manifest key: {k}")
            d[k]=v
        return d
    with path.open("r",encoding="utf-8") as f:
        return json.load(f,object_pairs_hook=unique)

def gate(root, manifest, channel):
    must(channel in CHANNELS and manifest.get("channel")==channel,"wrong commercial release channel")
    build=manifest.get("build")
    must(type(build) is int and 0<build<2**32,"missing numeric build")
    actual=inventory(root)
    expected=manifest.get("files")
    must(isinstance(expected,dict) and expected,"empty file inventory")
    missing=set(expected)-set(actual);extra=set(actual)-set(expected)
    must(not missing and not extra,f"unlisted={sorted(extra)} missing={sorted(missing)}")
    for name, sha in actual.items():
        must(sha==expected[name],f"changed bytes: {name}")
    if channel=="ota":
        must({"milo-update.bin","milo-update.index"}<=actual.keys(),"OTA package needs the app and index")
        must(any(x.lower().endswith("corresponding-source.zip") for x in actual),"missing corresponding source")
        app=(root/"milo-update.bin").read_bytes()
        idx=(root/"milo-update.index").read_bytes()
        must(512<len(app)<=0x2f0000 and app[:1]==b'\xe9' and app[48:80].split(b'\0')[0]==f"ota-{build}".encode(),
             "wrong app format, size or build")
        must(82<=len(idx)<=146 and idx[:8]==b'MILOOTA2' and idx[24:32]==b'PICOOTA2' and
             int.from_bytes(idx[32:36],"big")==build and int.from_bytes(idx[36:40],"big")==len(app) and
             idx[40:72]==hashlib.sha256(app).digest() and int.from_bytes(idx[72:74],"big")==len(idx)-74,
             "OTA app/index mismatch")
    inputs=manifest.get("inputs")
    must(isinstance(inputs,dict) and CORE_INPUTS<=inputs.keys(),"missing required model and code provenance")
    for name,item in inputs.items():
        safe_payload(name)
        must(isinstance(item,dict) and item.get("license") in LICENSES and
             item.get("commercial_use") is True and item.get("redistribution") is True and
             digest(item.get("sha256")) and https(item.get("source")) and https(item.get("license_evidence")),
             f"commercial and redistribution evidence missing: {name}")
        notices=item.get("notices",[])
        must(isinstance(notices,list) and notices and all(n in actual for n in notices),
             f"packaged notices missing: {name}")
        if name in PIN:
            must((item["license"],item["sha256"])==PIN[name] and OLD_OIDO in item["source"]
                 and OLD_OIDO in item["license_evidence"],f"not the pre-change licensed Oído copy: {name}")
    checks=manifest.get("checks")
    required=BASE_CHECKS|(RETAIL if channel=="retail" else set())
    must(isinstance(checks,dict) and required<=checks.keys(),"missing required review categories")
    for name in sorted(required):
        checked=checks[name]
        must(isinstance(checked,dict) and checked.get("status")=="pass" and
             isinstance(checked.get("reviewer"),str) and checked["reviewer"].strip() and
             digest(checked.get("evidence_sha256")), f"review is incomplete: {name}")
    return len(actual)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("channel",choices=sorted(CHANNELS))
    parser.add_argument("folder",type=Path)
    parser.add_argument("manifest",type=Path)
    args=parser.parse_args()
    try:
        n=gate(args.folder,load(args.manifest),args.channel)
        print(f"PASS: {n} exact files and recorded {args.channel} reviews. Not legal clearance.")
    except (ValueError, TypeError, AttributeError, KeyError, OSError, zipfile.BadZipFile) as e:
        print(f"RELEASE BLOCKED: {e}",file=sys.stderr)
        sys.exit(1)

if __name__=="__main__":
    main()
