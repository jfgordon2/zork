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
    .header : { KEEP(*(.header)) } > ROM

    /* The story interpreter's hot path runs from IWRAM, where code is fetched
       32 bits at a time with no wait states. startup copies it from ROM. The
       sections are picked by name because the interpreter source is vendored;
       anything not listed here still works, running from ROM. */
    .iwram_text : {
        . = ALIGN(4);
        __iwram_text_start = .;
        *zmachine.o(.text.z_run_counted .text.runInstruction*
            .text.parseOperand* .text.parseVarOperands* .text.varAddress*
            .text.unpackAddress* .text.doBranch* .text.doReturn*
            .text.opcode_call* .text.opcode_ret* .text.opcode_rtrue .text.opcode_rfalse
            .text.opcode_add .text.opcode_sub .text.opcode_mul .text.opcode_div .text.opcode_mod
            .text.opcode_or .text.opcode_and .text.opcode_not
            .text.opcode_j* .text.opcode_test*
            .text.opcode_inc* .text.opcode_dec*
            .text.opcode_load* .text.opcode_store* .text.opcode_push .text.opcode_pull .text.opcode_pop
            .text.opcode_get_* .text.opcode_put_prop .text.opcode_set_attr .text.opcode_clear_attr
            .text.opcode_insert_obj .text.opcode_remove_obj .text.unparentObject*
            .text.getObject*
            .text.difficulty_* .text.story_repair_*
            .text.decode_zscii* .text.print_zscii* .text.opcode_print*
            .text.output .text.port_probe_discards_screen_text
            .text.dictionary_word* .text.memcpy
            .text.probe_effect_after_run* .text.effect_hash_* .text.probe_memory_differs*)
        . = ALIGN(4);
        __iwram_text_end = .;
    } > IWRAM AT > ROM
    __iwram_text_load = LOADADDR(.iwram_text);
    /* A renamed function silently falls back to ROM; catch a wholesale miss. */
    ASSERT(SIZEOF(.iwram_text) > 12K, "hot interpreter code is missing from IWRAM")

    .text : {
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } > ROM

    .data : {
        *(.data .data.*)
    } > EWRAM AT > ROM
    ASSERT(SIZEOF(.data) == 0, "startup does not copy initialized RAM")

    /* Fast internal RAM below the stack (stack top is 0x03007F00). */
    .iwram (NOLOAD) : {
        . = ALIGN(4);
        __iwram_start = .;
        *(.iwram .iwram.*)
        /* Interpreter state read on every instruction. */
        *zmachine.o(.bss.vm .bss.GState .bss.difficulty_options .bss.difficulty_story)
        . = ALIGN(4);
        __iwram_end = .;
    } > IWRAM

    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > EWRAM

    ASSERT(__iwram_end <= 0x03007F00 - 0x1200,
           "IWRAM leaves less than 4.5 KiB below the stack for the action-menu frame")

    /DISCARD/ : { *(.ARM.exidx* .ARM.extab*) }
}
