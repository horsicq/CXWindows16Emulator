; SPDX-License-Identifier: MIT
bits 16

segment _TEXT public align=16 class=CODE use16
global ne_entry
extern WinGetDriveType

ne_entry:
    mov ax, seg mounted_source
    mov ds, ax

    mov ah, 0x19
    int 0x21
    cmp al, 2
    jne failure
    mov ax, 0x3305
    int 0x21
    cmp dl, 3
    jne failure

    push word 3                     ; D: is drive index 3 for GetDriveType.
    call far WinGetDriveType
    cmp ax, 3
    je mounted

    mov dx, mounted_source
    mov ax, 0x3d00
    int 0x21
    jnc failure
    cmp ax, 15
    jne failure
    jmp success

mounted:
    push word 4                     ; E: is a separate mount.
    call far WinGetDriveType
    cmp ax, 3
    jne failure
    mov dx, second_source
    mov ax, 0x3d00
    int 0x21
    jc failure
    mov bx, ax
    mov ah, 0x3e
    int 0x21
    jc failure

    mov ax, 0x4408
    mov bx, 4
    int 0x21
    jc failure
    cmp ax, 1                     ; Fixed disk.
    jne failure
    mov ah, 0x36
    mov dx, 4
    int 0x21
    cmp ax, 0xffff
    je failure

    mov ah, 0x3b
    mov dx, directory
    int 0x21
    jc failure
    mov ah, 0x19
    int 0x21
    cmp al, 2                     ; Changing D:'s directory leaves C: active.
    jne failure

    mov dx, mounted_source
    mov ax, 0x3d00
    int 0x21
    jc failure
    mov bx, ax
    mov dx, data
    mov cx, 1
    mov ah, 0x3f
    int 0x21
    jc failure
    cmp ax, 1
    jne failure
    cmp byte [data], 'D'
    jne failure
    mov ah, 0x3e
    int 0x21
    jc failure

    mov ah, 0x0e
    mov dl, 3
    int 0x21
    mov ah, 0x19
    int 0x21
    cmp al, 3
    jne failure
    mov ah, 0x47
    xor dx, dx
    mov si, directory_buffer
    int 0x21
    jc failure
    cmp dword [directory_buffer], 0x00425553    ; "SUB" and its terminator.
    jne failure

    mov dx, output
    xor cx, cx
    mov ah, 0x3c
    int 0x21
    jc failure
    mov bx, ax
    mov dx, data
    mov cx, 1
    mov ah, 0x40
    int 0x21
    jc failure
    cmp ax, 1
    jne failure
    mov ah, 0x3e
    int 0x21
    jc failure

    mov dx, outside
    mov ax, 0x3d00
    int 0x21
    jnc failure
    cmp ax, 5
    jne failure

success:
    mov ax, 0x4c00
    int 0x21
failure:
    mov ax, 0x4c15
    int 0x21

segment _DATA public align=16 class=DATA use16
directory db "D:\SUB", 0
mounted_source db "D:SOURCE.TXT", 0
second_source db "E:\SECOND.TXT", 0
output db "COPIED.TXT", 0
outside db "D:\..\OUTSIDE.TXT", 0
data db 0
directory_buffer times 64 db 0
