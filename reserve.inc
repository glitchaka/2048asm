/* Independent horizontal reserve: damped elastic contact, volume-preserving
 * width/height deformation, variable occupancy and alternating edge entries.
 * No gameplay particles are modified by the reserve solver.
 * Visual samples form a separate scalar-field surface, not static sprites. */
.equ QMAX,4
.section .rodata
.balign 4
qbase: .long 0,35,39,43,48,54,61,68,72,76,80,80,80,80,80,80
qinitial: .long 125,240,355
qstiff: .float 0.075
qdamp: .float 0.80
qcontact: .float 0.18
qtwenty: .float 20
qmaxv: .float 12
qminv: .float -12
qcentery: .float 189
.bss
.balign 16
qpos: .zero QMAX*4
qcenter: .zero QMAX*4
qvelocity: .zero QMAX*4
qwidth: .zero QMAX*4
qheight: .zero QMAX*4
qtarget: .zero QMAX*4
qcount: .zero 4
qwait: .zero 4
qside: .zero 4
qspent: .zero 4
drag_origin: .zero 4
launch_origin: .zero 4
reserve_bodies: .zero QMAX*SZ
reserve_particles: .zero 256*PS
reserve_pcount: .zero 4
.text
FN reserve_reset
    mov dword ptr [rip+qcount],3
    mov dword ptr [rip+qwait],90
    mov dword ptr [rip+qside],0
    mov dword ptr [rip+qspent],0
    mov dword ptr [rip+drag_origin],240
    mov dword ptr [rip+launch_origin],0
    mov dword ptr [rip+queue+12],0
    lea rdi,[rip+qvelocity]
    xor eax,eax
    mov ecx,QMAX
    rep stosd
    xor ecx,ecx
    lea r8,[rip+qinitial]
    lea r9,[rip+qpos]
    lea r10,[rip+qcenter]
.rr_loop:
    mov eax,[r8+rcx*4]
    mov [r9+rcx*4],eax
    cvtsi2ss xmm0,eax
    movss [r10+rcx*4],xmm0
    inc ecx
    cmp ecx,3
    jl .rr_loop
    call reserve_measure
    END
/* Determine effective widths based on volume and the space actually available.
 * Target centers are centered as one pack, not assigned to fixed slots. */
FN reserve_measure
    push r12
    push r13
    push r14
    push r15
    mov r12d,[rip+qcount]
    test r12d,r12d
    jz .rm_end
    lea r13,[rip+queue]
    lea r14,[rip+qbase]
    xor r15d,r15d
    xor ecx,ecx
.rm_sum:
    mov eax,[r13+rcx*4]
    mov eax,[r14+rax*4]
    add r15d,eax
    inc ecx
    cmp ecx,r12d
    jl .rm_sum
    /* Available half-width, allowing a small separation between neighbors. */
    mov r8d,187
    mov eax,r12d
    shl eax,1
    sub r8d,eax
    cmp r15d,r8d
    jg .rm_compress
    mov r8d,r15d
.rm_compress:
    xor ecx,ecx
    lea r9,[rip+qwidth]
    lea r10,[rip+qheight]
    xor r11d,r11d
.rm_size:
    mov eax,[r13+rcx*4]
    mov eax,[r14+rax*4]
    mov edi,eax
    imul eax,r8d
    xor edx,edx
    /* Divisor is positive; all active levels are >=1. */
    mov [r9+rcx*4],eax
    push rcx
    mov ecx,r15d
    div ecx
    pop rcx
    mov [r9+rcx*4],eax
    add r11d,eax
    mov esi,eax
    mov eax,edi
    imul eax,20
    xor edx,edx
    push rcx
    mov ecx,esi
    div ecx
    pop rcx
    cmp eax,32
    jle .rm_h
    mov eax,32
.rm_h:
    mov [r10+rcx*4],eax
    inc ecx
    cmp ecx,r12d
    jl .rm_size
    mov eax,r12d
    dec eax
    shl eax,1
    add r11d,eax
    mov edx,240
    sub edx,r11d
    xor ecx,ecx
    lea r10,[rip+qtarget]
