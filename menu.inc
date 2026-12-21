/* Borderless title menu and native window hit test. */
.section .rodata
menu_start: .asciz "START"
menu_continue: .asciz "CONTINUE"
menu_exit: .asciz "EXIT"
menu_sub: .asciz "2 TO 256"
menu_hint: .asciz "DRAG TO AIM AND RELEASE"
menu_studio: .asciz "BUTTCLAPDEV"
.bss
.align 4
menu_active: .zero 4
menu_started: .zero 4
menu_pressed: .zero 4
.text
/* SDL_HitTest callback: window, point*, userdata. Native ABI. */
window_hit_test:
#ifdef _WIN32
    mov rax,rdx
#else
    mov rax,rsi
#endif
    xor edx,edx
    cmp dword ptr [rax+4],80
    jge .wh_return
    cmp dword ptr [rax],435
    jge .wh_return
    mov edx,1
.wh_return:
    mov eax,edx
    ret
FN draw_menu
    LABEL 240,170,str_title,3,0xffd6e8
    LABEL 240,228,menu_sub,2,0xffdf88
    mov edi,240
    mov esi,370
    mov edx,108
    mov ecx,32
    mov r8d,0xf8c7de
    xor r9d,r9d
    call organic
    cmp dword ptr [rip+menu_started],0
    jne .dm_continue
    LABEL 240,354,menu_start,2,0x4a294a
    jmp .dm_exit
.dm_continue:
    LABEL 240,354,menu_continue,2,0x4a294a
.dm_exit:
    mov edi,240
    mov esi,464
    mov edx,108
    mov ecx,32
    mov r8d,0x57354f
    xor r9d,r9d
    call organic
    LABEL 240,448,menu_exit,2,0xffe5ee
    LABEL 240,628,menu_hint,1,0xc090ae
    LABEL 240,705,menu_studio,1,0xe4bdd5
    cmp dword ptr [rip+st_armed],0
    je .dm_done
    LABEL 240,274,st_prompt,1,0xffdf88
.dm_done:
    END
menu_hit:
    xor eax,eax
    cmp edi,132
    jl .mh_ret
    cmp edi,348
    jg .mh_ret
    cmp esi,338
    jl .mh_ret
    cmp esi,402
    jle .mh_start
    cmp esi,432
    jl .mh_ret
    cmp esi,496
    jg .mh_ret
    mov eax,2
    ret
.mh_start:
    mov eax,1
.mh_ret:
    ret
FN menu_event
    call st_menu_event
    test eax,eax
    jnz .me_done
    mov eax,[rip+event]
    cmp eax,0x100
    je .me_exit
    cmp eax,0x200
    jne .me_key
    cmp byte ptr [rip+event+12],14
    je .me_exit
    cmp byte ptr [rip+event+12],13
    jne .me_done
    mov dword ptr [rip+menu_pressed],0
    jmp .me_done
.me_key:
    cmp eax,0x300
    jne .me_down
    cmp byte ptr [rip+event+13],0
    jne .me_done
    cmp dword ptr [rip+event+20],13
    je .me_start
    cmp dword ptr [rip+event+20],27
    je .me_exit
    jmp .me_done
.me_down:
    cmp eax,0x401
    jne .me_up
    cmp byte ptr [rip+event+16],1
    jne .me_done
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call menu_hit
    mov [rip+menu_pressed],eax
    jmp .me_done
.me_up:
    cmp eax,0x402
    jne .me_done
    cmp byte ptr [rip+event+16],1
    jne .me_done
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call menu_hit
    xor ecx,ecx
    xchg ecx,[rip+menu_pressed]
    cmp eax,ecx
    jne .me_done
    cmp eax,1
    je .me_start
    cmp eax,2
    je .me_exit
    jmp .me_done
.me_start:
    cmp dword ptr [rip+menu_started],0
    jne .me_resume
    call reset_game
.me_resume:
    mov dword ptr [rip+menu_started],1
    mov dword ptr [rip+menu_active],0
    xor edi,edi
    call play_sound
    jmp .me_done
.me_exit:
    mov edi,2
    call play_sound
    mov dword ptr [rip+running],0
.me_done:
    END
FN test_menu
    mov dword ptr [rip+menu_active],1
    mov dword ptr [rip+menu_started],0
    TEST_MOUSE 0x401,240,370,0x101
    cmp dword ptr [rip+menu_active],1
    jne .tm_fail
    TEST_MOUSE 0x402,240,370,1
    cmp dword ptr [rip+menu_active],0
    jne .tm_fail
    cmp dword ptr [rip+menu_started],1
    jne .tm_fail
    xor eax,eax
    END
.tm_fail: mov eax,71; END
