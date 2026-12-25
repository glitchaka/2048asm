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
/* hit_queue(x,y) -> slot index or -1; visible organic shape bounds. */
hit_queue:
    sub esi,189
    cmp esi,-32
    jl .hq_miss
    cmp esi,32
    jg .hq_miss
    xor r8d,r8d
    lea r9,[rip+qpos]
    lea r10,[rip+qwidth]
    lea r11,[rip+qheight]
.hq_loop:
    cmp r8d,[rip+qcount]
    jae .hq_miss
    mov ecx,[r10+r8*4]
    mov eax,edi
    sub eax,[r9+r8*4]
    cvtsi2ss xmm0,eax
    cvtsi2ss xmm1,ecx
    divss xmm0,xmm1
    mulss xmm0,xmm0
    cvtsi2ss xmm1,esi
    cvtsi2ss xmm2,dword ptr [r11+r8*4]
    divss xmm1,xmm2
    mulss xmm1,xmm1
    addss xmm0,xmm1
    comiss xmm0,[rip+fone]
    jbe .hq_hit
    inc r8d
    jmp .hq_loop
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
    cmp dword ptr [rip+menu_active],0
    je .in_dispatch
    call menu_event
    jmp input_again
.in_dispatch:
    mov eax,[rip+event]
    cmp eax,0x100
    je .in_quit
    cmp eax,0x200
    je .in_window
    cmp eax,0x300
    je .in_key
    cmp eax,0x301
    je .in_keyup
    cmp eax,0x400
    je .in_motion
    cmp eax,0x401
    je .in_down
    cmp eax,0x402
    je .in_up
    jmp input_again
.in_window:
    cmp byte ptr [rip+event+12],13 /* focus lost */
    je .in_focus_lost
    cmp byte ptr [rip+event+12],14 /* close */
    je .in_quit
    jmp input_again
 .in_keyup:
    mov eax,[rip+event+20]
    call arrow_bit
    not eax
    and [rip+key_held],eax
    jmp input_again
.in_key:
    mov eax,[rip+event+20]
    cmp eax,27
    jne .in_key_normal
    cmp dword ptr [rip+power_mode],0
    je .in_menu
    call power_cancel
    jmp input_again
.in_key_normal:
    cmp dword ptr [rip+mouse_down],0
    jne .in_key_drag
    cmp byte ptr [rip+event+13],0
    jne input_again
    cmp eax,114
    je .in_reset
 .in_normal_keys:
    cmp dword ptr [rip+power_mode],0
    jne input_again
    mov eax,[rip+event+20]
    cmp eax,32
    je .in_drop
    call arrow_bit
    test eax,eax
    jz .in_select
    or [rip+key_held],eax
    mov dword ptr [rip+key_aim],1
    jmp input_again
.in_select:
    mov eax,[rip+event+20]
    sub eax,49
    cmp eax,[rip+qcount]
    jae input_again
    /* Selection changes the queued value only; launcher origin and aim are independent. */
    mov [rip+selected],eax
    mov dword ptr [rip+key_aim],1
    jmp input_again
.in_key_drag:
    cmp eax,114
    jne input_again
    cmp byte ptr [rip+event+13],0
    je .in_reset
    jmp input_again
.in_motion:
    cmp dword ptr [rip+power_mode],0
    je .in_normal_motion
    call power_motion
    jmp input_again
.in_normal_motion:
    cmp dword ptr [rip+mouse_down],0
    je input_again
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne input_again
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne input_again
    /* Captured motion can report a stale button mask. The matching UP
       event or focus loss is authoritative. */
    mov edi,[rip+event+20]
    sub edi,[rip+drag_start]
    mov esi,[rip+event+24]
    sub esi,[rip+drag_start_y]
    mov eax,edi
    add eax,[rip+drag_origin]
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
    /* Accept touch-synthesized mouse too; device id is checked on release. */
    cmp dword ptr [rip+mouse_down],0 /* duplicate down */
    jne input_again
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    cmp edi,435
    jl .in_power
    cmp esi,44
    jle .in_quit
.in_power:
    cmp dword ptr [rip+over],0
    jne input_again
    call power_down
    test eax,eax
    jnz input_again
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call hit_queue
    test eax,eax
    jns .in_pick
    /* Once selected, the whole playing area accepts aim drags. */
    cmp dword ptr [rip+event+20],44
    jl input_again
    cmp dword ptr [rip+event+20],436
    jg input_again
    cmp dword ptr [rip+event+24],248
    jl input_again
    cmp dword ptr [rip+event+24],684
    jg input_again
    mov eax,[rip+selected]
    cmp dword ptr [rip+qcount],0
    je input_again