.rm_centers:
    mov eax,[r9+rcx*4]
    add edx,eax
    mov [r10+rcx*4],edx
    add edx,eax
    add edx,4
    inc ecx
    cmp ecx,r12d
    jl .rm_centers
.rm_end:
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* Compact all state arrays on removal. Remaining identities keep their
 * position and velocity; a replacement does not overwrite the used value. */
FN reserve_remove
    mov ecx,[rip+selected]
    mov r8d,[rip+qcount]
    dec r8d
    cmp ecx,r8d
    jae .rrem_done
.rrem_shift:
    lea rax,[rip+queue]
    mov edx,[rax+rcx*4+4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qpos]
    mov edx,[rax+rcx*4+4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qcenter]
    mov edx,[rax+rcx*4+4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qvelocity]
    mov edx,[rax+rcx*4+4]
    mov [rax+rcx*4],edx
    inc ecx
    cmp ecx,r8d
    jl .rrem_shift
.rrem_done:
    mov [rip+qcount],r8d
    lea rax,[rip+queue]
    mov dword ptr [rax+r8*4],0
    mov eax,[rip+selected]
    cmp eax,r8d
    jl .rrem_sel
    mov eax,r8d
    dec eax
    jns .rrem_sel
    xor eax,eax
.rrem_sel:
    mov [rip+selected],eax
    inc dword ptr [rip+qspent]
    mov dword ptr [rip+qwait],34
    test r8d,r8d
    jnz .rrem_measure
    mov dword ptr [rip+qwait],16
.rrem_measure:
    call reserve_measure
    END
/* Insert from alternating sides. Existing gels retain velocity and identity. */
FN reserve_enter
    push r12
    push r13
    mov r12d,[rip+qcount]
    cmp r12d,QMAX
    jae .rent_end
    call next_level
    mov r13d,eax
    cmp dword ptr [rip+qside],0
    jne .rent_right
    mov ecx,r12d
.rent_shift:
    test ecx,ecx
    jz .rent_left
    lea rax,[rip+queue]
    mov edx,[rax+rcx*4-4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qpos]
    mov edx,[rax+rcx*4-4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qcenter]
    mov edx,[rax+rcx*4-4]
    mov [rax+rcx*4],edx
    lea rax,[rip+qvelocity]
    mov edx,[rax+rcx*4-4]
    mov [rax+rcx*4],edx
    dec ecx
    jmp .rent_shift
.rent_left:
    test r12d,r12d
    jz .rent_lpos
    inc dword ptr [rip+selected]
.rent_lpos:
    xor ecx,ecx
    mov edi,50
    mov edx,0x41000000 /* 8.0 */
    mov dword ptr [rip+qside],1
    jmp .rent_store
.rent_right:
    mov ecx,r12d
    mov edi,430
    mov edx,0xc1000000 /* -8.0 */
    mov dword ptr [rip+qside],0
.rent_store:
    lea rax,[rip+queue]
    mov [rax+rcx*4],r13d
    lea rax,[rip+qpos]
    mov [rax+rcx*4],edi
    cvtsi2ss xmm0,edi
    lea rax,[rip+qcenter]
    movss [rax+rcx*4],xmm0
    lea rax,[rip+qvelocity]
    mov [rax+rcx*4],edx
    inc dword ptr [rip+qcount]
    mov dword ptr [rip+qwait],48
    call reserve_measure
.rent_end:
    pop r13
    pop r12
    END
/* Damped horizontal motion, contact forces and local compression.
 * Width is compressed at contact; height compensates to preserve area.
 * A held drag locks the reserve so the held identity cannot be displaced. */
FN reserve_tick
    push r12
    push r13
    push r14
    push r15
    cmp dword ptr [rip+mouse_down],0
    jne .rt_end
    cmp dword ptr [rip+qwait],0
    je .rt_arrive
    dec dword ptr [rip+qwait]
    jnz .rt_measure
.rt_arrive:
    mov eax,[rip+qcount]
    cmp eax,3
    jb .rt_enter
    cmp eax,QMAX
    jae .rt_measure
    cmp dword ptr [rip+qspent],2
    jb .rt_measure
    /* Fourth gel only when the current reserve has room. */
    mov eax,[rip+qwidth]
    add eax,[rip+qwidth+4]
    add eax,[rip+qwidth+8]
    cmp eax,137
    ja .rt_measure
