/* Input state machine. A click only selects. Only a matching release after
 * an intentional held-button drag can throw. No launch from motion/down. */
/* Squared, bounded drag distance. */
drag_distance:
    mov eax,edi
    imul eax,eax
    mov edx,esi
    imul edx,edx
    add eax,edx
    ret
/* hit_queue(x,y) -> slot index or -1; actual visible ellipse, not a column. */
hit_queue:
    sub esi,189
    cmp esi,-14
    jl .hq_miss
    cmp esi,14
    jg .hq_miss
    xor r8d,r8d
    lea r9,[rip+qpos]
    lea r10,[rip+queue]
    lea r11,[rip+radii]
.hq_loop:
    mov eax,[r10+r8*4]
    cvtss2si ecx,[r11+rax*4]
    cmp ecx,43
    jle .hq_size
    mov ecx,43
.hq_size:
    add ecx,10
    mov eax,edi
    sub eax,[r9+r8*4]
    cvtsi2ss xmm0,eax
    cvtsi2ss xmm1,ecx
    divss xmm0,xmm1
    mulss xmm0,xmm0
    cvtsi2ss xmm1,esi
    mov eax,14
    cvtsi2ss xmm2,eax
    divss xmm1,xmm2
    mulss xmm1,xmm1
    addss xmm0,xmm1
    comiss xmm0,[rip+fone]
    jbe .hq_hit
    inc r8d
    cmp r8d,3
    jl .hq_loop
.hq_miss:
    mov eax,-1
    ret
.hq_hit:
    mov eax,r8d
    ret
FN cancel_drag
    mov eax,[rip+mouse_down]
    mov dword ptr [rip+mouse_down],0
    mov dword ptr [rip+mouse_moved],0
    test eax,eax
    jz .cd_done
    xor edi,edi
    call SDL_CaptureMouse_abi
.cd_done:
    END
FN input
.in_poll:
    lea rdi,[rip+event]
    call SDL_PollEvent_abi
    test eax,eax
    jz .in_done
    call handle_event
    cmp dword ptr [rip+running],0
    jne .in_poll
.in_done:
    END
FN handle_event
    mov eax,[rip+event]
    cmp eax,0x100
    je .in_quit
    cmp eax,0x200
    je .in_window
    cmp eax,0x300
    je .in_key
    cmp eax,0x400
    je .in_motion
    cmp eax,0x401
    je .in_down
    cmp eax,0x402
    je .in_up
    jmp input_again
.in_window:
    cmp byte ptr [rip+event+12],13 /* focus lost */
    je .in_cancel
    cmp byte ptr [rip+event+12],14 /* close */
    je .in_quit
    jmp input_again
.in_key:
    mov eax,[rip+event+20]
    cmp eax,27
    je .in_quit
    cmp byte ptr [rip+event+13],0 /* no repeated keydown */
    jne input_again
    cmp eax,114
    je .in_reset
    cmp dword ptr [rip+mouse_down],0
    jne input_again
    cmp eax,32
    je .in_drop
    cmp eax,1073741904
    je .in_left
    cmp eax,1073741903
    je .in_right
    sub eax,49
    cmp eax,2
    ja input_again
    mov [rip+selected],eax
    lea rdx,[rip+qpos]
    mov edi,[rdx+rax*4]
    call set_aim
    jmp input_again
.in_left:
    mov edi,[rip+aim]
    sub edi,15
    call set_aim
    jmp input_again
.in_right:
    mov edi,[rip+aim]
    add edi,15
    call set_aim
    jmp input_again
.in_motion:
    cmp dword ptr [rip+mouse_down],0
    je input_again
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne input_again
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne input_again
    test dword ptr [rip+event+16],1 /* left button held */
    jz .in_cancel
    mov edi,[rip+event+20]
    sub edi,[rip+drag_start]
    mov esi,[rip+event+24]
    sub esi,[rip+drag_start_y]
    mov eax,edi
    add eax,[rip+aim]
    mov [rip+shot_x],eax
    lea eax,[rsi+189]
    mov [rip+shot_y],eax
    call drag_distance
    cmp eax,100
    jl input_again
    mov dword ptr [rip+mouse_moved],1
    jmp input_again
.in_down:
    cmp byte ptr [rip+event+16],1
    jne input_again
    cmp byte ptr [rip+event+17],1
    jne input_again
    cmp dword ptr [rip+event+12],-1 /* synthetic touch mouse */
    je input_again
    cmp dword ptr [rip+mouse_down],0 /* duplicate down */
    jne input_again
    cmp dword ptr [rip+over],0
    jne input_again
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call hit_queue
    test eax,eax
    js input_again
    mov [rip+selected],eax
    lea rdx,[rip+qpos]
    mov edi,[rdx+rax*4]
    call set_aim
    cmp dword ptr [rip+cooldown],0
    jne input_again
    mov dword ptr [rip+mouse_down],1
    mov dword ptr [rip+mouse_moved],0
    mov eax,[rip+event+12]
    mov [rip+mouse_device],eax
    mov eax,[rip+event+8]
    mov [rip+mouse_window],eax
    mov eax,[rip+event+20]
    mov [rip+drag_start],eax
    mov eax,[rip+event+24]
    mov [rip+drag_start_y],eax
    mov eax,[rip+aim]
    mov [rip+shot_x],eax
    mov dword ptr [rip+shot_y],189
    mov edi,1
    call SDL_CaptureMouse_abi
    jmp input_again
