# Import audit method

## Why this tool exists

The XEX import-library optional header contains pairs of virtual addresses for each import: an IAT record and a function thunk. The addresses alone do not identify the ordinal.

The audit tool therefore:

1. Runs `xex2ool -f json info` to obtain the XEX load address.
2. Runs `xex2ool -f json imports` to obtain each import library and its address pairs.
3. Runs `xex2ool basefile` to extract the decrypted/decompressed PE image into a temporary directory.
4. Reads the first 32-bit big-endian descriptor word at each address relative to the image load address.
5. Extracts descriptor type from the top byte and ordinal from the low 16 bits.
6. Checks that the IAT record is type 0, the thunk record is type 1, and both ordinals agree.

The descriptor interpretation follows Xenia's XEX loader implementation, which reads the big-endian word at each record address, obtains the type from bits 24–31, and the ordinal from bits 0–15:
https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc

The address-pair parser follows the `xex2ool` / `xex2` import table representation:
https://github.com/landaire/acceleration/blob/main/crates/xex2/src/imports.rs
https://github.com/landaire/acceleration/blob/main/crates/xex2ool/src/main.rs

## Install and run

Install `xex2ool` from the acceleration project:

```sh
cargo install xex2ool
```

Run against the three local FH1 modules:

```sh
python3 tools/xex_import_audit.py \
  default.xex \
  XMediaFacade_default.xex \
  SpeechFacade_default.xex \
  --output fh1-imports.json
```

The script only reads the supplied XEX files. The extracted PE images are temporary and deleted when the command exits. The JSON report contains module hashes, library versions, ordinals, raw descriptors, and consistency checks.

## Interpretation limits

- A structurally decoded ordinal is not proof that retail 9199 exports it.
- A generic ordinal/name database is not an exact-build 9199 export map.
- The script does not identify XAM or kernel functions by name.
- It does not patch, rewrite, or upload the supplied XEX files.
- If an XEX contains a delta/title-update format unsupported by the parser, the tool will stop with the parser's error rather than fabricate a result.

Next step after generating the report: compare each `xboxkrnl.exe` and `xam.xex` ordinal against export tables proven to come from retail 9199. Keep unknown entries unknown until that evidence exists.
