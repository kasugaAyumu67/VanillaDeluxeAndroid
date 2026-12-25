# The game's program (tools/pc/build.py) inside the exe, for game::Load.
#ifdef _WIN32
    .section .rdata,"dr"
#else
    .section .note.GNU-stack,"",@progbits
    .section .rodata
#endif
    .globl nsmb_game_elf
    .globl nsmb_game_elf_end
    .balign 16
nsmb_game_elf:
    .incbin NSMB_GAME_ELF
nsmb_game_elf_end:
    .byte 0
    .globl nsmb_game_fits
    .balign 4
nsmb_game_fits:                     # the program whose save states fit too, or 0
    .incbin NSMB_GAME_FITS
