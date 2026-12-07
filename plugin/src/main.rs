#![no_main]
#![feature(xbox360_ext)]

use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{Boolean, DllEntryReason};

xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

// Deliberately inert until the 9199 module-handle and XEX-header access
// contracts are verified against the target kernel. Do not dereference guessed
// loader-entry offsets from an XexGetModuleHandle result.
extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => Boolean::from(true),
        Some(DllEntryReason::ProcessDetach) => {
            // SAFETY: this module creates no threads or background work.
            unsafe { release_tls_slots() };
            Boolean::from(true)
        }
        _ => Boolean::from(true),
    }
}
