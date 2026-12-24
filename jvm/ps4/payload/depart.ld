/* payload à plat : le code de départ en tête, puis ses constantes et l'image */
ENTRY(_start)
SECTIONS {
    . = 0;
    .text : { *(.text.start) *(.text .text.*) *(.rodata .rodata.*) . = ALIGN(16); *(.image) }
    .data : { *(.data .data.* .got .got.plt) }
    .bss : { *(.bss .bss.* COMMON) }
    ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "depart.c ne doit avoir aucune donnee modifiable")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame) }
}
