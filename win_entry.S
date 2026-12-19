.intel_syntax noprefix
.text
.global win_entry
win_entry:
    sub rsp,40
    xor ecx,ecx
    xor edx,edx
    call main
    mov ecx,eax
    call ExitProcess
    int3
