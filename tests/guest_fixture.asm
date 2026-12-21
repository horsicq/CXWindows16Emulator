; SPDX-License-Identifier: MIT
bits 16

%ifndef CHOICE
    %define CHOICE 0
%endif
%ifndef INSTALLER
    %define INSTALLER 0
%endif
%ifndef VIDEO_BIOS
    %define VIDEO_BIOS 0
%endif

%macro push_far_data 1
    push ds
    mov ax, %1
    push ax
%endmacro

; Interrupt number, expected EAX and EBX, and expected flag changes.
%macro check_system_query 3-4 0
    cmp ecx, ecx
    stc
    pushfd
    pop dword [query_flags]
    int %1
    pushfd
    pop dword [returned_flags]
    cmp eax, %2
    jne .unexpected
    cmp ebx, %3
    jne .unexpected
    cmp ecx, 0x22334455
    jne .unexpected
    cmp edx, 0x33445566
    jne .unexpected
    cmp esi, 0x44556677
    jne .unexpected
    cmp edi, 0x55667788
    jne .unexpected
    cmp ebp, 0x66778899
    jne .unexpected
    cmp esp, [query_stack]
    jne .unexpected
    mov eax, [query_flags]
%if %4 != 0
    xor eax, %4
%endif
    cmp eax, [returned_flags]
    jne .unexpected
%endmacro

%macro check_wildcard_entry 1
    mov eax, [%1 + 30]
    cmp eax, 'DTAC'
    jne .unexpected
    cmp byte [%1 + 34], '1'
    je %%suffix
    cmp byte [%1 + 34], '2'
    jne .unexpected
%%suffix:
    cmp dword [%1 + 35], '.TXT'
    jne .unexpected
    cmp byte [%1 + 39], 0
    jne .unexpected
%endmacro

segment _TEXT public align=16 class=CODE use16
global ne_entry
extern WinMessageBox
%if INSTALLER
    extern WinLCreate, WinLWrite, WinLClose
%endif

ne_entry:
    mov ax, seg message
    mov ds, ax

%if VIDEO_BIOS
    mov ax, 0x0f6b
    mov bx, 0xabcd
    int 0x10
    cmp ax, 0x5012                  ; VGA mode 12h at 80 columns
    jne .unexpected
    cmp bx, 0x00cd                  ; Active page 0, BL preserved
    jne .unexpected
    mov ax, 0x1212
    mov bx, 0xff10
    mov cx, 0x1234
    mov dx, 0x5678
    int 0x10
    cmp ax, 0x1212                  ; EGA query changes only BX and CX
    jne .unexpected
    cmp bx, 0x0003                  ; Color adapter with 256 KiB
    jne .unexpected
    cmp cx, 0x0009                  ; Feature bits and color switch setting
    jne .unexpected
    cmp dx, 0x5678
    jne .unexpected

    mov eax, 0xa5a51600            ; Windows installation check
    mov ebx, 0x11223344
    mov ecx, 0x22334455
    mov edx, 0x33445566
    mov esi, 0x44556677
    mov edi, 0x55667788
    mov ebp, 0x66778899
    mov [query_stack], esp
    check_system_query 0x2f, 0xa5a50a03, 0x11223344 ; Windows 3.10

    mov eax, 0xa5a51500            ; MSCDEX installation check
    mov ebx, 0x11220000            ; Caller initializes BX to zero
    check_system_query 0x2f, 0xa5a51500, 0x11220000 ; No CD-ROM drives

    mov eax, 0xa5a5885a            ; Extended-memory query ignores AL
    ; 5 reserved, 2 image and 32 dynamic 64 KiB segments, minus 1024 KiB.
    check_system_query 0x15, 0xa5a505c0, 0x11220000, 1 ; 1472 KiB and CF cleared

    mov eax, 0xa5a5125a            ; Conventional-memory query takes no arguments
    check_system_query 0x12, 0xa5a50280, 0x11220000 ; 640 KiB

    mov eax, 0xa5a5115a            ; Equipment query takes no arguments
    check_system_query 0x11, 0xa5a50002, 0x11220000 ; VGA with an x87 coprocessor

    cmp ecx, ecx
    stc
    pushfd
    pop dword [query_flags]
    mov eax, 0xa5a58897            ; CMOS index 17h, with the NMI mask set
    out 0x70, al
    in al, 0x71
    mov [cmos_low_result], eax
    mov eax, 0x5a5a9918            ; CMOS index 18h
    mov edx, 0x33440070
    out dx, al
    mov dx, 0x71
    in al, dx
    pushfd
    pop dword [returned_flags]
    cmp dword [cmos_low_result], 0xa5a588c0 ; Low byte of 05C0h
    jne .unexpected
    cmp eax, 0x5a5a9905            ; High byte of 05C0h
    jne .unexpected
    cmp edx, 0x33440071
    jne .unexpected
    mov eax, [query_flags]
    cmp eax, [returned_flags]
    jne .unexpected

    mov ax, 0x3567                ; Read the unhooked EMS interrupt vector
    stc
    int 0x21
    jc .unexpected
    mov ax, es
    test ax, ax
    jz .unexpected
    mov [ems_vector], bx
    mov [ems_vector + 2], ax
    mov eax, [es:0x000a]          ; EMS software probes these 8 bytes
    mov ebx, [es:0x000e]
    cmp eax, 'EMMX'
    jne .call_ems_vector
    cmp ebx, 'XXX0'
    je .unexpected
