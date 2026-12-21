; SPDX-License-Identifier: MIT
bits 16

%ifndef OUTSIDE
    %define OUTSIDE 0
%endif
%ifndef COOPERATIVE
    %define COOPERATIVE 0
%endif
%ifndef BLOCKING_TIMER
    %define BLOCKING_TIMER 0
%endif

segment _TEXT public align=16 class=CODE use16
global ne_entry
extern WinExec
%if COOPERATIVE
extern GetCurrentTask, GetNumTasks, IsTask, TaskFirst, TaskNext
%if BLOCKING_TIMER
extern SetTimer, GetMessage
%else
extern PeekMessage
%endif
%endif

ne_entry:
    mov ax, seg command_line
    mov ds, ax
    push ds
    mov ax, command_line
    push ax
    push word 1                      ; SW_SHOWNORMAL
    call far WinExec
    cmp ax, 31                       ; WinExec returns an instance handle on success.
%if OUTSIDE
    ja .unexpected
%else
    jbe .unexpected
%endif
%if COOPERATIVE
    mov [child_instance], ax
    call far GetNumTasks
    cmp ax, 2
    jne .unexpected
    call far GetCurrentTask
    mov [parent_task], ax

    push ds
    push word task_entry
    call far TaskFirst
    test ax, ax
    jz .unexpected
    mov ax, [parent_task]
    cmp [task_entry + 4], ax          ; TASKENTRY.hTask
    jne .unexpected
    push ds
    push word task_entry
    call far TaskNext
    test ax, ax
    jz .unexpected
    mov ax, [child_instance]
    cmp [task_entry + 8], ax          ; TASKENTRY.hInst
    jne .unexpected
    mov ax, [parent_task]
    cmp [task_entry + 6], ax          ; TASKENTRY.hTaskParent
    jne .unexpected
    mov ax, [task_entry + 4]
    mov [child_task], ax
    push ax
    call far IsTask
    test ax, ax
    jz .unexpected

%if BLOCKING_TIMER
    push word 0                      ; Thread timer, no window or callback.
    push word 0
    push word 500
    push dword 0
    call far SetTimer
    test ax, ax
    jz .unexpected
    push ds
    push word message
    push word 0
    push word 0
    push word 0
    call far GetMessage
    cmp ax, 1
    jne .unexpected
    cmp word [message + 2], 0x0113   ; WM_TIMER delivered after yielding to the child.
    jne .unexpected
    push word [child_task]
    call far IsTask
    test ax, ax
    jnz .unexpected
%else
.pump:
    push ds
    push word message
    push word 0                      ; All parent windows and messages.
    push word 0
    push word 0
    push word 1                      ; PM_REMOVE allows the waiting child to run.
    call far PeekMessage
    push word [child_task]
    call far IsTask
    test ax, ax
    jnz .pump
%endif
    call far GetNumTasks
    cmp ax, 1
    jne .unexpected
%endif
    mov ax, 0x4c00
    int 0x21
.unexpected:
    mov ax, 0x4c0e
    int 0x21

group DGROUP _DATA _STACK

segment _DATA public align=16 class=DATA use16
%if OUTSIDE
command_line db '..\CHILD.EXE alpha "two words"', 0
%else
command_line db 'TOOLS\CHILD.EXE alpha "two words"', 0
%endif
%if COOPERATIVE
child_instance dw 0
parent_task    dw 0
child_task     dw 0
task_entry     dd 40
               times 36 db 0
message        times 18 db 0
%endif

segment _STACK stack align=16 class=STACK use16
    resb 1024