.rt_enter:
    call reserve_enter
.rt_measure:
    call reserve_measure
    mov r12d,[rip+qcount]
    test r12d,r12d
    jz .rt_end
    lea r13,[rip+qcenter]
    lea r14,[rip+qvelocity]
    lea r15,[rip+qwidth]
    xor ecx,ecx
.rt_move:
    lea rax,[rip+qtarget]
    cvtsi2ss xmm0,dword ptr [rax+rcx*4]
    subss xmm0,[r13+rcx*4]
    mulss xmm0,[rip+qstiff]
    addss xmm0,[r14+rcx*4]
    mulss xmm0,[rip+qdamp]
    maxss xmm0,[rip+qminv]
    minss xmm0,[rip+qmaxv]
    movss [r14+rcx*4],xmm0
    addss xmm0,[r13+rcx*4]
    maxss xmm0,[rip+fleft]
    minss xmm0,[rip+fright]
    movss [r13+rcx*4],xmm0
    inc ecx
    cmp ecx,r12d
    jl .rt_move
    xor ecx,ecx
.rt_pair:
    lea eax,[rcx+1]
    cmp eax,r12d
    jae .rt_positions
    movss xmm0,[r13+rcx*4+4]
    subss xmm0,[r13+rcx*4]
    mov eax,[r15+rcx*4]
    add eax,[r15+rcx*4+4]
    cvtsi2ss xmm1,eax
    subss xmm1,xmm0
    comiss xmm1,[rip+fzero]
    jbe .rt_next
    /* Width scales with volume: use the uncompressed level sizes as mass
     * weights. An incoming small gel cannot kick a large gel equally far. */
    lea rax,[rip+queue]
    mov edx,[rax+rcx*4]
    mov eax,[rax+rcx*4+4]
    lea r9,[rip+qbase]
    cvtsi2ss xmm3,dword ptr [r9+rax*4]
    cvtsi2ss xmm4,dword ptr [r9+rdx*4]
    addss xmm4,xmm3
    divss xmm3,xmm4
    movss xmm4,[rip+fone]
    subss xmm4,xmm3
    movaps xmm2,xmm1
    mulss xmm2,[rip+qcontact]
    addss xmm2,xmm2
    movaps xmm0,xmm2
    mulss xmm0,xmm3
    movss xmm5,[r14+rcx*4]
    subss xmm5,xmm0
    movss [r14+rcx*4],xmm5
    mulss xmm2,xmm4
    movss xmm5,[r14+rcx*4+4]
    addss xmm5,xmm2
    movss [r14+rcx*4+4],xmm5
    /* Mass-weighted positional correction, not a second launch impulse. */
    movaps xmm0,xmm1
    mulss xmm0,xmm3
    movss xmm2,[r13+rcx*4]
    subss xmm2,xmm0
    maxss xmm2,[rip+fleft]
    movss [r13+rcx*4],xmm2
    movaps xmm0,xmm1
    mulss xmm0,xmm4
    movss xmm2,[r13+rcx*4+4]
    addss xmm2,xmm0
    minss xmm2,[rip+fright]
    movss [r13+rcx*4+4],xmm2
    mulss xmm1,[rip+fhalf]
    cvtss2si eax,xmm1
    sar eax,1
    cmp eax,12
    jle .rt_squeeze
    mov eax,12
.rt_squeeze:
    lea rdx,[rip+qheight]
    sub [r15+rcx*4],eax
    sub [r15+rcx*4+4],eax
    add [rdx+rcx*4],eax
    add [rdx+rcx*4+4],eax
.rt_next:
    inc ecx
    jmp .rt_pair
.rt_positions:
    xor ecx,ecx
    lea rdx,[rip+qpos]
    lea r8,[rip+qheight]
.rt_pos:
    cvtss2si eax,[r13+rcx*4]
    mov [rdx+rcx*4],eax
    mov eax,[r15+rcx*4]
    cmp eax,18
    jge .rt_hcap
    mov dword ptr [r15+rcx*4],18
