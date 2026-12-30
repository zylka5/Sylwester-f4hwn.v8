/* Paged app root: resident part of the 4 KiB overlay, leaf window after it. */
APP_VMA = 0x20000280;
ROOT_LEN = 0x680;
ENTRY(app_main)
MEMORY { APP (rwx) : ORIGIN = APP_VMA, LENGTH = 0x1000 }
SECTIONS {
    .app APP_VMA : {
        KEEP(*(.text.entry))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
        *(.data .data.*)
        KEEP(*(.data.keep))
        . = ALIGN(4);
        __app_bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        __app_bss_end = .;
    } > APP
    __app_end = .;
    ASSERT(__app_end <= APP_VMA + ROOT_LEN, "root overlaps leaf window")
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) *(.comment) *(.note.*) }
}
