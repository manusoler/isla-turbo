.section .rodata
.balign 16
.globl font_start
.hidden font_start
font_start:
.incbin "juego/datos/glifos.z"
.globl font_end
.hidden font_end
font_end:
.section .note.GNU-stack,"",%progbits
