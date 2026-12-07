#![no_main]
#![feature(xbox360_ext)]

use core::sync::atomic::{AtomicU32, Ordering};
use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{Boolean, DllEntryReason, XexGetModuleHandle};

xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

// Status is diagnostic only. This stage verifies the documented module lookup
// call and non-null handle; it deliberately does not dereference the handle.
static XAM_LOOKUP_STATUS: AtomicU32 = AtomicU32::new(0);

const LOOKUP_NOT_RUN: u32 = 0;
const LOOKUP_OK: u32 = 1;
const LOOKUP_FAILED: u32 = 2;

fn lookup_loaded_xam() -> u32 {
    let mut module_handle = 0u32;
    // The pinned Xenon Forge SDK declares:
    // NTSTATUS XexGetModuleHandle(PCSZ, PLDR_DATA_TABLE_ENTRY *);
    // The handle is an opaque loader-entry pointer at this stage.
    let status = unsafe {
        XexGetModuleHandle(c"xam.xex".as_ptr().cast(), &mut module_handle)
    };
    if status.is_success() && module_handle != 0 {
        LOOKUP_OK
    } else {
        LOOKUP_FAILED
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupValidationStatus() -> u32 {
    XAM_LOOKUP_STATUS.load(Ordering::Relaxed)
}

extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => {
            XAM_LOOKUP_STATUS.store(lookup_loaded_xam(), Ordering::Relaxed);
            Boolean::from(true)
        }
        Some(DllEntryReason::ProcessDetach) => {
            // SAFETY: this module creates no threads or background work.
            unsafe { release_tls_slots() };
            Boolean::from(true)
        }
        _ => Boolean::from(true),
    }
}
