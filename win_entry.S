.intel_syntax noprefix
.text
.global win_entry
win_entry:
    sub rsp,40
    call GetCommandLineW
    mov rdx,rax
    /* Skip executable name, which may be quoted. */
    cmp word ptr [rdx],34
    jne .we_unquoted
    add rdx,2
.we_quoted:
    movzx eax,word ptr [rdx]
    test eax,eax
    jz .we_normal
    add rdx,2
    cmp eax,34
    jne .we_quoted
    jmp .we_spaces
.we_unquoted:
    movzx eax,word ptr [rdx]
    test eax,eax
    jz .we_normal
    cmp eax,32
    jbe .we_spaces
    add rdx,2
    jmp .we_unquoted
.we_spaces:
    movzx eax,word ptr [rdx]
    test eax,eax
    jz .we_normal
    cmp eax,32
    ja .we_arg
    add rdx,2
    jmp .we_spaces
.we_arg:
    lea r8,[rip+test_arg]
.we_match:
    movzx eax,byte ptr [r8]
    test eax,eax
    jz .we_tail
    cmp ax,[rdx]
    jne .we_normal
    inc r8
    add rdx,2
    jmp .we_match
.we_tail:
    cmp word ptr [rdx],32
    ja .we_normal
    lea rax,[rip+exe_arg]
    mov [rsp+32],rax
    /* argv in static storage, no CRT. */
    lea rdx,[rip+win_argv]
    mov [rdx],rax
    lea rax,[rip+test_arg]
    mov [rdx+8],rax
    mov ecx,2
    jmp .we_call
.we_normal:
    xor ecx,ecx
    xor edx,edx
.we_call:
    call main
    mov ecx,eax
    call ExitProcess
    int3
.section .rodata
exe_arg: .asciz "JellyMerge.exe"
test_arg: .asciz "--self-test"
.bss
.align 8
win_argv: .zero 24