.rt_hcap:
    /* Preserve the nominal cross-sectional area under contact strain. */
    lea rax,[rip+queue]
    mov eax,[rax+rcx*4]
    lea r9,[rip+qbase]
    mov eax,[r9+rax*4]
    imul eax,20
    mov r10d,ecx
    xor edx,edx
    mov ecx,[r15+r10*4]
    div ecx
    mov ecx,r10d
    cmp eax,40
    jle .rt_area
    mov eax,40
.rt_area:
    mov [r8+rcx*4],eax
    lea rdx,[rip+qpos]
.rt_posnext:
    inc ecx
    cmp ecx,r12d
    jl .rt_pos
.rt_end:
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* Real pointer origin, clamped by the same radius limits as drop(). */
reserve_origin:
    mov ecx,[rip+selected]
    lea rdx,[rip+qpos]
    mov eax,[rdx+rcx*4]
    lea rdx,[rip+queue]
    mov ecx,[rdx+rcx*4]
    lea rdx,[rip+radii]
    cvtss2si ecx,[rdx+rcx*4]
    lea edx,[rcx+LEFT]
    cmp eax,edx
    cmovl eax,edx
    mov edx,RIGHT
    sub edx,ecx
    cmp eax,edx
    cmovg eax,edx
    ret
/* The feeder and the handoff share the same liquid samples. A held gel
 * stretches along the pull, contracts across it and moves with the grab.
 * The sample is deterministic while the feeder is held. */
.section .rodata
.balign 4
grab_max: .float 100
grab_pull: .float .30
grab_strain: .float .008
grab_speed: .float .60
.text
/* edi = reserve group; produce its current contour and centroid. */
FN reserve_sample
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,56
    mov r12d,edi
    lea rax,[rip+queue]
    mov eax,[rax+r12*4]
    mov [rbp-44],eax
    lea rdx,[rip+radii]
    cvttss2si r14d,[rdx+rax*4]
    sub r14d,3
    mov eax,r14d
    imul eax,eax
    mov [rbp-48],eax
    lea rax,[rip+qpos]
    cvtsi2ss xmm0,dword ptr [rax+r12*4]
    movss [rbp-52],xmm0
    movss xmm0,[rip+qcentery]
    movss [rbp-56],xmm0
    lea rax,[rip+qwidth]
    mov eax,[rax+r12*4]
    sub eax,10
    cvtsi2ss xmm0,eax
    cvtsi2ss xmm1,r14d
    divss xmm0,xmm1
    movss [rbp-60],xmm0
    lea rax,[rip+qheight]
    mov eax,[rax+r12*4]
    sub eax,10
    cvtsi2ss xmm0,eax
    divss xmm0,xmm1
    movss [rbp-64],xmm0
    mov dword ptr [rbp-68],0
    mov dword ptr [rbp-72],0
    movss xmm0,[rip+fone]
    movss [rbp-76],xmm0
    mov dword ptr [rbp-80],0
    mov dword ptr [rbp-84],0
    cmp r12d,[rip+selected]
    jne .rs_center
    cmp dword ptr [rip+mouse_down],0
    je .rs_center
    cmp dword ptr [rip+mouse_moved],0
    je .rs_center
    mov eax,[rip+shot_x]
    sub eax,[rip+drag_origin]
    cvtsi2ss xmm0,eax
    mov eax,[rip+shot_y]
    sub eax,189
    cvtsi2ss xmm1,eax
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    maxss xmm2,[rip+fone]
    sqrtss xmm2,xmm2
    divss xmm0,xmm2
    divss xmm1,xmm2
    movss [rbp-68],xmm0
    movss [rbp-72],xmm1
    minss xmm2,[rip+grab_max]
    movaps xmm3,xmm2
    mulss xmm3,[rip+grab_strain]
    addss xmm3,[rip+fone]
    movss xmm4,[rip+fone]
    divss xmm4,xmm3
    movss [rbp-76],xmm4
    subss xmm3,xmm4
    movss [rbp-80],xmm3
    mulss xmm2,[rip+grab_pull]
    movss [rbp-84],xmm2
