/* Three single-use powers. All operations affect actual particles. */
.section .rodata
.align 4
power_hit_r2: .float 144.0
power_neg: .float -10000.0
power_pos: .float 10000.0
power_centers: .long 90,240,390
power_names: .asciz "REROLL"
pr_remove: .asciz "REMOVE"
pr_move: .asciz "MOVE"
pr_ready: .asciz "1 LEFT"
pr_used: .asciz "USED"
pr_select_remove: .asciz "CLICK A MASS TO REMOVE"
pr_select_move: .asciz "DRAG A MASS TO MOVE"
pr_cancel: .asciz "ESC CANCEL"
pr_close: .asciz "X"
.bss
.align 4
power_charges: .zero 12
power_mode: .zero 4 /* 0 normal, 2 remove, 3 move */
power_group: .zero 4 /* -1 when not held */
power_hover: .zero 4
power_last_x: .zero 4
power_last_y: .zero 4
power_moved: .zero 4
.text
FN reset_power
    mov dword ptr [rip+power_charges],1
    mov dword ptr [rip+power_charges+4],1
    mov dword ptr [rip+power_charges+8],1
    mov dword ptr [rip+power_mode],0
    mov dword ptr [rip+power_group],-1
    mov dword ptr [rip+power_hover],-1
    mov dword ptr [rip+power_moved],0
    END
/* Cancel an armed power. A move already applied is consumed, even on focus loss. */
FN power_cancel
    cmp dword ptr [rip+power_group],-1
    je .pc_state
    cmp dword ptr [rip+power_moved],0
    je .pc_capture
    mov dword ptr [rip+power_charges+8],0
.pc_capture:
    xor edi,edi
    call SDL_CaptureMouse_abi
.pc_state:
    mov dword ptr [rip+power_group],-1
    mov dword ptr [rip+power_hover],-1
    mov dword ptr [rip+power_mode],0
    mov dword ptr [rip+power_moved],0
    END
/* activate 1=reroll, 2=remove, 3=move; no cost on invalid target or cancellation. */
FN power_activate
    push r12
    push r13
    mov r12d,edi
    cmp edi,1
    jb .pa_done
    cmp edi,3
    ja .pa_done
    cmp dword ptr [rip+over],0
    jne .pa_done
    cmp dword ptr [rip+mouse_down],0
    jne .pa_done
    cmp dword ptr [rip+power_group],-1
    jne .pa_done
    lea rax,[rip+power_charges]
    cmp dword ptr [rax+r12*4-4],0
    je .pa_empty
    cmp [rip+power_mode],r12d
    jne .pa_change
    call power_cancel
    jmp .pa_done
.pa_empty:
    mov edi,4
    call play_sound
    jmp .pa_done
.pa_change:
    call power_cancel
    mov edi,1
    call play_sound
    cmp r12d,1
    jne .pa_arm
    cmp dword ptr [rip+qcount],0
    je .pa_done
    xor r13d,r13d
.pa_reroll:
    call next_level
    lea rdx,[rip+queue]
    cmp eax,[rdx+r13*4]
    jne .pa_store
    /* Every slot changes, including equal-valued slots. */
    cmp eax,1
    je .pa_two
    mov eax,1
    jmp .pa_store
.pa_two:
    mov eax,2
.pa_store:
    mov [rdx+r13*4],eax
    inc r13d
    cmp r13d,[rip+qcount]
    jb .pa_reroll
    call reserve_measure
    mov dword ptr [rip+power_charges],0
    jmp .pa_done
.pa_arm:
    mov [rip+power_mode],r12d
.pa_done:
    pop r13
    pop r12
    END
/* Closest actual particle within visible fluid support, not a rigid bounding circle. */
power_hit:
    cvtsi2ss xmm4,edi
    cvtsi2ss xmm5,esi
    movss xmm3,[rip+power_hit_r2]
    lea r8,[rip+particles]
    mov ecx,[rip+pcount]
    mov eax,-1
.ph_loop:
    test ecx,ecx
    jz .ph_done
    movss xmm0,[r8+X]
    subss xmm0,xmm4
    mulss xmm0,xmm0
    movss xmm1,[r8+Y]
    subss xmm1,xmm5
    mulss xmm1,xmm1
    addss xmm0,xmm1
    comiss xmm0,xmm3
    ja .ph_next
    movss xmm3,xmm0
    mov eax,[r8+PG]