.in_up:
    cmp byte ptr [rip+event+16],1
    jne input_again
    cmp byte ptr [rip+event+17],0
    jne input_again
    cmp dword ptr [rip+mouse_down],1
    jne input_again
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne input_again
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne input_again
    cmp dword ptr [rip+mouse_moved],1
    jne .in_cancel
    mov edi,[rip+event+20]
    sub edi,[rip+drag_start]
    mov esi,[rip+event+24]
    sub esi,[rip+drag_start_y]
    call drag_distance
    cmp eax,100
    jl .in_cancel
    mov edi,[rip+event+20]
    sub edi,[rip+drag_start]
    mov esi,[rip+event+24]
    sub esi,[rip+drag_start_y]
    call shot_vector
    call cancel_drag
    call drop
    jmp input_again
.in_drop:
    mov dword ptr [rip+launch_vx],0
    mov eax,[rip+shot_default]
    mov [rip+launch_vy],eax
    call drop
    jmp input_again
.in_reset:
    call cancel_drag
    call reset_game
    jmp input_again
.in_quit:
    call cancel_drag
    mov dword ptr [rip+running],0
    jmp input_again
.in_cancel:
    call cancel_drag
input_again:
    END
/* Inject fully formed SDL event records into the same dispatcher. */
.macro TEST_MOUSE type,x,y,state,device=0
    mov dword ptr [rip+event],\type
    mov dword ptr [rip+event+8],1
    mov dword ptr [rip+event+12],\device
    mov dword ptr [rip+event+16],\state
    mov dword ptr [rip+event+20],\x
    mov dword ptr [rip+event+24],\y
    call handle_event
.endm
FN test_input
    sub rsp,16
    call reset_game
    /* Click first jelly; selection only, never drop. */
    TEST_MOUSE 0x401,125,189,0x101
    cmp dword ptr [rip+selected],0
    jne .ti_fail1
    cmp dword ptr [rip+pcount],0
    jne .ti_fail1
    TEST_MOUSE 0x402,125,189,1
    cmp dword ptr [rip+pcount],0
    jne .ti_fail1
    cmp dword ptr [rip+mouse_down],0
    jne .ti_fail1
    /* Invalid gap between slots does not arm. */
    TEST_MOUSE 0x401,182,189,0x101
    cmp dword ptr [rip+mouse_down],0
    jne .ti_fail2
    /* Hold and move second jelly, duplicate down and unrelated release. */
    TEST_MOUSE 0x401,240,189,0x101
    TEST_MOUSE 0x400,320,110,1
    TEST_MOUSE 0x401,125,189,0x101
    TEST_MOUSE 0x402,320,110,1,-1
    cmp dword ptr [rip+pcount],0
    jne .ti_fail3
    cmp dword ptr [rip+selected],1
    jne .ti_fail3
    cmp dword ptr [rip+mouse_down],1
    jne .ti_fail3
    TEST_MOUSE 0x402,320,110,1
    cmp dword ptr [rip+pcount],0
    je .ti_fail4
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fzero]
    jbe .ti_fail4
    movss xmm0,[rip+particles+VY]
    comiss xmm0,[rip+fzero]
    jae .ti_fail4
    /* Duplicate release must not cause another shot, even off cooldown. */
    mov dword ptr [rip+cooldown],0
    mov eax,[rip+pcount]
    mov [rbp-4],eax
    TEST_MOUSE 0x402,320,110,1
    mov eax,[rbp-4]
    cmp [rip+pcount],eax
    jne .ti_fail4
    /* Small jitter is not a throw. */
    call reset_game
    TEST_MOUSE 0x401,355,189,0x101
    TEST_MOUSE 0x400,358,193,1
    TEST_MOUSE 0x402,358,193,1
    cmp dword ptr [rip+pcount],0
    jne .ti_fail5
    cmp dword ptr [rip+selected],2
    jne .ti_fail5
    /* Focus loss cancels, then release cannot throw. */
    TEST_MOUSE 0x401,355,189,0x101
    TEST_MOUSE 0x400,290,300,1
    mov dword ptr [rip+event],0x200
    mov byte ptr [rip+event+12],13
    call handle_event
    TEST_MOUSE 0x402,290,300,1
    cmp dword ptr [rip+pcount],0
    jne .ti_fail6
    /* Key repeat and space while dragging are ignored. */
    mov dword ptr [rip+event],0x300
    mov byte ptr [rip+event+13],1
    mov dword ptr [rip+event+20],32
    call handle_event
    cmp dword ptr [rip+pcount],0
    jne .ti_fail7
    TEST_MOUSE 0x401,355,189,0x101
    mov dword ptr [rip+event],0x300
    mov byte ptr [rip+event+13],0
    mov dword ptr [rip+event+20],32
    call handle_event
    cmp dword ptr [rip+pcount],0
    jne .ti_fail7
    call cancel_drag
    xor eax,eax
    END
.ti_fail1: mov eax,41; END
.ti_fail2: mov eax,42; END
.ti_fail3: mov eax,43; END
.ti_fail4: mov eax,44; END
.ti_fail5: mov eax,45; END
.ti_fail6: mov eax,46; END
.ti_fail7: mov eax,47; END
