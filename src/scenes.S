// Every background, in data/scenes.tsv order. tools/scenes.py writes the list.
.section .rodata.scenes, "a", %progbits
.macro SCENE name
    .balign 4
    .global art_\name
    art_\name:
    .incbin "build/\name\().rgb555"
.endm

#define SCENE_ART(name) SCENE name
#include "scenes.def"
