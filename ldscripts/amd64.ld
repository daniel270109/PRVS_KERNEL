OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_kearly_init)

SECTIONS
{

    . = 0xffffffff80000000;
    _kstartaddr = .;

    /* ATTENTION: ALIGN 4K MUSS ERHALTEN BLEIBEN */

    .requests : ALIGN(4K)
    {
        KEEP(*(.requests))
    }

    _ktextaddr = .;

    .text : ALIGN(4K)
    {
        *(.text*)
    }

    _krodataaddr = .;

    .rodata : ALIGN(4K)
    {
        *(.rodata*)
    }

    _kdataaddr = .;
    
    .smp : ALIGN(4K) {
        _smp_bc_start = .;
        *(.smp)
        _smp_bc_end = .;
    }

    .data : ALIGN(4K)
    {
        *(.data*)
    }

    _kbssaddr = .;

    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss*)
        /* Stack-Sicherung: 16KB reservieren */
        . = ALIGN(16);
        stack_bottom = .;
        . += 16K;
        stack_top = .;
    }

    _kendaddr = .;
}