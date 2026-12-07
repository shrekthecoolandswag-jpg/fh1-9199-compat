# DashLaunch system-module scaffold

plugin/ builds an Xbox 360 system-module XEX using Xenon Forge's system-module
entry bridge and DLL module flags.

## Current behavior

- On process attach, it calls XexGetModuleHandle for xam.xex and records
  whether the module handle is non-null.
- It deliberately does not dereference the loader entry, inspect the XAM
  export table, change memory protection, or write any XAM export slot.
- On process detach, it releases the system-module TLS allocation.
- It does not install compatibility shims or modify kernel/title code.

This is a read-only startup scaffold, not a usable FH1 compatibility plugin
and must not be installed as one.

## Integration research

Pinned public DashLaunch source indicates its startup code uses XAM APIs
before loading configured plugins. That makes a pre-title XAM export overlay
from a resident plugin a plausible route: the plugin could potentially inspect
and prepare XAM's export table before FH1 is launched. The live loader-entry
layout, export-table access/protection, wrapper address encoding, plugin
residency, and user's existing plugin/configuration constraints remain
unverified.

The next development step is read-only validation of the live XAM loader entry
and export table in plugin process-attach context. No export writes or
compatibility shim activation are approved until the table and all relevant
retail-9199 API identities/ABIs are verified.

The compatibility installer remains source-gated and the per-ordinal
verification allowlist remains empty. A successful XEX link validates
packaging only, not runtime safety or FH1 compatibility.
