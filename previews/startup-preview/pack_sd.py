#!/usr/bin/env python3
"""Build a non-destructive FAT32 starter ZIP and a manifest from an explicit catalog.
The manifest produced here is unsigned. Production must sign and verify it with
the established release signing workflow before enabling network installation.
"""
import hashlib, json, pathlib, re, sys, zipfile

SAFE = re.compile(r"milo/(?:[a-zA-Z0-9_-]+/)*[a-zA-Z0-9_-]+\.[a-zA-Z0-9_-]+\Z")
def pack(source, catalog, output):
    source = source.resolve(strict=True)
    seen, files = set(), []
    for item in catalog["files"]:
        target = item["path"]
        if not SAFE.fullmatch(target) or target.casefold() in seen:
            raise ValueError(f"Invalid or duplicate card path: {target}")
        seen.add(target.casefold())
        if not item.get("redistribution_basis", "").strip():
            raise ValueError(f"Missing redistribution basis: {target}")
        path = (source / target).resolve(strict=True)
        if not path.is_relative_to(source) or not path.is_file():
            raise ValueError(f"Inputs must stay inside the staging folder: {target}")
        data = path.read_bytes()
        if not data or len(data) > 32 * 1024 * 1024:
            raise ValueError(f"Empty or oversized input: {target}")
        files.append((target,data,item["redistribution_basis"]))
    if not files or len(files) > 256 or sum(len(data) for _,data,_ in files) > 128*1024*1024:
        raise ValueError("Empty or oversized starter bundle")
    manifest = {"format":1,"profile":"milo-speak-16mb-pico","files":[
        {"path":path,"bytes":len(data),"sha256":hashlib.sha256(data).hexdigest(),"redistribution_basis":license}
        for path,data,license in sorted(files)
    ]}
    with zipfile.ZipFile(output, "x", zipfile.ZIP_DEFLATED) as z:
        for path,data,_ in sorted(files):
            z.writestr(path,data)
        z.writestr("starter-manifest.json",json.dumps(manifest,sort_keys=True,separators=(",",":"))+"\n")
    return manifest
if __name__=="__main__":
    src, catalog, out = map(pathlib.Path,sys.argv[1:])
    pack(src,json.loads(catalog.read_text(encoding="utf-8")),out)

