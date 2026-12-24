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
    /* Equal and opposite pressure impulse. */
    movaps xmm2,xmm1
    mulss xmm2,[rip+qcontact]
    movss xmm0,[r14+rcx*4]
    subss xmm0,xmm2
    movss [r14+rcx*4],xmm0
    movss xmm0,[r14+rcx*4+4]
    addss xmm0,xmm2
    movss [r14+rcx*4+4],xmm0
    /* Correct center overlap and squeeze both bodies, bounded to avoid
     * disappearing shapes. The vertical extent grows to conserve area. */
    mulss xmm1,[rip+fhalf]
    movss xmm0,[r13+rcx*4]
    subss xmm0,xmm1
    maxss xmm0,[rip+fleft]
    movss [r13+rcx*4],xmm0
    movss xmm0,[r13+rcx*4+4]
    addss xmm0,xmm1
    minss xmm0,[rip+fright]
    movss [r13+rcx*4+4],xmm0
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
    cmp dword ptr [r8+rcx*4],32
    jle .rt_posnext
    mov dword ptr [r8+rcx*4],32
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
/* Sample a deforming gel into its own particle field. The band is confined
 * horizontally. Its shape follows effective width/height and contact pressure.
 * This is a reduced-order soft body, not a second full jar simulation. */
FN reserve_draw
    push r12
    push r13
    push r14
    push r15
    sub rsp,32
    xor r12d,r12d
.rd_loop:
    cmp r12d,[rip+qcount]
    jae .rd_done
    lea rax,[rip+queue]
    mov r13d,[rax+r12*4]
    lea rax,[rip+qpos]
    mov r14d,[rax+r12*4]
    lea rax,[rip+qwidth]
    mov r15d,[rax+r12*4]
    lea rax,[rip+qheight]
    mov eax,[rax+r12*4]
    mov [rbp-36],eax
    lea rax,[rip+reserve_bodies]
    mov ecx,r12d
    shl ecx,5
    add rax,rcx
    cvtsi2ss xmm0,r14d
    movss [rax+X],xmm0
    movss xmm0,[rip+qcentery]
    movss [rax+Y],xmm0
    mov [rax+LV],r13d
    mov dword ptr [rip+reserve_pcount],0
    /* Three rows: a flatter central core, shorter upper/lower rows.
     * Contact stretching shifts the outer rows and changes the field outline. */
    mov eax,[rbp-36]
    sub eax,10
    cmp eax,5
    jge .rd_rows
    mov eax,5
.rd_rows:
    mov [rbp-40],eax
    neg eax
    mov [rbp-44],eax
.rd_row:
    mov eax,r15d
    sub eax,10
    cmp dword ptr [rbp-44],0
    je .rd_range
    sub eax,8
.rd_range:
    cmp eax,4
    jge .rd_extent
    mov eax,4
.rd_extent:
    mov [rbp-48],eax
    neg eax
    mov [rbp-52],eax
.rd_sample:
    mov eax,[rip+reserve_pcount]
    shl eax,5
    lea rdx,[rip+reserve_particles]
    add rdx,rax
    mov eax,r14d
    add eax,[rbp-52]
    /* Asymmetric edge deformation follows velocity, rather than fixed oval. */
    lea rax,[rip+qvelocity]
    cvtss2si eax,[rax+r12*4]
    sar eax,1
    cmp dword ptr [rbp-44],0
    jl .rd_topshear
    neg eax
.rd_topshear:
    add eax,r14d
    add eax,[rbp-52]
    cmp eax,45
    jl .rd_nextsample
    cmp eax,435
    jg .rd_nextsample
    cvtsi2ss xmm0,eax
    movss [rdx+X],xmm0
    mov eax,[rbp-44]
    add eax,189
    cvtsi2ss xmm0,eax
    movss [rdx+Y],xmm0
    lea eax,[r12+N]
    mov [rdx+PG],eax
    inc dword ptr [rip+reserve_pcount]
.rd_nextsample:
    add dword ptr [rbp-52],8
    mov eax,[rbp-52]
    cmp eax,[rbp-48]
    jle .rd_sample
    mov eax,[rbp-40]
    add [rbp-44],eax
    cmp [rbp-44],eax
    jle .rd_row
    lea edi,[r12+N]
    call draw_fluid
    cmp r12d,[rip+selected]
    jne .rd_next
    mov edi,r14d
    mov esi,[rbp-36]
    add esi,193
    lea rdx,[rip+selected_text]
    mov ecx,1
    mov r8d,0xffe5ef
    call center_text
.rd_next:
    inc r12d
    jmp .rd_loop
.rd_done:
    add rsp,32
    pop r15
    pop r14
    pop r13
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
