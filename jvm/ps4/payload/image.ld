/* image du serveur : code, constantes et données sur des pages de 16 Ko distinctes */
ENTRY(entree)
PHDRS { code PT_LOAD FLAGS(5); ro PT_LOAD FLAGS(4); rw PT_LOAD FLAGS(6); dyn PT_DYNAMIC FLAGS(6); }
SECTIONS {
    . = 0;
    .text : { *(.text .text.*) } :code
    .plt : { *(.plt .iplt) } :code
    . = ALIGN(0x4000);
    .rodata : { *(.rodata .rodata.*) } :ro
    .hash : { *(.hash) } :ro
    .dynsym : { *(.dynsym) } :ro
    .dynstr : { *(.dynstr) } :ro
    .rela.dyn : { *(.rela.*) } :ro
    .rela.plt : { *(.rela.plt) } :ro
    . = ALIGN(0x4000);
    .data.rel.ro : { *(.data.rel.ro .data.rel.ro.*) } :rw
    .dynamic : { *(.dynamic) } :rw :dyn
    .got : { *(.got .got.plt) } :rw
    .data : { *(.data .data.*) } :rw
    .bss : { *(.bss .bss.* COMMON) } :rw
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.interp) *(.gnu.hash) *(.gnu.version*) *(.init_array*) *(.fini_array*) *(.tdata .tbss) }
}