.call_ems_vector:
    cmp ecx, ecx
    stc
    pushf
    pop word [query_flags]
    pushf
    call far [ems_vector]
    pushf
    pop word [returned_flags]
    cmp esp, [query_stack]
    jne .unexpected
    mov ax, [query_flags]
    cmp ax, [returned_flags]
    jne .unexpected

    push ds
    push cs
    pop ds
    mov dx, .test_interrupt_handler
    mov ax, 0x2567
    int 0x21
    pop ds
    jc .unexpected
    mov ax, 0x3567
    int 0x21
    jc .unexpected
    mov ax, es
    mov dx, cs
    cmp ax, dx
    jne .unexpected
    cmp bx, .test_interrupt_handler
    jne .unexpected

    push ds
    mov dx, [ems_vector]
    mov ax, [ems_vector + 2]
    mov ds, ax
    mov ax, 0x2567
    int 0x21
    pop ds
    jc .unexpected
    mov ax, 0x3567
    int 0x21
    jc .unexpected
    mov ax, es
    cmp ax, [ems_vector + 2]
    jne .unexpected
    cmp bx, [ems_vector]
    jne .unexpected

    mov dx, missing_filename
    mov ax, 0x3d00                ; Open a missing file for reading
    int 0x21
    jnc .unexpected
    cmp ax, 2                     ; File not found
    jne .unexpected
    mov ax, 0x59a5                ; DOS ignores AL and incoming BX
    mov bx, 0x3377
    stc
    int 0x21
    jc .unexpected
    cmp ax, 2
    jne .unexpected
    cmp bx, 0x0803                ; Not found class, correct and retry action
    jne .unexpected
    cmp ch, 2                     ; Block-device locus
    jne .unexpected

    mov dx, missing_parent_filename
    mov ax, 0x3d01                ; A missing parent differs from a missing file
    int 0x21
    jnc .unexpected
    cmp ax, 3
    jne .unexpected
    xor cx, cx
    mov ax, 0x3c00                ; Creation requires an existing parent directory
    int 0x21
    jnc .unexpected
    cmp ax, 3
    jne .unexpected
    mov ax, 0x5900
    int 0x21
    jc .unexpected
    cmp ax, 3
    jne .unexpected

    mov ax, 0x3305                ; DOS boot-drive query uses DL without changing DH
    mov dx, 0x5800
    int 0x21
    cmp dx, 0x5803
    jne .unexpected

    mov ax, 0x1900                ; A successful DOS call clears the old error
    int 0x21
    jc .unexpected
    mov ax, 0x5900
    int 0x21
    jc .unexpected
    test ax, ax
    jne .unexpected

    mov dx, wildcard_dta
    mov ah, 0x1a
    int 0x21
    jc .unexpected
    mov dx, wildcard_pattern
    mov ax, 0x4e00
    xor cx, cx
    int 0x21
    jc .unexpected
    check_wildcard_entry wildcard_dta
    mov al, [wildcard_dta + 34]
    mov [first_wildcard_digit], al

    mov dx, nested_dta             ; Intervening exact FindFirst uses its own DTA
    mov ah, 0x1a
    int 0x21
    jc .unexpected
    mov dx, nested_filename
    mov ax, 0x4e00
    xor cx, cx
    int 0x21
    jc .unexpected
    cmp dword [nested_dta + 30], 'DTAN'
    jne .unexpected
    cmp dword [nested_dta + 34], '.DAT'
    jne .unexpected

    push es                        ; Move the saved 43-byte DTA up by eight bytes
    push ds
    pop es
    mov si, wildcard_dta + 42
    mov di, relocated_dta + 42
    mov cx, 43
    std
    rep movsb
    cld
    pop es
    mov dx, relocated_dta
    mov ah, 0x1a
    int 0x21
    jc .unexpected
    mov ah, 0x4f
    int 0x21
    jc .unexpected
    check_wildcard_entry relocated_dta
    mov al, [relocated_dta + 34]
    cmp al, [first_wildcard_digit]
    je .unexpected
    mov ah, 0x4f
    int 0x21
    jnc .unexpected
    cmp ax, 18                    ; No more files after both matches
    jne .unexpected
