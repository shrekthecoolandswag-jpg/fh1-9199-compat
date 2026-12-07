# Three voice API dossiers: populated-slot candidates

These three APIs are the next voice candidates after the initial empty-slot
research. Their ordinals are imported by the audited FH1 module set and their
corresponding reconstructed 9199 XAM slots are populated. This makes them
different from missing-slot candidates: a shim may be unnecessary if the
retail 9199 exports at those ordinals are the expected functions.

The public Xenia table maps the names to the listed ordinals, and its voice
implementation supplies no-voice stubs. Neither source proves the retail 9199
identity or ABI. The correct current decision is to preserve the populated
slot, not overwrite it based on the Xenia name alone.

## 1. XamVoiceCreate — candidate ordinal 0x030C

**FH1 evidence:** imported by the speech facade in the audited three-module
manifest. The ordinal is in the populated set of the reconstructed 9199 XAM
table.

**Xenia reference signature:** three 32-bit PPC arguments: two opaque values
(the Xenia source comments show typical values 0 and 0xF) and an output pointer
to a voice handle. The implementation clears the output handle and returns
X_ERROR_ACCESS_DENIED (0x80070005).

**Potential compatibility meaning:** this is a no-voice fallback, not a
successful voice creation. If FH1 handles access denied as optional voice
unavailability, the behavior may be appropriate. That caller-side error path
has not been verified from the retail title's executed call sites.

**Retail 9199 status:** slot populated; name identity, exact argument
interpretation, output handle representation, and return contract unverified.
Do not install the candidate stub over this slot.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc

## 2. XamVoiceHeadsetPresent — candidate ordinal 0x030D

**FH1 evidence:** imported by the speech facade in the audited three-module
manifest. The ordinal is populated in reconstructed 9199 XAM.

**Xenia reference signature:** one pointer argument representing the voice
object. Xenia's no-voice stub returns zero.

**Potential compatibility meaning:** zero represents no headset present in
the emulator's stub contract. This is a plausible optional-device response,
but the retail function's boolean convention and voice-object lifetime
requirements have not been independently established.

**Retail 9199 status:** slot populated; exact identity, signature, calling
convention, and semantics unverified. Do not overwrite the slot.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc

## 3. XamVoiceClose — candidate ordinal 0x030F

**FH1 evidence:** imported by the speech facade in the audited three-module
manifest. The ordinal is populated in reconstructed 9199 XAM.

**Xenia reference signature:** one pointer argument representing the voice
object. Xenia's no-voice stub returns zero without additional visible work.

**Potential compatibility meaning:** the emulator treats close as a successful
no-op. This does not establish that retail 9199 permits a no-op, that the
object is never allocated, or that cleanup has no associated state.

**Retail 9199 status:** slot populated; exact identity, signature, lifetime,
and cleanup semantics unverified. Do not overwrite the slot.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc

## Comparison

| Candidate | Ordinal | FH1 audited import | Reconstructed 9199 slot | Xenia reference behavior | Patch decision |
|---|---:|---|---|---|---|
| XamVoiceCreate | 0x030C | Yes | Populated | Clear output; access denied | Preserve slot |
| XamVoiceHeadsetPresent | 0x030D | Yes | Populated | Return zero | Preserve slot |
| XamVoiceClose | 0x030F | Yes | Populated | Return zero | Preserve slot |

## What would close these dossiers for retail 9199

For each ordinal, obtain independent 9199 evidence that identifies the export
target (not just a nonzero slot), then verify the PPC function signature and
caller expectations. If the slot already implements the expected function,
the compatibility patch should leave it alone. If the identity differs, a
wrapper is not justified until the original target and semantics are known.

These three candidates do not add to the 54 imported ordinals whose matching
kernel/XAM slots were empty. They are populated-slot identity checks. Their
reference-level research is documented; retail API verification remains open.
The installer allowlist stays empty and the activation gate stays disabled.
