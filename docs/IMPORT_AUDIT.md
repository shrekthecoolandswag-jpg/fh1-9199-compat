# Import audit method

## Why this tool exists

The XEX import-library optional header contains an ordered list of virtual
addresses. Each address points to a big-endian import descriptor in the loaded
PE image. These records are not always an even-length sequence of IAT/thunk
pairs: variable imports may have only a type-0 record.

The audit tool therefore:

1. Runs `xex2ool -f json info` to obtain the XEX load address.
2. Runs `xex2ool -f json imports` to obtain each import library and its
   ordered record-address list.
3. Runs `xex2ool basefile` to extract the decrypted/decompressed PE image into
   a temporary directory.
4. Reads the first 32-bit big-endian descriptor word at each address relative
   to the image load address.
5. Extracts descriptor type from the top byte and ordinal from the low 16 bits.
6. Treats type 0 as an IAT import record. A following type 1 record with the
   same ordinal supplies the function thunk. A type-0 record without a
   following type-1 record is retained as a variable import.

This follows Xenia's XEX loader implementation, which iterates the ordered
record list, reads the descriptor at each address, and uses the record type to
distinguish IAT variables from function thunks:
https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc

The address-list parser follows the `xex2ool` / `xex2` import table
representation:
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

The script only reads the supplied XEX files. The extracted PE images are
temporary and deleted when the command exits. The JSON report contains module
hashes, title/media IDs, library versions, ordinals, raw descriptors, and
consistency checks.

To generate the probe's exact import arrays from that local report:

```sh
python3 tools/generate_probe_imports.py fh1-imports.json \\
  --output probe/fh1_import_candidates.h
```

The generator refuses to mark a manifest exact unless the report contains all
three FH1 modules (`default.xex`, `XMediaFacade_default.xex`, and
`SpeechFacade_default.xex`), has FH1's title ID `4D5309C9`, and has valid
xboxkrnl/XAM import records. It rejects unknown import libraries instead of
silently dropping them. The generated header contains only ordinal arrays and
metadata, not game code or executable contents.

CI also self-tests the parser against the generated export-probe XEX. That test
passed and decoded four imports, including the ordered type-0/type-1 handling.
This validates the parser against a generated XEX, not against FH1's actual
disc modules.

## Interpretation limits

- A structurally decoded ordinal is not proof that retail 9199 exports it.
- A generic ordinal/name database is not an exact-build 9199 export map.
- The script does not identify XAM or kernel functions by name.
- It does not patch, rewrite, or upload the supplied XEX files.
- If an XEX contains a delta/title-update format unsupported by the parser, the
  tool will stop with the parser's error rather than fabricate a result.

Next step after generating the report: compare each `xboxkrnl.exe` and
`xam.xex` ordinal against export tables proven to come from retail 9199. Keep
unknown entries unknown until that evidence exists.