.in_pick:
    /* Selection changes the queued value only; launcher origin and aim are independent. */
    mov [rip+selected],eax
    mov dword ptr [rip+key_aim],1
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
    call reserve_origin
    mov [rip+drag_origin],eax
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
    cmp dword ptr [rip+power_mode],0
    je .in_normal_up
    call power_release
    jmp input_again
.in_normal_up:
    cmp dword ptr [rip+mouse_down],1
    jne input_again
    mov eax,[rip+event+12]
    cmp eax,[rip+mouse_device]
    jne input_again
    mov eax,[rip+event+8]
    cmp eax,[rip+mouse_window]
    jne input_again
    /* Use final release displacement even if no motion event arrived. */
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
    mov [rip+key_dx],edi
    mov [rip+key_dy],esi
    mov dword ptr [rip+key_aim],1
    /* Keep the final visible deformation until the handoff completes. */
    mov eax,edi
    add eax,[rip+drag_origin]
    mov [rip+shot_x],eax
    lea eax,[rsi+189]
    mov [rip+shot_y],eax
    mov dword ptr [rip+mouse_moved],1
    call shot_vector
    mov eax,[rip+drag_origin]
    mov [rip+launch_origin],eax
    call drop
    call cancel_drag
    jmp input_again
.in_drop:
    mov edi,[rip+key_dx]
    mov esi,[rip+key_dy]
    call shot_vector
    mov dword ptr [rip+key_aim],1
    call drop
    jmp input_again
.in_reset:
    call power_cancel
    call cancel_drag
    call reset_game
    jmp input_again
.in_menu:
    call power_cancel
    call cancel_drag
    mov dword ptr [rip+key_held],0
    mov dword ptr [rip+menu_active],1
    jmp input_again
.in_quit:
    mov edi,2
    call play_sound
    call power_cancel
    call cancel_drag
    mov dword ptr [rip+running],0
    jmp input_again
.in_focus_lost:
    mov dword ptr [rip+key_held],0
    mov dword ptr [rip+key_ticks],0
    call power_cancel
.in_cancel:
    call cancel_drag
input_again:
    END
/* SDL arrows -> held bit mask. */
arrow_bit:
    sub eax,1073741903
    cmp eax,3
    ja .ab_none
    mov ecx,eax
    mov eax,1
    shl eax,cl
    ret
.ab_none:
    xor eax,eax
    ret
/* Frame-based continuous aiming independent of OS key-repeat. Accelerates
 * from two to six logical units per frame; target stays in canvas. */
aim_tick:
    cmp dword ptr [rip+mouse_down],0
    jne .at_idle
    cmp dword ptr [rip+power_mode],0
    jne .at_idle
    mov ecx,[rip+key_held]
    test ecx,ecx
    jz .at_idle
    inc dword ptr [rip+key_ticks]
    mov eax,[rip+key_ticks]
    shr eax,3
    add eax,2
    cmp eax,6
    jle .at_speed
    mov eax,6
.at_speed:
    xor edi,edi
    xor esi,esi
    test ecx,1
    jz .at_left
    add edi,eax
.at_left:
    test ecx,2
    jz .at_down
    sub edi,eax
.at_down:
    test ecx,4
    jz .at_up
    add esi,eax
.at_up:
    test ecx,8
    jz .at_clamp
    sub esi,eax
.at_clamp:
    add edi,[rip+key_dx]
    add edi,[rip+aim]
    add esi,[rip+key_dy]
    mov eax,44
    cmp edi,eax
    cmovl edi,eax
    mov eax,436
    cmp edi,eax
    cmovg edi,eax
    mov eax,-80
    cmp esi,eax
    cmovl esi,eax
    mov eax,490
    cmp esi,eax
    cmovg esi,eax
    sub edi,[rip+aim]
    mov [rip+key_dx],edi
    mov [rip+key_dy],esi
    ret