.ph_next:
    add r8,PS
    dec ecx
    jmp .ph_loop
.ph_done:
    ret
/* Remove one group and compact the particle array. No changes to score or queue. */
FN power_remove
    cmp edi,0
    jl .pr_no
    cmp edi,N
    jae .pr_no
    lea r8,[rip+bodies]
    mov eax,edi
    shl eax,5
    cmp dword ptr [r8+rax+LV],0
    je .pr_no
    mov dword ptr [r8+rax+LV],0
    mov dword ptr [r8+rax+AGE],0
    mov r8d,edi
    lea rsi,[rip+particles]
    mov rdi,rsi
    mov ecx,[rip+pcount]
    xor edx,edx
.pr_loop:
    test ecx,ecx
    jz .pr_commit
    cmp [rsi+PG],r8d
    je .pr_next
    movdqu xmm0,[rsi]
    movdqu xmm1,[rsi+16]
    movdqu [rdi],xmm0
    movdqu [rdi+16],xmm1
    add rdi,PS
    inc edx
.pr_next:
    add rsi,PS
    dec ecx
    jmp .pr_loop
.pr_commit:
    mov [rip+pcount],edx
    mov dword ptr [rip+power_charges+4],0
    mov dword ptr [rip+danger_frames],0
    call fluid_centers
    call power_cancel
.pr_no:
    END
/* Translate all particles of selected mass by one common vector.
 * Clamp the common displacement to the vessel, preserving shape/area.
 * Simulation is paused while held, so no merges occur until release. */
FN power_translate
    push r12
    push r13
    mov r12d,[rip+power_group]
    cmp r12d,-1
    je .pt_done
    cvtsi2ss xmm4,edi
    cvtsi2ss xmm5,esi
    /* Determine vertical allowed displacement from every particle. */
    movss xmm2,[rip+power_neg]
    movss xmm3,[rip+power_pos]
    lea r8,[rip+particles]
    mov ecx,[rip+pcount]
.pt_y:
    test ecx,ecx
    jz .pt_yend
    cmp [r8+PG],r12d
    jne .pt_ynext
    movss xmm0,[rip+pminy]
    subss xmm0,[r8+Y]
    maxss xmm2,xmm0
    movss xmm0,[rip+pmaxy]
    subss xmm0,[r8+Y]
    minss xmm3,xmm0
.pt_ynext:
    add r8,PS
    dec ecx
    jmp .pt_y
.pt_yend:
    maxss xmm5,xmm2
    minss xmm5,xmm3
    /* Same neck and corner constraints as particle_clamp. */
    movss xmm2,[rip+power_neg]
    movss xmm3,[rip+power_pos]
    lea r8,[rip+particles]
    mov ecx,[rip+pcount]
.pt_x:
    test ecx,ecx
    jz .pt_xend
    cmp [r8+PG],r12d
    jne .pt_xnext
    movss xmm0,[r8+Y]
    addss xmm0,xmm5
    movss xmm1,[rip+pneck]
    subss xmm1,xmm0
    maxss xmm1,[rip+fzero]
    mulss xmm1,[rip+pdiag]
    subss xmm0,[rip+pcorner]
    maxss xmm0,[rip+fzero]
    addss xmm1,xmm0
    movss xmm0,[rip+pminx]
    addss xmm0,xmm1
    subss xmm0,[r8+X]
    maxss xmm2,xmm0
    movss xmm0,[rip+pmaxx]
    subss xmm0,xmm1
    subss xmm0,[r8+X]
    minss xmm3,xmm0
.pt_xnext:
    add r8,PS
    dec ecx
    jmp .pt_x
.pt_xend:
    /* Too-wide mass cannot fit at requested height. Keep previous position. */
    comiss xmm2,xmm3
    ja .pt_done
    maxss xmm4,xmm2
    minss xmm4,xmm3
    xorps xmm0,xmm0
    ucomiss xmm4,xmm0
    jne .pt_move
    ucomiss xmm5,xmm0
    je .pt_done