.rs_center:
    lea r13,[rip+reserve_bodies]
    mov eax,r12d
    shl eax,5
    add r13,rax
    mov eax,[rbp-44]
    mov [r13+LV],eax
    movss xmm0,[rbp-68]
    mulss xmm0,[rbp-84]
    addss xmm0,[rbp-52]
    movss [r13+X],xmm0
    movss xmm0,[rbp-72]
    mulss xmm0,[rbp-84]
    addss xmm0,[rbp-56]
    movss [r13+Y],xmm0
    mov dword ptr [rip+reserve_pcount],0
    mov r15d,r14d
    and r15d,-8
    neg r15d
.rs_y:
    mov ebx,r14d
    and ebx,-8
    neg ebx
.rs_x:
    mov eax,ebx
    imul eax,eax
    mov edx,r15d
    imul edx,edx
    add eax,edx
    cmp eax,[rbp-48]
    ja .rs_next
    cmp dword ptr [rip+reserve_pcount],256
    jae .rs_done
    cvtsi2ss xmm0,ebx
    mulss xmm0,[rbp-60]
    cvtsi2ss xmm1,r15d
    mulss xmm1,[rbp-64]
    /* Area-preserving directional stretch of the particle cloud. */
    movaps xmm2,xmm0
    mulss xmm2,[rbp-68]
    movaps xmm3,xmm1
    mulss xmm3,[rbp-72]
    addss xmm2,xmm3
    mulss xmm2,[rbp-80]
    mulss xmm0,[rbp-76]
    mulss xmm1,[rbp-76]
    movaps xmm3,xmm2
    mulss xmm3,[rbp-68]
    addss xmm0,xmm3
    mulss xmm2,[rbp-72]
    addss xmm1,xmm2
    addss xmm0,[r13+X]
    addss xmm1,[r13+Y]
    mov eax,[rip+reserve_pcount]
    shl eax,5
    lea rdi,[rip+reserve_particles]
    add rdi,rax
    movss [rdi+X],xmm0
    movss [rdi+Y],xmm1
    call particle_clamp
    lea eax,[r12+N]
    mov [rdi+PG],eax
    inc dword ptr [rip+reserve_pcount]
.rs_next:
    add ebx,8
    cmp ebx,r14d
    jle .rs_x
    add r15d,8
    cmp r15d,r14d
    jle .rs_y
.rs_done:
    add rsp,56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    END
/* edi = destination group. Copy the exact visible sample at release.
 * The feeder slot is removed by drop only after this succeeds. */
FN reserve_handoff
    push r12
    push r13
    push r14
    sub rsp,8
    mov r12d,edi
    mov edi,[rip+selected]
    call reserve_sample
    mov r13d,[rip+reserve_pcount]
    mov eax,[rip+pcount]
    add eax,r13d
    cmp eax,PMAX
    ja .rh_fail
    test r13d,r13d
    jz .rh_fail
    lea rsi,[rip+reserve_particles]
    lea rdi,[rip+particles]
    mov eax,[rip+pcount]
    shl eax,5
    add rdi,rax
    movss xmm4,[rip+launch_vx]
    mulss xmm4,[rip+grab_speed]
    movss xmm5,[rip+launch_vy]
    mulss xmm5,[rip+grab_speed]
    mov r14d,r13d
.rh_copy:
    mov rax,[rsi+X]
    mov [rdi+X],rax
    mov [rdi+16],rax
    movss [rdi+VX],xmm4
    movss [rdi+VY],xmm5
    mov [rdi+PG],r12d
    add rsi,PS
    add rdi,PS
    dec r14d
    jnz .rh_copy
    add [rip+pcount],r13d
    xor eax,eax
    jmp .rh_end
.rh_fail:
    mov eax,1
.rh_end:
    add rsp,8
    pop r14
    pop r13
    pop r12
    END
FN reserve_draw
    push r12
    sub rsp,8
    xor r12d,r12d
