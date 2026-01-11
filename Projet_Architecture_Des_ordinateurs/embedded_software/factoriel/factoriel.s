.section .text
.globl _start

_start:
    .word 0x82000117

    .word 0x100006b7
    .word 0x06400513
    .word 0x00a6a023
    .word 0x06f00513
    .word 0x00a6a023
    .word 0x06e00513
    .word 0x00a6a023
    .word 0x06e00513
    .word 0x00a6a023
    .word 0x06500513
    .word 0x00a6a023
    .word 0x07200513
    .word 0x00a6a023
    .word 0x02000513
    .word 0x00a6a023
    .word 0x07800513
    .word 0x00a6a023
    .word 0x02000513
    .word 0x00a6a023

    .word 0x100006b7
    .word 0x00c6a503

    .word 0x00050613

    .word 0x100006b7
    .word 0x00a6a023
    .word 0x00a00513
    .word 0x00a6a023

    .word 0xfd060613

    .word 0x00060513
    .word 0x00100593

fact_loop:
    .word 0x00050863
    .word 0x02a585b3
    .word 0xfff50513
    .word 0xff5ff06f

fact_end:
    .word 0x100006b7
    .word 0x03d00513
    .word 0x00a6a023
    .word 0x02000513
    .word 0x00a6a023

    .word 0x100006b7
    .word 0x00b6a223

    .word 0x00a00513
    .word 0x100006b7
    .word 0x00a6a023

halt:
    .word 0x0000006f

