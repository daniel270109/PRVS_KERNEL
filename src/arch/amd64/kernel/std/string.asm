; STDLIB für X64 / AMD64
;
; enthält: memset
;
; 07.08.26 15:58

BITS 64


global memset
section .text

; void* memset(void* dest [rdi], int val [rsi], size_t count [rdx])
memset:
    mov     rax, rdi        ; Return-Wert ist der originale Dest-Pointer
    
    mov     r8, rdi         ; Dest in r8 sichern
    mov     al, sil         ; Nur das unterste Byte von 'val' (rsi) nach AL laden
    mov     rcx, rdx        ; Count (rdx) in RCX laden (wird von REP verwendet)
    
    rep stosb               ; Fülle RCX Bytes an Adresse RDI mit dem Wert in AL
    
    mov     rax, r8         ; Return-Wert restaurieren
    ret