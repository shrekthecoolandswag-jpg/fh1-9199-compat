/*
 * FH1 retail-9199 loader-check patch fragment.
 *
 * Source-backed patch locations cross-checked against public XeBuild 9199
 * patch sources. This fragment is NOT a complete XeBuild patch image and
 * is NOT a flashable binary.
 *
 * Integrate into the XeBuild 9199 assembly source that includes
 * patches/macros.S, before its final .long 0xffffffff sentinel.
 *
 * The media-flags patch at 0x800785E4 is optional for original-disc launch.
 * Do not apply any of these patches twice. First inspect the target NAND
 * build's existing patch set.
 *
 * These patches bypass loader checks only. They do not add kernel/XAM APIs.
 */

KMAKEPATCH 0x800785E4
0:
    b 0x10
9:

KMAKEPATCH 0x800785E8
0:
    nop
    nop
    nop
9:

KMAKEPATCH 0x800791C8
0:
    li %r3, 0
9:
