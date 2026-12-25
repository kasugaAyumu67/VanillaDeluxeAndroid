# What the program's screens need inside the exe (look.cpp): its icon and Inter's three weights. (Paths from pc/.)
#ifdef _WIN32
    .section .rdata,"dr"
#else
    .section .note.GNU-stack,"",@progbits
    .section .rodata
#endif
    .macro file name, path
    .globl \name
    .globl \name\()_end
    .balign 16
\name:
    .incbin "\path"
\name\()_end:
    .byte 0
    .endm
    file look_icon, "icon/icon.png"
    file look_inter_regular, "third_party/fonts/Inter/Inter-Regular.ttf"
    file look_inter_semibold, "third_party/fonts/Inter/Inter-SemiBold.ttf"
    file look_inter_bold, "third_party/fonts/Inter/Inter-Bold.ttf"
