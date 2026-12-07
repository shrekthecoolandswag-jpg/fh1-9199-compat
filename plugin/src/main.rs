#![no_main]
#![feature(xbox360_ext)]

use core::ffi::{c_char, c_void};
use core::sync::atomic::{AtomicU32, Ordering};
use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{Boolean, DllEntryReason, XexGetModuleHandle};

xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

static XAM_INSPECTION_STATUS: AtomicU32 = AtomicU32::new(0);
static XAM_IMAGE_BASE: AtomicU32 = AtomicU32::new(0);
static XAM_IMAGE_SIZE: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_TABLE: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_BASE_ORDINAL: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_SLOT_COUNT: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_EMPTY_SLOTS: AtomicU32 = AtomicU32::new(0);

const LOOKUP_NOT_RUN: u32 = 0;
const LOOKUP_OK: u32 = 1;
const LOOKUP_FAILED: u32 = 2;
const LOADER_ENTRY_INVALID: u32 = 3;
const EXPORT_BOUNDS_INVALID: u32 = 4;
const EXPORT_TABLE_INVALID: u32 = 5;
const EXPORT_IMAGE_MISMATCH: u32 = 6;

unsafe extern "C" {
    fn FH1GetLoadedModuleImageInfo(
        loader_entry: *const c_void,
        loader_entry_size: usize,
        xex_header_address: *mut u32,
        image_base: *mut u32,
        image_size: *mut u32,
    ) -> u32;
    fn FH1GetModuleExportTableBounds(
        xex_header: *const c_void,
        image_base: u32,
        image_size: u32,
        table_virtual_address: *mut u32,
        available_size: *mut u32,
    ) -> u32;
    fn FH1GetXexExportTableInfo(
        table: *const c_void,
        available_size: usize,
        image_base: *mut u32,
        slot_count: *mut u32,
        base_ordinal: *mut u32,
        empty_slots: *mut u32,
    ) -> u32;
    fn FH1UsbLogOpen() -> i32;
    fn FH1UsbLogWrite(line: *const c_char) -> i32;
    fn FH1UsbLogClose();
}

fn log_line(line: &'static core::ffi::CStr) {
    unsafe {
        FH1UsbLogWrite(line.as_ptr());
    }
}

fn log_value(label: &[u8], value: u32) {
    let mut buffer = [0u8; 96];
    let mut n = 0usize;
    for byte in label {
        if n >= buffer.len() - 11 {
            break;
        }
        buffer[n] = *byte;
        n += 1;
    }
    buffer[n] = b'0';
    buffer[n + 1] = b'x';
    n += 2;
    let digits = b"0123456789ABCDEF";
    for shift in (0..8).rev() {
        buffer[n] = digits[((value >> (shift * 4)) & 0xF) as usize];
        n += 1;
    }
    buffer[n] = 0;
    unsafe {
        FH1UsbLogWrite(buffer.as_ptr().cast());
    }
}

fn inspect_loaded_xam() -> u32 {
    let mut module_handle = 0u32;
    let status = unsafe {
        XexGetModuleHandle(c"xam.xex".as_ptr().cast(), &mut module_handle)
    };
    if !status.is_success() || module_handle == 0 {
        log_line(c"XAM module lookup: FAILED");
        log_value(b"XAM lookup status=", status.0 as u32);
        return LOOKUP_FAILED;
    }

    log_line(c"XAM module lookup: OK");

    let mut xex_header = 0u32;
    let mut image_base = 0u32;
    let mut image_size = 0u32;
    let result = unsafe {
        FH1GetLoadedModuleImageInfo(
            module_handle as *const c_void,
            0x5C,
            &mut xex_header,
            &mut image_base,
            &mut image_size,
        )
    };
    if result != 0 || xex_header == 0 || image_base == 0 || image_size == 0 {
        log_value(b"XAM loader-entry parse error=", result);
        return LOADER_ENTRY_INVALID;
    }

    XAM_IMAGE_BASE.store(image_base, Ordering::Relaxed);
    XAM_IMAGE_SIZE.store(image_size, Ordering::Relaxed);
    log_value(b"XAM image base=", image_base);
    log_value(b"XAM image size=", image_size);

    let mut table_address = 0u32;
    let mut available_size = 0u32;
    let result = unsafe {
        FH1GetModuleExportTableBounds(
            xex_header as *const c_void,
            image_base,
            image_size,
            &mut table_address,
            &mut available_size,
        )
    };
    if result != 0 || table_address == 0 || available_size < 0x2C {
        log_value(b"XAM export bounds error=", result);
        return EXPORT_BOUNDS_INVALID;
    }

    let mut table_image_base = 0u32;
    let mut slot_count = 0u32;
    let mut base_ordinal = 0u32;
    let mut empty_slots = 0u32;
    let result = unsafe {
        FH1GetXexExportTableInfo(
            table_address as *const c_void,
            available_size as usize,
            &mut table_image_base,
            &mut slot_count,
            &mut base_ordinal,
            &mut empty_slots,
        )
    };
    if result != 0 {
        log_value(b"XAM export table parse error=", result);
        return EXPORT_TABLE_INVALID;
    }
    if table_image_base != image_base {
        log_value(b"XAM export image-base mismatch=", table_image_base);
        return EXPORT_IMAGE_MISMATCH;
    }

    XAM_EXPORT_TABLE.store(table_address, Ordering::Relaxed);
    XAM_EXPORT_BASE_ORDINAL.store(base_ordinal, Ordering::Relaxed);
    XAM_EXPORT_SLOT_COUNT.store(slot_count, Ordering::Relaxed);
    XAM_EXPORT_EMPTY_SLOTS.store(empty_slots, Ordering::Relaxed);
    log_value(b"XAM export table=", table_address);
    log_value(b"XAM export base ordinal=", base_ordinal);
    log_value(b"XAM export slot count=", slot_count);
    log_value(b"XAM empty export slots=", empty_slots);
    log_line(c"XAM export table inspection: PASS");
    LOOKUP_OK
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupValidationStatus() -> u32 {
    XAM_INSPECTION_STATUS.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupXamImageBase() -> u32 {
    XAM_IMAGE_BASE.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupXamExportTable() -> u32 {
    XAM_EXPORT_TABLE.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupXamExportBaseOrdinal() -> u32 {
    XAM_EXPORT_BASE_ORDINAL.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupXamExportSlotCount() -> u32 {
    XAM_EXPORT_SLOT_COUNT.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupXamEmptyExportSlots() -> u32 {
    XAM_EXPORT_EMPTY_SLOTS.load(Ordering::Relaxed)
}

extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => {
            let log_open = unsafe { FH1UsbLogOpen() != 0 };
            if log_open {
                log_line(c"FH1 startup XAM inspection begin");
            }
            let status = inspect_loaded_xam();
            XAM_INSPECTION_STATUS.store(status, Ordering::Relaxed);
            if log_open {
                log_value(b"XAM inspection status=", status);
                FH1UsbLogClose();
            }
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