%endif

    xor ax, ax
    push ax                         ; hWnd = NULL
    push_far_data message
    push_far_data caption
%if CHOICE || INSTALLER
    mov ax, 0x0104                  ; MB_YESNO | MB_DEFBUTTON2
%else
    xor ax, ax                      ; MB_OK
%endif
    push ax
    call far WinMessageBox

%if CHOICE || INSTALLER
    cmp ax, 7                       ; IDNO is also the refusal status.
    je .exit
    cmp ax, 6                       ; IDYES
%else
    cmp ax, 1                       ; IDOK
%endif
    jne .unexpected

%if INSTALLER
    push_far_data filename
    xor ax, ax
    push ax                         ; Normal file attributes
    call far WinLCreate
    cmp ax, -1
    je .io_error
    mov si, ax

    push si
    push_far_data payload
    mov ax, payload_end - payload
    push ax
    call far WinLWrite
    push ax                         ; Check the byte count after closing the file.
    push si
    call far WinLClose
    pop dx
    test ax, ax
    jne .io_error
    cmp dx, payload_end - payload
    jne .io_error
%endif

    xor al, al
    jmp short .exit
.unexpected:
    mov al, 1
    jmp short .exit
%if INSTALLER
.io_error:
    mov al, 2
%endif
.exit:
    mov ah, 0x4c
    int 0x21
%if VIDEO_BIOS
.test_interrupt_handler:
    iret
%endif

group DGROUP _DATA _STACK

segment _DATA public align=16 class=DATA use16
%if INSTALLER
message db 'Install the Win16 fixture payload?', 0
caption db 'CXWindows16Emulator Setup', 0
filename db 'C:\FIXTURE.TXT', 0
payload db 'This payload was written by a Windows 16-bit guest.', 13, 10
payload_end:
%elif CHOICE
message db 'Choose Yes to continue or No to exit.', 0
caption db 'CXWindows16Emulator choice', 0
%elif VIDEO_BIOS
message db 'Win16 VGA BIOS and Windows multiplex queries verified.', 0
caption db 'CXWindows16Emulator video BIOS', 0
query_stack dd 0
query_flags dd 0
returned_flags dd 0
cmos_low_result dd 0
ems_vector dd 0
missing_filename db 'C:\NOAH59.DAT', 0
wildcard_pattern db 'C:\DTAC?.TXT', 0
nested_filename db 'C:\DTAN.DAT', 0
first_wildcard_digit db 0
wildcard_dta times 51 db 0
relocated_dta equ wildcard_dta + 8
nested_dta times 43 db 0
missing_parent_filename db 'C:\MISSING\NOAH59.DAT', 0
%else
message db 'Hello from a linked 16-bit guest.', 0
caption db 'CXWindows16Emulator fixture', 0
%endif

segment _STACK stack align=16 class=STACK use16
    resb 1024
