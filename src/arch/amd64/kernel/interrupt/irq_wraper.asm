; Makro für Exceptions OHNE Error Code
%macro EXCEPTION_NO_ERR 1
global neiexcept%1
neiexcept%1:
    push qword 0      ; Dummy Error Code
    push qword %1     ; Interrupt Nummer
    jmp common_stub
%endmacro

; Makro für Exceptions MIT Error Code (8, 10-14, 17, 21)
%macro EXCEPTION_ERR 1
global iexcept%1
iexcept%1:
    push qword %1     ; Interrupt Nummer (Error Code ist schon da!)
    jmp common_stub
%endmacro

; Vektoren ohne Error Code
EXCEPTION_NO_ERR 0
EXCEPTION_NO_ERR 1
EXCEPTION_NO_ERR 2
EXCEPTION_NO_ERR 3
EXCEPTION_NO_ERR 4
EXCEPTION_NO_ERR 5
EXCEPTION_NO_ERR 6
EXCEPTION_NO_ERR 7

; Vektoren mit Error Code
EXCEPTION_ERR    8
EXCEPTION_NO_ERR 9   ; Reserviert/No Err
EXCEPTION_ERR    10
EXCEPTION_ERR    11
EXCEPTION_ERR    12
EXCEPTION_ERR    13
EXCEPTION_ERR    14
EXCEPTION_NO_ERR 15

; Restliche Vektoren
EXCEPTION_NO_ERR 16
EXCEPTION_ERR    17
EXCEPTION_NO_ERR 18
EXCEPTION_NO_ERR 19
EXCEPTION_NO_ERR 20
EXCEPTION_ERR    21

align 32
common_stub:
    ; 1. Alle Register sichern (Context)
    push r15
    push r14
    push r13
    push r12
    push r11
    push r10
    push r9
    push r8
    push rbp
    push rdi
    push rsi
    push rdx
    push rcx
    push rbx
    push rax

    ; 2. Den Stack-Pointer als 1. Argument (RDI) übergeben
    ; Das zeigt auf eine Struktur in C, die alle oben gepushten Werte enthält
    mov rdi, rsp 
    
    ; 3. C-Funktion aufrufen
    extern irqe_main
    call irqe_main
    ; Sollte nicht mehr zurückkehren (auser TRY Catch)

    ; 4. Alles wieder zurück
    pop rax
    pop rbx
    pop rcx
    pop rdx
    pop rsi
    pop rdi
    pop rbp
    pop r8
    pop r9
    pop r10
    pop r11
    pop r12
    pop r13
    pop r14
    pop r15

    add rsp, 16 ; Entferne Interrupt-Nummer und Error-Code
    iretq

section .data
align 32
global irqe_handler_table
irqe_handler_table:
    ; Hier müssen wir nun die richtigen Namen für die jeweiligen Indizes eintragen
    dq neiexcept0,  neiexcept1,  neiexcept2,  neiexcept3
    dq neiexcept4,  neiexcept5,  neiexcept6,  neiexcept7
    dq iexcept8,    neiexcept9,  iexcept10,   iexcept11
    dq iexcept12,   iexcept13,   iexcept14,   neiexcept15
    dq neiexcept16, iexcept17,   neiexcept18, neiexcept19
    dq neiexcept20, iexcept21

; IRQCTX WRAPPER

; Kontext Array aus dem C Code "idt.c"
extern idt_ctx

; Makro für die STUBS
%macro IRQCTX_STUB 1
global irqctx_stub%+%1

irqctx_stub%+%1:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rax, [rel idt_ctx + %1*16]
    mov rdi, [rel idt_ctx + %1*16 + 8]
    call rax

    mov ecx, 0x80B
    xor eax, eax
    xor edx, edx
    wrmsr

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    iretq
%endmacro

%assign i 0
%rep 256
    IRQCTX_STUB i
    %assign i i+1
%endrep


; =========================================
; Stub-Tabelle
; =========================================

section .rodata

global irqctx_stubs

irqctx_stubs:
%assign i 0
%rep 256
    dq irqctx_stub%+i
    %assign i i+1
%endrep