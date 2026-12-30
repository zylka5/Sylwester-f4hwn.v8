/* Paged app leaf: linked into the window at overlay +0x800, size 0x800.
 * Writable state lives in the root (common.h state_t); leaf .bss is
 * re-initialised by the leaf itself on every entry. */
APP_VMA = 0x20000280;
WIN_OFF = 0x680;
WIN_LEN = 0x980;
ENTRY(leaf_main)
MEMORY { WIN (rwx) : ORIGIN = APP_VMA + WIN_OFF, LENGTH = WIN_LEN }
SECTIONS {
    .leaf APP_VMA + WIN_OFF : {
        KEEP(*(.text.entry))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
        *(.data .data.*)
        . = ALIGN(4);
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
    } > WIN
    __leaf_end = .;
    ASSERT(__leaf_end <= APP_VMA + WIN_OFF + WIN_LEN, "leaf overflows window")
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) *(.comment) *(.note.*) }
}
