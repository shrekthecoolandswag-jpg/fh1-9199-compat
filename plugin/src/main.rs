#![no_main]
#![feature(xbox360_ext)]

use core::sync::atomic::{AtomicU32, Ordering};
use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{Boolean, DllEntryReason, XexGetModuleHandle};

xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

/* 0 means not run; 1 means XAM export metadata validated; other values are
 * read-only validation failures. No export slots or memory protections change. */
static XAM_VALIDATION_STATUS: AtomicU32 = AtomicU32::new(0);

const VALIDATION_OK: u32 = 1;
const VALIDATION_MODULE_LOOKUP_FAILED: u32 = 2;
const VALIDATION_BAD_LOADER_ENTRY: u32 = 3;
const VALIDATION_BAD_XEX_HEADER: u32 = 4;
const VALIDATION_BAD_SECURITY_INFO: u32 = 5;
const VALIDATION_EXPORT_TABLE_OUTSIDE_IMAGE: u32 = 6;
const VALIDATION_BAD_EXPORT_TABLE: u32 = 7;

unsafe fn read_be32(address: u32) -> Option<u32> {
    if address == 0 || (address & 3) != 0 {
        return None;
    }
    // SAFETY: caller supplies an address from the kernel's live module entry
    // or a validated range inside the loaded XAM image/header.
    let value = unsafe { core::ptr::read_volatile(address as *const u32) };
    Some(u32::from_be(value))
}

fn validate_loaded_xam() -> u32 {
    let mut module_entry = 0u32;
    // XexGetModuleHandle returns a pointer to LDR_DATA_TABLE_ENTRY.
    let status = unsafe {
        XexGetModuleHandle(c"xam.xex".as_ptr().cast(), &mut module_entry)
    };
    if !status.is_success() || module_entry == 0 {
        return VALIDATION_MODULE_LOOKUP_FAILED;
    }

    // LDR_DATA_TABLE_ENTRY offsets from the pinned Xbox 360 SDK:
    // ImageBase 0x1C, SizeOfNtImage 0x20, XexHeaderBase 0x58.
    let Some(image_base) = (unsafe { read_be32(module_entry + 0x1C) }) else {
        return VALIDATION_BAD_LOADER_ENTRY;
    };
    let Some(image_size) = (unsafe { read_be32(module_entry + 0x20) }) else {
        return VALIDATION_BAD_LOADER_ENTRY;
    };
    let Some(header) = (unsafe { read_be32(module_entry + 0x58) }) else {
        return VALIDATION_BAD_LOADER_ENTRY;
    };
    let image_end = image_base as u64 + image_size as u64;
    if image_base == 0 || image_size == 0 || header == 0 ||
        image_end > 0x1_0000_0000 {
        return VALIDATION_BAD_LOADER_ENTRY;
    }

    let Some(magic) = (unsafe { read_be32(header) }) else {
        return VALIDATION_BAD_XEX_HEADER;
    };
    let Some(header_size) = (unsafe { read_be32(header + 0x08) }) else {
        return VALIDATION_BAD_XEX_HEADER;
    };
    let Some(security_offset) = (unsafe { read_be32(header + 0x10) }) else {
        return VALIDATION_BAD_XEX_HEADER;
    };
    if magic != 0x5845_5832 || header_size < 0x18 ||
        security_offset < 0x18 || security_offset > header_size {
        return VALIDATION_BAD_XEX_HEADER;
    }

    let Some(security_size_address) = header.checked_add(security_offset) else {
        return VALIDATION_BAD_SECURITY_INFO;
    };
    let Some(security_size) = (unsafe { read_be32(security_size_address) }) else {
        return VALIDATION_BAD_SECURITY_INFO;
    };
    if security_size < 0x164 || security_size > header_size - security_offset {
        return VALIDATION_BAD_SECURITY_INFO;
    }

    let Some(export_va_address) = security_size_address.checked_add(0x160) else {
        return VALIDATION_BAD_SECURITY_INFO;
    };
    let Some(export_table) = (unsafe { read_be32(export_va_address) }) else {
        return VALIDATION_BAD_SECURITY_INFO;
    };
    if export_table < image_base ||
        export_table as u64 + 0x2C > image_end {
        return VALIDATION_EXPORT_TABLE_OUTSIDE_IMAGE;
    }

    let Some(magic0) = (unsafe { read_be32(export_table) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };
    let Some(magic1) = (unsafe { read_be32(export_table + 4) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };
    let Some(magic2) = (unsafe { read_be32(export_table + 8) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };
    let Some(image_base_word) = (unsafe { read_be32(export_table + 0x20) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };
    let Some(slot_count) = (unsafe { read_be32(export_table + 0x24) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };
    let Some(base_ordinal) = (unsafe { read_be32(export_table + 0x28) }) else {
        return VALIDATION_BAD_EXPORT_TABLE;
    };

    let table_bytes = image_end - export_table as u64;
    if magic0 != 0x4800_0000 || magic1 != 0x0048_5645 ||
        magic2 != 0x4800_0000 ||
        image_base_word.checked_shl(16) != Some(image_base) ||
        base_ordinal > 0xFFFF || slot_count > 0x1_0000 - base_ordinal ||
        slot_count as u64 > (table_bytes - 0x2C) / 4 {
        return VALIDATION_BAD_EXPORT_TABLE;
    }

    VALIDATION_OK
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupValidationStatus() -> u32 {
    XAM_VALIDATION_STATUS.load(Ordering::Relaxed)
}

extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => {
            XAM_VALIDATION_STATUS.store(validate_loaded_xam(), Ordering::Relaxed);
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
