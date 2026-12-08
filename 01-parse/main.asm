default rel

section .data
    number db "0099", 0
    buffer times 20 db 0

section .text
    global _start

parse:
    xor ebx, ebx
.next_digit:
    movzx eax, byte [rsi]
    test al, al
    jz .done

    sub eax, '0'
    imul rbx, rbx, 10
    add rbx, rax
    inc rsi
    jmp .next_digit
.done:
    ret

print:
    mov rax, rbx
    mov ecx, 10
    lea rsi, [buffer + 20]
    mov r8, rsi

    ; Division produces the digits from right to left.
.next_digit:
    xor edx, edx
    div rcx
    add dl, '0'
    dec rsi
    mov [rsi], dl
    test rax, rax
    jnz .next_digit

    mov rdx, r8
    sub rdx, rsi
    mov eax, 1                  ; write(stdout, rsi, rdx)
    mov edi, 1
    syscall
    ret

_start:
    lea rsi, [number]
    call parse
    inc rbx
    call print

    mov eax, 60                 ; exit(0)
    xor edi, edi
    syscall
