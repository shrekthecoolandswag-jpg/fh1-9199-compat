#![no_main]
#![feature(xbox360_ext)]

use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{Boolean, DllEntryReason};

// System-module entry bridge used by Xenon Forge's XEX loader.
xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

// This is deliberately inert. It only proves the system-module/XEX packaging
// path; it does not inspect or modify kernel, XAM, or title memory.
extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => Boolean::from(true),
        Some(DllEntryReason::ProcessDetach) => {
            // SAFETY: this module starts no threads and performs no work after
            // detach; release the system-module TLS allocation.
            unsafe { release_tls_slots() };
            Boolean::from(true)
        }
        _ => Boolean::from(true),
    }
}
