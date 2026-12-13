.section .rodata
.balign 4
.global pixel_preview_mascot
.hidden pixel_preview_mascot
pixel_preview_mascot:
    .incbin "PixelMascot.png"
.global pixel_preview_mascot_end
.hidden pixel_preview_mascot_end
pixel_preview_mascot_end:
.section .note.GNU-stack,"",%progbits