.pt_move:
    mov dword ptr [rip+power_moved],1
    lea r8,[rip+particles]
    mov ecx,[rip+pcount]
.pt_loop:
    test ecx,ecx
    jz .pt_centers
    cmp [r8+PG],r12d
    jne .pt_next
    movss xmm0,[r8+X]
    addss xmm0,xmm4
    movss [r8+X],xmm0
    movss [r8+16],xmm0
    movss xmm0,[r8+Y]
    addss xmm0,xmm5
    movss [r8+Y],xmm0
    movss [r8+20],xmm0
    mov qword ptr [r8+VX],0
.pt_next:
    add r8,PS
    dec ecx
    jmp .pt_loop
.pt_centers:
    call fluid_centers
.pt_done:
    pop r13
    pop r12
    END
/* Pointer down: rdi=x,rsi=y. Return 1 if consumed. */
FN power_down
    push r12
    push r13
    mov r12d,edi
    mov r13d,esi
    cmp esi,86
    jl .pd_play
    cmp esi,133
    jg .pd_play
    /* Three separated 126x47 buttons. */
    mov eax,1
    cmp edi,27
    jl .pd_play
    cmp edi,153
    jle .pd_button
    mov eax,2
    cmp edi,177
    jl .pd_play
    cmp edi,303
    jle .pd_button
    mov eax,3
    cmp edi,327
    jl .pd_play
    cmp edi,453
    jg .pd_play
.pd_button:
    mov edi,eax
    call power_activate
    jmp .pd_yes
.pd_play:
    cmp dword ptr [rip+power_mode],0
    je .pd_no
    cmp dword ptr [rip+power_group],-1
    jne .pd_yes
    mov edi,r12d
    mov esi,r13d
    call power_hit
    test eax,eax
    js .pd_yes
    cmp dword ptr [rip+power_mode],2
    jne .pd_move
    mov edi,eax
    call power_remove
    jmp .pd_yes
.pd_move:
    mov [rip+power_group],eax
    mov [rip+power_hover],eax
    mov [rip+power_last_x],r12d
    mov [rip+power_last_y],r13d
    mov dword ptr [rip+power_moved],0
    mov eax,[rip+event+12]
    mov [rip+mouse_device],eax
    mov eax,[rip+event+8]
    mov [rip+mouse_window],eax
    mov edi,1
    call SDL_CaptureMouse_abi
.pd_yes:
    mov eax,1
    jmp .pd_return
.pd_no:
    xor eax,eax
.pd_return:
    pop r13
    pop r12
    END
/* Move/hover from a matching SDL mouse event. */
FN power_motion
    cmp dword ptr [rip+power_group],-1
    je .pm_hover
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne .pm_done
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne .pm_done
    /* Matching button release or focus loss ends the move. */
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    xchg edi,[rip+power_last_x]
    xchg esi,[rip+power_last_y]
    neg edi
    neg esi
    add edi,[rip+power_last_x]
    add esi,[rip+power_last_y]
    call power_translate
    jmp .pm_done
.pm_hover:
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call power_hit
    mov [rip+power_hover],eax
    jmp .pm_done
.pm_cancel:
    call power_cancel
.pm_done:
    END
FN power_release
    cmp dword ptr [rip+power_group],-1
    je .pu_done
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne .pu_done
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne .pu_done
    mov edi,[rip+event+20]
    sub edi,[rip+power_last_x]
    mov esi,[rip+event+24]
    sub esi,[rip+power_last_y]
    call power_translate
    call power_cancel
.pu_done:
    END
/* Buttons use same alpha texture art as the rest of UI. */
FN draw_powers
    push r12
    push r13
    xor r12d,r12d
.dp_loop:
    lea rax,[rip+power_centers]
    mov r13d,[rax+r12*4]
    mov edi,r13d
    mov esi,109
    mov edx,64
    mov ecx,25
    mov r8d,0x57354f
    lea eax,[r12+1]
    cmp eax,[rip+power_mode]
    jne .dp_outer
    mov r8d,0xffd6e8
.dp_outer:
    xor r9d,r9d
    call organic
    mov edi,r13d
    mov esi,109
    mov edx,62
    mov ecx,23
    mov r8d,0x342237
    xor r9d,r9d
    call organic
    lea rdx,[rip+power_names]
    cmp r12d,0
    je .dp_name
    lea rdx,[rip+pr_remove]
    cmp r12d,1
    je .dp_name
    lea rdx,[rip+pr_move]
