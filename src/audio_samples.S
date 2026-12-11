// Every embedded sound, in the rom_order of assets/audio/manifest.tsv.
// tools/audio_samples.py writes the list.
.section .rodata.audio_samples,"a",%progbits

.macro audio_sample name
.balign 4
.global audio_\name, audio_\name\()_end
audio_\name:
.incbin "assets/audio/\name\().pcm"
audio_\name\()_end:
.endm

#define AUDIO_SAMPLE(name) audio_sample name
#include "audio_samples.def"
