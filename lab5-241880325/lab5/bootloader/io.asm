[bits 32]

global readSect

readSect:
    push ebp
    mov ebp, esp
    pushad

    mov dx, 0x1F7
.wait_bsy1:
    in al, dx
    test al, 0x80
    jnz .wait_bsy1

    mov dx, 0x1F2
    mov al, 1
    out dx, al

    mov eax, [ebp+12]
    mov dx, 0x1F3
    out dx, al

    mov eax, [ebp+12]
    shr eax, 8
    inc dx
    out dx, al

    mov eax, [ebp+12]
    shr eax, 16
    inc dx
    out dx, al

    mov eax, [ebp+12]
    shr eax, 24
    and al, 0x0F
    or al, 0xE0
    inc dx
    out dx, al

    inc dx
    mov al, 0x20
    out dx, al

.wait_bsy2:
    in al, dx
    test al, 0x80
    jnz .wait_bsy2

.wait_drq:
    in al, dx
    test al, 0x08
    jz .wait_drq

    mov edi, [ebp+8]
    mov ecx, 128
    mov dx, 0x1F0
    cld
    rep insd

    popad
    pop ebp
    ret