.dp_name:
    mov edi,r13d
    mov esi,91
    mov ecx,1
    mov r8d,0xffd6e8
    lea rax,[rip+power_charges]
    cmp dword ptr [rax+r12*4],0
    jne .dp_label
    mov r8d,0x946d88
.dp_label:
    call center_text
    lea rdx,[rip+pr_ready]
    lea rax,[rip+power_charges]
    cmp dword ptr [rax+r12*4],0
    jne .dp_charge
    lea rdx,[rip+pr_used]
.dp_charge:
    mov edi,r13d
    mov esi,110
    mov ecx,1
    mov r8d,0xc090ae
    call center_text
    inc r12d
    cmp r12d,3
    jb .dp_loop
    /* Borderless window close control. */
    mov edi,456
    mov esi,23
    mov edx,15
    mov ecx,15
    mov r8d,0x513047
    call ellipse
    LABEL 456,15,pr_close,1,0xffe5ee
    pop r13
    pop r12
    END
/* Hint under board, replaces normal aiming instruction while armed. */
FN draw_power_hint
    cmp dword ptr [rip+power_mode],2
    jne .dh_move
    LABEL 282,701,pr_select_remove,1,0xffd6e8
    jmp .dh_cancel
.dh_move:
    LABEL 282,701,pr_select_move,1,0xffd6e8
.dh_cancel:
    LABEL 282,721,pr_cancel,1,0xc090ae
    END
/* Deterministic regression tests for actual particle data and charges. */
FN test_power
    sub rsp,16
    call reset_game
    mov edi,1
    call power_activate
    cmp dword ptr [rip+power_charges],0
    jne .tp_fail1
    cmp dword ptr [rip+queue],1
    je .tp_fail1
    cmp dword ptr [rip+queue+4],1
    je .tp_fail1
    cmp dword ptr [rip+queue+8],2
    je .tp_fail1
    call reset_game
    call drop
    mov eax,[rip+pcount]
    mov [rbp-4],eax
    mov eax,[rip+particles+X]
    mov [rbp-8],eax
    mov edi,3
    call power_activate
    mov dword ptr [rip+power_group],0
    mov edi,30
    mov esi,80
    call power_translate
    mov eax,[rbp-4]
    cmp [rip+pcount],eax
    jne .tp_fail2
    movss xmm0,[rip+particles+X]
    comiss xmm0,[rbp-8]
    jbe .tp_fail2
    call power_cancel
    cmp dword ptr [rip+power_charges+8],0
    jne .tp_fail2
    mov edi,2
    call power_activate
    xor edi,edi
    call power_remove
    cmp dword ptr [rip+pcount],0
    jne .tp_fail3
    cmp dword ptr [rip+power_charges+4],0
    jne .tp_fail3
    /* Move using real SDL event records, including stale motion state. */
    call reset_game
    call drop
    mov eax,[rip+pcount]
    mov [rbp-4],eax
    mov eax,[rip+particles+X]
    mov [rbp-8],eax
    TEST_MOUSE 0x401,390,109,0x101
    TEST_MOUSE 0x402,390,109,1
    cmp dword ptr [rip+power_mode],3
    jne .tp_fail2
    TEST_MOUSE 0x401,240,189,0x101
    cmp dword ptr [rip+power_group],0
    jne .tp_fail2
    TEST_MOUSE 0x400,290,330,0
    cmp dword ptr [rip+power_group],0
    jne .tp_fail2
    TEST_MOUSE 0x402,300,360,1
    cmp dword ptr [rip+power_group],-1
    jne .tp_fail2
    cmp dword ptr [rip+power_charges+8],0
    jne .tp_fail2
    mov eax,[rbp-4]
    cmp [rip+pcount],eax
    jne .tp_fail2
    movss xmm0,[rip+particles+X]
    comiss xmm0,[rbp-8]
    jbe .tp_fail2
    xor eax,eax
    END
.tp_fail1: mov eax,61; END
.tp_fail2: mov eax,62; END
.tp_fail3: mov eax,63; END
