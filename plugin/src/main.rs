#![no_main]
#![feature(xbox360_ext)]

// Read-only startup inventory of kernel/XAM exports; this module never patches them.

use core::sync::atomic::{AtomicU32, Ordering};
use std::os::xbox360::release_tls_slots;
use xbox360::sys::xboxkrnl::{
    AccessMask, AnsiString, Boolean, CreateDisposition, CreateOptions, DllEntryReason,
    FileAttributes, Handle, IoStatusBlock, NtClose, NtCreateFile, NtWriteFile,
    ObjectAttributeFlags, ObjectAttributes, ShareAccess, XexGetModuleHandle,
};

xbox360::sys::bridged!(#[unsafe(no_mangle)] pub _start, module_main);

static XAM_INSPECTION_STATUS: AtomicU32 = AtomicU32::new(0);
static XAM_IMAGE_BASE: AtomicU32 = AtomicU32::new(0);
static XAM_IMAGE_SIZE: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_TABLE: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_BASE_ORDINAL: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_SLOT_COUNT: AtomicU32 = AtomicU32::new(0);
static XAM_EXPORT_EMPTY_SLOTS: AtomicU32 = AtomicU32::new(0);
static LOG_WRITE_FAILURES: AtomicU32 = AtomicU32::new(0);
static LOG_OPEN_FAILURES: AtomicU32 = AtomicU32::new(0);

const LOOKUP_OK: u32 = 1;
const LOOKUP_FAILED: u32 = 2;
const LOADER_ENTRY_INVALID: u32 = 3;
const EXPORT_BOUNDS_INVALID: u32 = 4;
const EXPORT_TABLE_INVALID: u32 = 5;
const EXPORT_IMAGE_MISMATCH: u32 = 6;

const XEX2_MAGIC: u32 = 0x5845_5832;
const XEX_SECURITY_EXPORT_TABLE_OFFSET: u32 = 0x160;
const XEX_SECURITY_MIN_SIZE: u32 = 0x164;
const XEX_EXPORT_MAGIC_0: u32 = 0x4800_0000;
const XEX_EXPORT_MAGIC_1: u32 = 0x0048_5645;
const XEX_EXPORT_MAGIC_2: u32 = 0x4800_0000;
const XEX_EXPORT_HEADER_SIZE: u32 = 0x2C;
const LDR_ENTRY_MIN_SIZE: u32 = 0x5C;

const FH1_XAM_PROVISIONAL_ORDINALS: [u16; 32] = [
    685, 792, 854, 1131, 1136, 1143, 1146, 1154,
    1155, 1156, 1157, 1166, 1168, 1175, 1189, 1670,
    2017, 2121, 2122, 2147, 2149, 2153, 2154, 2157,
    2160, 2163, 2176, 2177, 2179, 2181, 2197, 2269,
];

const FH1_KERNEL_UNAVAILABLE_ORDINALS: [u16; 22] = [
    781, 784, 785, 786, 788, 789,
    799, 800, 801, 802, 803, 804, 818, 820, 821, 844,
    845, 848, 849, 851, 853, 855,
];

fn read_be32(address: u32) -> Option<u32> {
    if address == 0 || (address & 3) != 0 {
        return None;
    }
    // The target is 32-bit big-endian PowerPC; a volatile word load preserves
    // the kernel's live loader-entry and XEX table values.
    Some(unsafe { core::ptr::read_volatile(address as *const u32) })
}

fn log_write(handle: Handle, line: &[u8]) {
    if line.len() > 120 {
        LOG_WRITE_FAILURES.fetch_add(1, Ordering::Relaxed);
        return;
    }
    let mut buffer = [0u8; 128];
    buffer[..line.len()].copy_from_slice(line);
    buffer[line.len()] = b'\r';
    buffer[line.len() + 1] = b'\n';
    let length = (line.len() + 2) as u32;
    let mut io = IoStatusBlock::default();
    let status = unsafe {
        NtWriteFile(
            handle,
            Handle::NULL,
            0,
            0,
            &mut io,
            buffer.as_ptr(),
            length,
            core::ptr::null(),
        )
    };
    if !status.is_success() || io.information != length {
        LOG_WRITE_FAILURES.fetch_add(1, Ordering::Relaxed);
    }
}

fn log_value(handle: Handle, label: &[u8], value: u32) {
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
    log_write(handle, &buffer[..n]);
}

fn open_usb_log() -> Option<Handle> {
    let path = b"\\Device\\Mass0\\fh1_9199_probe.log";
    let name = match AnsiString::new(path) {
        Some(value) => value,
        None => {
            LOG_OPEN_FAILURES.fetch_add(1, Ordering::Relaxed);
            return None;
        }
    };
    let attributes = ObjectAttributes {
        root_directory: Handle::NULL,
        object_name: &name,
        attributes: ObjectAttributeFlags::CASE_INSENSITIVE,
    };
    let mut handle = Handle::NULL;
    let mut io = IoStatusBlock::default();
    let status = unsafe {
        NtCreateFile(
            &mut handle,
            AccessMask::GENERIC_WRITE | AccessMask::SYNCHRONIZE,
            &attributes,
            &mut io,
            core::ptr::null(),
            FileAttributes::NORMAL,
            ShareAccess::READ | ShareAccess::WRITE,
            CreateDisposition::OverwriteIf,
            CreateOptions::SYNCHRONOUS_IO_NONALERT | CreateOptions::NON_DIRECTORY_FILE,
        )
    };
    if status.is_success() && !handle.is_null() {
        Some(handle)
    } else {
        LOG_OPEN_FAILURES.fetch_add(1, Ordering::Relaxed);
        None
    }
}

fn log_import_ordinal_state(handle: Handle, label: &[u8], ordinal: u16, state: &[u8]) {
    let mut buffer = [0u8; 48];
    let mut n = 0usize;
    for byte in b"FH1 " {
        buffer[n] = *byte;
        n += 1;
    }
    for byte in label {
        if n >= buffer.len() - 16 { break; }
        buffer[n] = *byte;
        n += 1;
    }
    for byte in b" import 0x" {
        if n >= buffer.len() - 10 { break; }
        buffer[n] = *byte;
        n += 1;
    }
    let digits = b"0123456789ABCDEF";
    for shift in (0..4).rev() {
        buffer[n] = digits[((ordinal as u32 >> (shift * 4)) & 0xF) as usize];
        n += 1;
    }
    buffer[n] = b' ';
    n += 1;
    for byte in state {
        if n >= buffer.len() { break; }
        buffer[n] = *byte;
        n += 1;
    }
    log_write(handle, &buffer[..n]);
}

fn inspect_module(module_name: &'static [u8], label: &[u8], log: Option<Handle>) -> u32 {
    if let Some(handle) = log {
        log_write(handle, label);
        log_write(handle, b" module export-table inspection begin");
    }

    let mut module_handle = 0u32;
    let status = unsafe {
        XexGetModuleHandle(module_name.as_ptr().cast(), &mut module_handle)
    };
    if !status.is_success() || module_handle == 0 {
        if let Some(handle) = log {
            log_write(handle, b"Module lookup: FAILED");
        }
        return LOOKUP_FAILED;
    }

    if let Some(handle) = log {
        log_write(handle, b"Module lookup: OK");
    }

    let entry = module_handle;
    let image_base = match entry.checked_add(0x1C).and_then(read_be32) {
        Some(value) if value != 0 => value,
        _ => return LOADER_ENTRY_INVALID,
    };
    let image_size = match entry.checked_add(0x20).and_then(read_be32) {
        Some(value) if value != 0 => value,
        _ => return LOADER_ENTRY_INVALID,
    };
    let xex_header = match entry.checked_add(LDR_ENTRY_MIN_SIZE - 4).and_then(read_be32) {
        Some(value) if value != 0 && (value & 3) == 0 => value,
        _ => return LOADER_ENTRY_INVALID,
    };
    let image_end = image_base as u64 + image_size as u64;
    if image_end > 0x1_0000_0000 {
        return LOADER_ENTRY_INVALID;
    }

    if let Some(handle) = log {
        log_value(handle, b"Image base=", image_base);
        log_value(handle, b"Image size=", image_size);
    }

    let magic = match read_be32(xex_header) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    let header_size = match xex_header.checked_add(0x08).and_then(read_be32) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    let security_offset = match xex_header.checked_add(0x10).and_then(read_be32) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    if magic != XEX2_MAGIC
        || header_size < 0x18
        || header_size > 0x0100_0000
        || security_offset < 0x18
        || security_offset > header_size
        || (security_offset & 3) != 0
    {
        return EXPORT_BOUNDS_INVALID;
    }

    let security_address = match xex_header.checked_add(security_offset) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    let security_size = match read_be32(security_address) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    if security_size < XEX_SECURITY_MIN_SIZE
        || security_size > header_size - security_offset
    {
        return EXPORT_BOUNDS_INVALID;
    }
    let table_field = match security_address.checked_add(XEX_SECURITY_EXPORT_TABLE_OFFSET) {
        Some(value) => value,
        None => return EXPORT_BOUNDS_INVALID,
    };
    let table_address = match read_be32(table_field) {
        Some(value) if value != 0 => value,
        _ => return EXPORT_BOUNDS_INVALID,
    };
    if table_address < image_base
        || table_address as u64 + XEX_EXPORT_HEADER_SIZE as u64 > image_end
    {
        return EXPORT_BOUNDS_INVALID;
    }
    let table_magic0 = read_be32(table_address);
    let table_magic1 = table_address.checked_add(4).and_then(read_be32);
    let table_magic2 = table_address.checked_add(8).and_then(read_be32);
    if table_magic0 != Some(XEX_EXPORT_MAGIC_0)
        || table_magic1 != Some(XEX_EXPORT_MAGIC_1)
        || table_magic2 != Some(XEX_EXPORT_MAGIC_2)
    {
        return EXPORT_TABLE_INVALID;
    }

    let image_base_word = match table_address.checked_add(0x20).and_then(read_be32) {
        Some(value) if value != 0 && value <= 0xFFFF => value,
        _ => return EXPORT_TABLE_INVALID,
    };
    let slot_count = match table_address.checked_add(0x24).and_then(read_be32) {
        Some(value) => value,
        None => return EXPORT_TABLE_INVALID,
    };
    let base_ordinal = match table_address.checked_add(0x28).and_then(read_be32) {
        Some(value) if value <= 0xFFFF => value,
        _ => return EXPORT_TABLE_INVALID,
    };
    if slot_count > 0x1_0000 - base_ordinal
        || slot_count as u64 * 4
            > image_end - table_address as u64 - XEX_EXPORT_HEADER_SIZE as u64
    {
        return EXPORT_TABLE_INVALID;
    }
    if (image_base_word << 16) != image_base {
        return EXPORT_IMAGE_MISMATCH;
    }

    let mut empty_slots = 0u32;
    for index in 0..slot_count {
        let offset = XEX_EXPORT_HEADER_SIZE + index * 4;
        let address = match table_address.checked_add(offset) {
            Some(value) => value,
            None => return EXPORT_TABLE_INVALID,
        };
        if read_be32(address) == Some(0) {
            empty_slots += 1;
        }
    }

    if label == b"XAM" {
        XAM_IMAGE_BASE.store(image_base, Ordering::Relaxed);
        XAM_IMAGE_SIZE.store(image_size, Ordering::Relaxed);
        XAM_EXPORT_TABLE.store(table_address, Ordering::Relaxed);
        XAM_EXPORT_BASE_ORDINAL.store(base_ordinal, Ordering::Relaxed);
        XAM_EXPORT_SLOT_COUNT.store(slot_count, Ordering::Relaxed);
        XAM_EXPORT_EMPTY_SLOTS.store(empty_slots, Ordering::Relaxed);
    }

    if let Some(handle) = log {
        log_value(handle, b"Image export table=", table_address);
        log_value(handle, b"Export base ordinal=", base_ordinal);
        log_value(handle, b"Export slot count=", slot_count);
        log_value(handle, b"Empty export slots=", empty_slots);
        let ordinals: &[u16] = if label == b"XAM" {
            &FH1_XAM_PROVISIONAL_ORDINALS
        } else {
            &FH1_KERNEL_UNAVAILABLE_ORDINALS
        };
        let mut fh1_empty = 0u32;
        let mut fh1_occupied = 0u32;
        let mut fh1_outside = 0u32;
        for ordinal in ordinals {
            let ordinal32 = *ordinal as u32;
            let state = if ordinal32 < base_ordinal
                || ordinal32 >= base_ordinal + slot_count
            {
                fh1_outside += 1;
                &b"outside"[..]
            } else {
                let slot_offset = XEX_EXPORT_HEADER_SIZE
                    + (ordinal32 - base_ordinal) * 4;
                match table_address.checked_add(slot_offset).and_then(read_be32) {
                    Some(0) => {
                        fh1_empty += 1;
                        &b"empty"[..]
                    }
                    Some(_) => {
                        fh1_occupied += 1;
                        &b"occupied"[..]
                    }
                    None => &b"read-error"[..],
                }
            };
            log_import_ordinal_state(handle, label, *ordinal, state);
        }
        log_value(handle, b"FH1 empty imports=", fh1_empty);
        log_value(handle, b"FH1 occupied imports=", fh1_occupied);
        log_value(handle, b"FH1 out-of-range imports=", fh1_outside);
        log_write(handle, b"Module export-table inspection: PASS");
    }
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

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupLogWriteFailures() -> u32 {
    LOG_WRITE_FAILURES.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn FH1GetStartupLogOpenFailures() -> u32 {
    LOG_OPEN_FAILURES.load(Ordering::Relaxed)
}

extern "C" fn module_main(_module: u32, reason: u32, _reserved: u32) -> Boolean {
    match DllEntryReason::from_raw(reason) {
        Some(DllEntryReason::ProcessAttach) => {
            let log = open_usb_log();
            if let Some(handle) = log {
                log_write(handle, b"FH1 startup XAM inspection begin");
            }
            let kernel_status = inspect_module(b"xboxkrnl.exe\0", b"KRNL", log);
            let xam_status = inspect_module(b"xam.xex\0", b"XAM", log);
            let status = if kernel_status != LOOKUP_OK {
                kernel_status
            } else {
                xam_status
            };
            XAM_INSPECTION_STATUS.store(status, Ordering::Relaxed);
            if let Some(handle) = log {
                log_value(handle, b"Startup inspection status=", status);
                log_value(handle, b"USB log write failures=", LOG_WRITE_FAILURES.load(Ordering::Relaxed));
                log_value(handle, b"USB log open failures=", LOG_OPEN_FAILURES.load(Ordering::Relaxed));
                unsafe { NtClose(handle) };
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
