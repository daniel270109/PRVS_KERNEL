; Stack Helper Assembler
;

SECTION .text

; Funktion zum ändern des Stacks
global _stck_switch
extern _kinit
_stck_switch:
    ; Zuerst müssen wir sichern was die VCID ist, da wir diese später brauchen werden
    mov eax, dword [gs:12] ; 32 Bit Wert der VCID in RBX laden, da dies das erste Argument für _kinit ist
    ; Auserdem wird die VCID auch zum erneuten GS laden benötigt, somit darf dieser Wert nicht verloren gehen, daher sichern wir ihn in EAX

    ; In RDI liegt der neue Stack Pointer welcher bereits vom C code auf 16 Byte ausgerichtet wurde

    mov rsp, rdi

    mov edi, eax ; VCID in RDI laden, da dies das erste Argument für _kinit ist

    and rsp, -16
    sub rsp, 8

    ; Nun wird die Funktion _kinit aufgerufen, welche den Kernel initialisiert
    jmp _kinit