.at_idle:
    mov dword ptr [rip+key_ticks],0
    ret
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
/* Inject SDL keydown events, including arrow repeats. */
.macro TEST_KEY key,repeat=0
    mov dword ptr [rip+event],0x300
    mov byte ptr [rip+event+13],\repeat
    mov dword ptr [rip+event+20],\key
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
    /* A coalesced drag with no motion event still launches on release. */
    call reset_game
    TEST_MOUSE 0x401,240,189,0x101
    TEST_MOUSE 0x402,310,310,1
    cmp dword ptr [rip+pcount],0
    je .ti_fail4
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
    /* Left + down: angle changes, origin stays fixed and no shot yet. */
    call reset_game
    TEST_KEY 1073741904
    TEST_KEY 1073741904,1
    call aim_tick
    call aim_tick
    cmp dword ptr [rip+aim],240
    jne .ti_fail8
    cmp dword ptr [rip+key_dx],-4
    jne .ti_fail8
    cmp dword ptr [rip+pcount],0
    jne .ti_fail8
    TEST_KEY 32
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fzero]
    jae .ti_fail8
    movss xmm0,[rip+particles+VY]
    comiss xmm0,[rip+fzero]
    jbe .ti_fail8
    /* Up: cross through zero, then launch above the spawn position. */
    call reset_game
    TEST_KEY 1073741906
    .rept 35
    call aim_tick
    .endr
    TEST_KEY 32
    movss xmm0,[rip+particles+VY]
    comiss xmm0,[rip+fzero]
    jae .ti_fail9
    /* Right: origin, vector and velocity remain fixed on changing slots. */
    call reset_game
    TEST_KEY 1073741903
    call aim_tick
    TEST_KEY 51
    cmp dword ptr [rip+aim],240
    jne .ti_fail10
    cmp dword ptr [rip+key_dx],2
    jne .ti_fail10
    TEST_KEY 32
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fzero]
    jbe .ti_fail10
    /* Repeated space cannot spawn another mass. */
    mov dword ptr [rip+cooldown],0
    mov eax,[rip+pcount]
    mov [rbp-4],eax
    TEST_KEY 32,1
    mov eax,[rbp-4]
    cmp [rip+pcount],eax
    jne .ti_fail10
    call test_aim_selection
    END
.ti_fail8: mov eax,48; END
.ti_fail9: mov eax,49; END
.ti_fail10: mov eax,50; END
.ti_fail1: mov eax,41; END
.ti_fail2: mov eax,42; END
.ti_fail3: mov eax,43; END
.ti_fail4: mov eax,44; END
.ti_fail5: mov eax,45; END
.ti_fail6: mov eax,46; END
.ti_fail7: mov eax,47; END

/* Regression: both keyboard and mouse selection must preserve the complete
 * trajectory, and all three queued values must use the identical actual shot. */
.macro TEST_AIM_STATE slot
    cmp dword ptr [rip+selected],\slot
    jne .tas_fail
    cmp dword ptr [rip+aim],240
    jne .tas_fail
    cmp dword ptr [rip+key_dx],-72
    jne .tas_fail
    cmp dword ptr [rip+key_dy],115
    jne .tas_fail
    cmp dword ptr [rip+key_aim],1
    jne .tas_fail
    cmp dword ptr [rip+pcount],0
    jne .tas_fail
.endm
.macro TEST_AIM_SLOT slot,key,x,level
    call reset_game
    mov dword ptr [rip+queue],1
    mov dword ptr [rip+queue+4],2
    mov dword ptr [rip+queue+8],3
    mov dword ptr [rip+key_dx],-72
    mov dword ptr [rip+key_dy],115
    mov dword ptr [rip+key_aim],1
    TEST_KEY \key
    TEST_AIM_STATE \slot
    TEST_MOUSE 0x401,\x,189,0x101
    TEST_AIM_STATE \slot
    TEST_MOUSE 0x402,\x,189,1
    TEST_AIM_STATE \slot
    mov edi,-72
    mov esi,115
    call shot_vector
    mov eax,[rip+launch_vx]
    mov [rbp-4],eax
    mov eax,[rip+launch_vy]
    mov [rbp-8],eax
    TEST_KEY 32
    cmp dword ptr [rip+pcount],0
    je .tas_fail
    cmp dword ptr [rip+bodies+LV],\level
    jne .tas_fail
    cmp dword ptr [rip+bodies+X],0x43700000 /* 240.0 */
    jne .tas_fail
    mov eax,[rbp-4]
    cmp [rip+bodies+VX],eax
    jne .tas_fail
    cmp [rip+particles+VX],eax
    jne .tas_fail
    mov eax,[rbp-8]
    cmp [rip+bodies+VY],eax
    jne .tas_fail
    cmp [rip+particles+VY],eax
    jne .tas_fail
.endm
FN test_aim_selection
    sub rsp,16
    TEST_AIM_SLOT 0,49,125,1
    TEST_AIM_SLOT 1,50,240,2
    TEST_AIM_SLOT 2,51,355,3
    /* Test repeated changes without a reset as well. */
    call reset_game
    mov dword ptr [rip+key_dx],-72
    mov dword ptr [rip+key_dy],115
    mov dword ptr [rip+key_aim],1
    TEST_KEY 49
    TEST_AIM_STATE 0
    TEST_KEY 51
    TEST_AIM_STATE 2
    TEST_KEY 50
    TEST_AIM_STATE 1
    TEST_MOUSE 0x401,355,189,0x101
    TEST_AIM_STATE 2
    TEST_MOUSE 0x402,355,189,1
    TEST_AIM_STATE 2
    TEST_MOUSE 0x401,125,189,0x101
    TEST_MOUSE 0x402,125,189,1
    TEST_AIM_STATE 0
    xor eax,eax
    END
.tas_fail:
    mov eax,51
    END
