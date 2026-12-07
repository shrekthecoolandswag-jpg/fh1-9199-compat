# DashLaunch system-module scaffold

`plugin/` is an inert Xbox 360 system-module XEX packaging target. It uses
Xenon Forge's system-module entry bridge and DLL module flags so CI can produce
a real PowerPC XEX rather than only a static archive.

## Deliberate limits

- Process attach performs no work and returns success.
- Process detach releases the system-module TLS allocation.
- It does not patch kernel code, XAM exports, title imports, or memory
  protections.
- It does not install any compatibility shims.
- It is not a usable FH1 compatibility plugin and must not be installed as one.

The compatibility installer remains source-gated until the 9199 export
identities, call paths, and required ABI contracts are verified. A successful
XEX link validates packaging only, not runtime safety or FH1 compatibility.