.rd_loop:
    cmp r12d,[rip+qcount]
    jae .rd_done
    mov edi,r12d
    call reserve_sample
    lea edi,[r12+N]
    call draw_fluid
    cmp r12d,[rip+selected]
    jne .rd_next
    cmp dword ptr [rip+mouse_down],0
    jne .rd_next
    lea rax,[rip+qpos]
    mov edi,[rax+r12*4]
    lea rax,[rip+qheight]
    mov esi,[rax+r12*4]
    add esi,193
    lea rdx,[rip+selected_text]
    mov ecx,1
    mov r8d,0xffe5ef
    call center_text
.rd_next:
    inc r12d
    jmp .rd_loop
.rd_done:
    add rsp,8
    pop r12
    END
/* Deterministic test: removal preserves neighbors, delayed left/right entry,
 * moving hitboxes, bounds, pressure compression and variable capacity. */
FN test_reserve
    push r12
    push r13
    call reset_game
    mov dword ptr [rip+queue],4
    mov dword ptr [rip+queue+4],2
    mov dword ptr [rip+queue+8],3
    call reserve_remove
    cmp dword ptr [rip+qcount],2
    jne .tr_fail
    cmp dword ptr [rip+queue],4
    jne .tr_fail
    cmp dword ptr [rip+queue+4],3
    jne .tr_fail
    cmp dword ptr [rip+qpos+4],355
    jne .tr_fail
    call reserve_tick
    cmp dword ptr [rip+qcount],2
    jne .tr_fail
    mov r12d,33
.tr_wait:
    call reserve_tick
    dec r12d
    jnz .tr_wait
    cmp dword ptr [rip+qcount],3
    jne .tr_fail
    cmp dword ptr [rip+queue+4],4
    jne .tr_fail
    cmp dword ptr [rip+queue+8],3
    jne .tr_fail
    cmp dword ptr [rip+qpos],80
    jg .tr_fail
    cmp dword ptr [rip+qside],1
    jne .tr_fail
    mov r12d,90
.tr_settle:
    call reserve_tick
    dec r12d
    jnz .tr_settle
    mov edi,[rip+qpos+4]
    mov esi,189
    call hit_queue
    cmp eax,1
    jne .tr_fail
    /* Force a genuine contact; the effective width must decrease. */
    call reset_game
    mov dword ptr [rip+qcenter],0x43660000
    mov dword ptr [rip+qcenter+4],0x43700000
    call reserve_tick
    cmp dword ptr [rip+qwidth],35
    jge .tr_fail
    cmp dword ptr [rip+qheight],20
    jle .tr_fail
    call reset_game
    mov dword ptr [rip+qspent],2
    mov dword ptr [rip+qwait],0
    call reserve_tick
    cmp dword ptr [rip+qcount],4
    jne .tr_fail
    call reset_game
    xor eax,eax
    jmp .tr_done
.tr_fail:
    mov eax,81
.tr_done:
    pop r13
    pop r12
    END

/* Verify release coordinates before any new physics step, so a discontinuity
 * cannot be concealed by later simulation or by rendering. */
FN test_handoff
    sub rsp,16
    call reset_game
    mov dword ptr [rip+selected],0
    mov dword ptr [rip+mouse_down],1
    mov dword ptr [rip+mouse_moved],1
    mov dword ptr [rip+drag_origin],125
    mov dword ptr [rip+shot_x],145
    mov dword ptr [rip+shot_y],289
    xor edi,edi
    call reserve_sample
    mov eax,[rip+reserve_particles+X]
    mov [rbp-4],eax
    mov eax,[rip+reserve_particles+Y]
    mov [rbp-8],eax
    mov eax,[rip+reserve_pcount]
    mov [rbp-12],eax
    mov edi,20
    mov esi,100
    call shot_vector
    mov dword ptr [rip+launch_origin],125
    call drop
    mov eax,[rbp-4]
    cmp [rip+particles+X],eax
    jne .th_fail
    mov eax,[rbp-8]
    cmp [rip+particles+Y],eax
    jne .th_fail
    mov eax,[rbp-12]
    cmp [rip+pcount],eax
    jne .th_fail
    cmp dword ptr [rip+qcount],2
    jne .th_fail
    call reset_game
    xor eax,eax
    END
.th_fail:
    mov eax,82
    END
