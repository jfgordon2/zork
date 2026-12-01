OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY {
    ROM (rx) : ORIGIN = 0x08000000, LENGTH = 32M
    EWRAM (rw) : ORIGIN = 0x02000000, LENGTH = 256K
    /* The stack top is 0x03007F00 and grows down. End IWRAM at 0x03007E00 so
       the 256-byte stack reserve (0x03007E00..0x03007EFF) is never linked over. */
    IWRAM (rw) : ORIGIN = 0x03000000, LENGTH = 0x7E00
}

SECTIONS {
    .text : {
        KEEP(*(.header))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } > ROM

    .data : {
        *(.data .data.*)
    } > EWRAM AT > ROM
    ASSERT(SIZEOF(.data) == 0, "startup does not copy initialized RAM")

    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > EWRAM

    /* Fast internal RAM below the stack (stack top is 0x03007F00). */
    .iwram (NOLOAD) : {
        . = ALIGN(4);
        __iwram_start = .;
        *(.iwram .iwram.*)
        . = ALIGN(4);
        __iwram_end = .;
    } > IWRAM

    ASSERT(__iwram_end <= 0x03007F00 - 0x1200,
           "IWRAM leaves less than 4.5 KiB below the stack for the action-menu frame")

    /DISCARD/ : { *(.ARM.exidx* .ARM.extab*) }
}
