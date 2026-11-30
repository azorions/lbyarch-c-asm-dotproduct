; dot_asm.asm

; extern void dot_asm(int n, double *A, double *B, double *sdot);
; ecx = n, rdx = A, r8 = B, r9 = sdot

bits 64
default rel

section .data
    zero    dq 0.0                  

section .text
global dot_asm

dot_asm:
    movsxd  rcx, ecx            ; n 
    movsd   xmm0, [rel zero]    ; sum = 0.0
    mov     rax, 0              ; i = 0
    cmp     rcx, 0
    jle     begin_store              ; n <= 0, skip the loop and store 0.0

begin_loop:
    movsd   xmm1, [rdx + rax*8] ; load A[i] 
    movsd   xmm2, [r8 + rax*8]  ; load B[i]
    mulsd   xmm1, xmm2          ; A[i] * B[i]
    addsd   xmm0, xmm1          ; sum += A[i] * B[i]
    inc     rax                 ; i++
    cmp     rax, rcx
    jl      begin_loop          ; loop while i < n

begin_store:
    movsd   [r9], xmm0          ; *sdot = sum
    ret
