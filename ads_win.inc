/* Optional native advertising module, Win64 only. No SDK dependency in game. */
.section .rodata
.align 2
ads_dll: .short 74,101,108,108,121,65,100,115,46,100,108,108,0
ads_init_name: .asciz "jelly_ads_init"
ads_tick_name: .asciz "jelly_ads_tick"
.bss
.align 8
ads_tick_fn: .zero 8
.text
FN ads_init
    sub rsp,32
    /* Only the EXE directory and System32, never the current working directory. */
    lea rcx,[rip+ads_dll]
    xor edx,edx
    mov r8d,0xa00
    call LoadLibraryExW
    test rax,rax
    jz .ads_init_done
    add rsp,32
    sub rsp,48
    mov [rsp+32],rax
    mov rcx,rax
    lea rdx,[rip+ads_tick_name]
    call GetProcAddress
    mov [rip+ads_tick_fn],rax
    test rax,rax
    jz .ads_init_restore
    mov rcx,[rsp+32]
    lea rdx,[rip+ads_init_name]
    call GetProcAddress
    test rax,rax
    jz .ads_disable
    mov rcx,[rip+window]
    call rax
    test eax,eax
    jnz .ads_init_restore
.ads_disable:
    mov qword ptr [rip+ads_tick_fn],0
.ads_init_restore:
    add rsp,48
    END
.ads_init_done:
    add rsp,32
    END
FN ads_tick
    xor eax,eax
    mov rax,[rip+ads_tick_fn]
    test rax,rax
    jz .ads_tick_none
    sub rsp,32
    mov ecx,[rip+over]
    call rax
    add rsp,32
    END
.ads_tick_none:
    xor eax,eax
    END
