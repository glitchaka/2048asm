/* Particle liquid: no fixed vertices, springs, rest shape or rigid center.
 * Equal-area particles interact through local pressure, cohesion and viscosity.
 * Spatial hash (16 px cells); all coordinates and velocities are independent.
 * Each particle: x,y,vx,vy,previous x/y,group,next. */
.equ PMAX,4096
.equ PS,32
.equ PG,24
.equ PN,28
.equ GC,1536
.equ FW,960
.equ FH,1520
.section .rodata
.align 4
field_fixed_scale: .float 32.0
pminx: .float 51
pmaxx: .float 429
pminy: .float 153
pmaxy: .float 677
pgravity: .float .085
pvelmax: .float 12
pvelmin: .float -12
pdamping: .float .995
pspacing: .float 8.5
pcohesion: .float .19
ppressure: .float .44
contact_damp: .float .30
pvisc: .float .32
pnear: .float 196
pcontact: .float 121
pdiffspacing: .float 10.5
pspawn: .float 189
pedge: .float 6
pdiag: .float .875
pneck: .float 188
pcorner: .float 669
pgrid: .float .0625
pstretch: .float 1.4
pflatten: .float .7142857
prejoin: .float .24
prejoin_damp: .float .94
level_particles: .long 0,21,21,29,45,57,69,89,121,149,185,225,277,317,357,421
.bss
.align 16
particles: .zero PMAX*PS
pcount: .zero 4
heads: .zero GC*4
merge_a: .zero 4
merge_b: .zero 4
field: .zero FW*FH*2
.align 16
parent: .zero PMAX*4
components: .zero PMAX*16
largest: .zero N*4
.text
/* Clamp individual particles, including the sloped neck and bottom corners. */
particle_clamp:
    movss xmm0,[rdi+Y]
    maxss xmm0,[rip+pminy]
    minss xmm0,[rip+pmaxy]
    movss [rdi+Y],xmm0
    movss xmm1,[rip+pneck]
    subss xmm1,xmm0
    maxss xmm1,[rip+fzero]
    mulss xmm1,[rip+pdiag]
    subss xmm0,[rip+pcorner]
    maxss xmm0,[rip+fzero]
    addss xmm1,xmm0
    movss xmm0,[rip+pminx]
    addss xmm0,xmm1
    movss xmm2,[rip+pmaxx]
    subss xmm2,xmm1
    movss xmm1,[rdi+X]
    maxss xmm1,xmm0
    minss xmm1,xmm2
    movss [rdi+X],xmm1
    ret
/* Insert one drop. rdi group index; body contains spawn center, velocity, radius. */
FN fluid_spawn
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,40
    mov r12d,edi
    imul eax,edi,SZ
    lea r13,[rip+bodies]
    add r13,rax
    cvttss2si r14d,[r13+RAD]
    sub r14d,3
    mov eax,r14d
    imul eax,eax
    mov [rbp-44],eax
    mov r15d,r14d
    and r15d,-8
    neg r15d
.fs_y:
    mov ebx,r14d
    and ebx,-8
    neg ebx
.fs_x:
    mov eax,ebx
    imul eax,eax
    mov edx,r15d
    imul edx,edx
    add eax,edx
    cmp eax,[rbp-44]
    ja .fs_next
    mov eax,[rip+pcount]
    cmp eax,PMAX
    jae .fs_full
    lea rdi,[rip+particles]
    shl rax,5
    add rdi,rax
    cvtsi2ss xmm0,ebx
    mulss xmm0,[rip+pstretch]
    addss xmm0,[r13+X]
    movss [rdi+X],xmm0
    cvtsi2ss xmm0,r15d
    mulss xmm0,[rip+pflatten]
    addss xmm0,[r13+Y]
    movss [rdi+Y],xmm0
    mov rax,[r13+VX]
    mov [rdi+VX],rax
    mov [rdi+PG],r12d
    call particle_clamp
    mov rax,[rdi+X]
    mov [rdi+16],rax
    inc dword ptr [rip+pcount]
.fs_next:
    add ebx,8
    cmp ebx,r14d
    jle .fs_x
    add r15d,8
    cmp r15d,r14d
    jle .fs_y
    jmp .fs_end
.fs_full:
    mov dword ptr [rip+over],1
.fs_end:
    add rsp,40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    END
/* Build grid of linked particle indices; -1 is empty. */
FN grid_build
    lea rdi,[rip+heads]
    mov ecx,GC
    mov eax,-1
    rep stosd
    lea r8,[rip+particles]
    lea r9,[rip+heads]
    xor ecx,ecx
.gb_loop:
    cmp ecx,[rip+pcount]
    jae .gb_end
    cvttss2si eax,[r8+X]
    shr eax,4
    cvttss2si edx,[r8+Y]
    shr edx,4
    shl edx,5
    add eax,edx
    mov edx,[r9+rax*4]
    mov [r8+PN],edx
    mov [r9+rax*4],ecx
    inc ecx
    add r8,PS
    jmp .gb_loop
.gb_end:
    END
/* One local pair pass. 0: pressure/cohesion and merge candidate; 1: viscosity.
 * Local corrections operate symmetrically on two independently moving particles.
 * No pair identity is stored across passes. */
FN particle_pairs
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,40
    mov [rbp-44],edi
    lea r12,[rip+particles]
    lea r13,[rip+heads]
    xor r14d,r14d
.pp_outer:
    cmp r14d,[rip+pcount]
    jae .pp_done
    mov eax,r14d
    shl rax,5
    lea r15,[r12+rax]
    cvttss2si eax,[r15+X]
    shr eax,4
    cvttss2si edx,[r15+Y]
    shr edx,4
    shl edx,5
    add eax,edx
    sub eax,33
    mov [rbp-48],eax
    mov dword ptr [rbp-52],3
.pp_row:
    mov ebx,[rbp-48]
    mov dword ptr [rbp-56],3
.pp_cell:
    mov r10d,[r13+rbx*4]
.pp_inner:
    test r10d,r10d
    js .pp_cell_next
    mov eax,r10d
    shl rax,5
    lea r11,[r12+rax]
    mov r10d,[r11+PN]
    mov eax,r14d
    shl rax,5
    cmp r11,r15
    jbe .pp_inner
    movss xmm0,[r11+X]
    subss xmm0,[r15+X]
    movss xmm1,[r11+Y]
    subss xmm1,[r15+Y]
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    comiss xmm2,[rip+pnear]
    jae .pp_inner
    mov eax,[r15+PG]
    mov edx,[r11+PG]
    cmp dword ptr [rbp-44],0
    je .pp_pressure
    /* XSPH-like velocity mixing; no attraction between different liquids. */
    cmp eax,edx
    jne .pp_contact_visc
    mov edi,r14d
    mov rsi,r11
    sub rsi,r12
    shr rsi,5
    call join_particles
    sqrtss xmm2,xmm2
    movss xmm3,[rip+pspacing]
    addss xmm3,[rip+pedge]
    subss xmm3,xmm2
    maxss xmm3,[rip+fzero]
    mulss xmm3,[rip+pvisc]
    mulss xmm3,[rip+pgrid]
    movss xmm0,[r11+VX]
    subss xmm0,[r15+VX]
    mulss xmm0,xmm3
    movss xmm1,[r11+VY]
    subss xmm1,[r15+VY]
    mulss xmm1,xmm3
    movss xmm2,[r15+VX]
    addss xmm2,xmm0
    movss [r15+VX],xmm2
    movss xmm2,[r11+VX]
    subss xmm2,xmm0
    movss [r11+VX],xmm2
    movss xmm2,[r15+VY]
    addss xmm2,xmm1
    movss [r15+VY],xmm2
    movss xmm2,[r11+VY]
    subss xmm2,xmm1
    movss [r11+VY],xmm2
    jmp .pp_inner
.pp_contact_visc:
    /* Dissipate approaching normal velocity between different gel values. */
    comiss xmm2,[rip+pcontact]
    ja .pp_inner
    maxss xmm2,[rip+fmin]
    sqrtss xmm2,xmm2
    divss xmm0,xmm2
    divss xmm1,xmm2
    movss xmm3,[r11+VX]
    subss xmm3,[r15+VX]
    mulss xmm3,xmm0
    movss xmm2,[r11+VY]
    subss xmm2,[r15+VY]
    mulss xmm2,xmm1
    addss xmm3,xmm2
    comiss xmm3,[rip+fzero]
    jae .pp_inner
    mulss xmm3,[rip+contact_damp]
    mulss xmm0,xmm3
    mulss xmm1,xmm3
    movss xmm2,[r15+VX]
    addss xmm2,xmm0
    movss [r15+VX],xmm2
    movss xmm2,[r11+VX]
    subss xmm2,xmm0
    movss [r11+VX],xmm2
    movss xmm2,[r15+VY]
    addss xmm2,xmm1
    movss [r15+VY],xmm2
    movss xmm2,[r11+VY]
    subss xmm2,xmm1
    movss [r11+VY],xmm2
    jmp .pp_inner
.pp_pressure:
    cmp eax,edx
    je .pp_distance
    comiss xmm2,[rip+pcontact]
    ja .pp_distance
    cmp dword ptr [rip+merge_a],-1
    jne .pp_distance
    imul esi,eax,SZ
    imul edi,edx,SZ
    lea rcx,[rip+bodies]
    mov esi,[rcx+rsi+LV]
    cmp esi,[rcx+rdi+LV]
    jne .pp_distance
    cmp esi,15
    jae .pp_distance
    mov [rip+merge_a],eax
    mov [rip+merge_b],edx
.pp_distance:
    comiss xmm2,[rip+fmin]
    ja .pp_normal
    movss xmm0,[rip+fone]
    xorps xmm1,xmm1
    movss xmm2,[rip+fmin]
    jmp .pp_force
.pp_normal:
    sqrtss xmm2,xmm2
    divss xmm0,xmm2
    divss xmm1,xmm2
.pp_force:
    movss xmm3,[rip+pspacing]
    cmp eax,edx
    je .pp_same_spacing
    movss xmm3,[rip+pdiffspacing]
.pp_same_spacing:
    subss xmm3,xmm2
    comiss xmm3,[rip+fzero]
    ja .pp_repel
    cmp eax,edx
    jne .pp_inner
    /* A short-range cohesive kernel, not a spring to a rest shape. */
    mulss xmm3,[rip+pcohesion]
    jmp .pp_apply
.pp_repel:
    mulss xmm3,[rip+ppressure]
.pp_apply:
    mulss xmm0,xmm3
    mulss xmm1,xmm3
    movss xmm2,[r15+X]
    subss xmm2,xmm0
    movss [r15+X],xmm2
    movss xmm2,[r11+X]
    addss xmm2,xmm0
    movss [r11+X],xmm2
    movss xmm2,[r15+Y]
    subss xmm2,xmm1
    movss [r15+Y],xmm2
    movss xmm2,[r11+Y]
    addss xmm2,xmm1
    movss [r11+Y],xmm2
    /* Keep positions in valid grid range even within the pass. */
    mov rdi,r15
    call particle_clamp
    mov rdi,r11
    call particle_clamp
    jmp .pp_inner
.pp_cell_next:
    inc ebx
    dec dword ptr [rbp-56]
    jnz .pp_cell
    add dword ptr [rbp-48],32
    dec dword ptr [rbp-52]
    jnz .pp_row
    inc r14d
    jmp .pp_outer
.pp_done:
    add rsp,40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    END
/* Transient connectivity graph. This is NOT a spring lattice: links are rebuilt
 * from proximity every substep. Detached droplets feel weak surface cohesion
 * toward their own largest connected component, never toward a rest shape. */
connectivity_init:
    lea rdx,[rip+parent]
    xor eax,eax
.ci_loop:
    cmp eax,[rip+pcount]
    jae .ci_end
    mov [rdx+rax*4],eax
    inc eax
    jmp .ci_loop
.ci_end:
    ret
/* eax index, rdx parent base -> eax root (path halving). */
root_particle:
.rp_loop:
    mov ecx,[rdx+rax*4]
    cmp eax,ecx
    je .rp_end
    mov r8d,[rdx+rcx*4]
    mov [rdx+rax*4],r8d
    mov eax,r8d
    jmp .rp_loop
.rp_end:
    ret
join_particles:
    lea rdx,[rip+parent]
    mov eax,edi
    call root_particle
    mov r9d,eax
    mov eax,esi
    call root_particle
    cmp eax,r9d
    je .jp_end
    jb .jp_swap
    mov [rdx+rax*4],r9d
    ret
.jp_swap:
    mov [rdx+r9*4],eax
.jp_end:
    ret
FN reconnect_liquid
    push r12
    push r13
    push r14
    push r15
    lea rdi,[rip+components]
    xor eax,eax
    mov ecx,PMAX*2
    rep stosq
    lea rdi,[rip+largest]
    mov eax,-1
    mov ecx,N
    rep stosd
    lea r12,[rip+particles]
    lea r13,[rip+components]
    lea r14,[rip+parent]
    xor r15d,r15d
.rl_sum:
    cmp r15d,[rip+pcount]
    jae .rl_biggest_start
    mov eax,r15d
    mov rdx,r14
    call root_particle
    mov [r14+r15*4],eax
    shl rax,4
    lea rdi,[r13+rax]
    mov eax,r15d
    shl rax,5
    lea rsi,[r12+rax]
    inc dword ptr [rdi+8]
    movss xmm0,[rdi]
    addss xmm0,[rsi+X]
    movss [rdi],xmm0
    movss xmm0,[rdi+4]
    addss xmm0,[rsi+Y]
    movss [rdi+4],xmm0
    inc r15d
    jmp .rl_sum
.rl_biggest_start:
    xor r15d,r15d
    lea r9,[rip+largest]
.rl_biggest:
    cmp r15d,[rip+pcount]
    jae .rl_attract_start
    mov eax,[r14+r15*4]
    cmp eax,r15d
    jne .rl_biggest_next
    mov ecx,r15d
    shl rcx,4
    mov ecx,[r13+rcx+8]
    mov edx,r15d
    shl rdx,5
    mov edx,[r12+rdx+PG]
    mov esi,[r9+rdx*4]
    test esi,esi
    js .rl_set
    shl rsi,4
    cmp ecx,[r13+rsi+8]
    jbe .rl_biggest_next
.rl_set:
    mov [r9+rdx*4],r15d
.rl_biggest_next:
    inc r15d
    jmp .rl_biggest
.rl_attract_start:
    xor r15d,r15d
.rl_attract:
    cmp r15d,[rip+pcount]
    jae .rl_end
    mov eax,r15d
    shl rax,5
    lea rdi,[r12+rax]
    mov eax,[rdi+PG]
    mov eax,[r9+rax*4]
    cmp eax,[r14+r15*4]
    je .rl_next
    shl rax,4
    lea rsi,[r13+rax]
    cvtsi2ss xmm2,dword ptr [rsi+8]
    movss xmm0,[rsi]
    divss xmm0,xmm2
    subss xmm0,[rdi+X]
    movss xmm1,[rsi+4]
    divss xmm1,xmm2
    subss xmm1,[rdi+Y]
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    maxss xmm2,[rip+fone]
    sqrtss xmm2,xmm2
    movss xmm3,[rip+prejoin]
    divss xmm3,xmm2
    mulss xmm0,xmm3
    mulss xmm1,xmm3
    movss xmm2,[rdi+VX]
    mulss xmm2,[rip+prejoin_damp]
    addss xmm2,xmm0
    movss [rdi+VX],xmm2
    movss xmm2,[rdi+VY]
    mulss xmm2,[rip+prejoin_damp]
    addss xmm2,xmm1
    movss [rdi+VY],xmm2
.rl_next:
    inc r15d
    jmp .rl_attract
.rl_end:
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* Reassign particle ownership; never replace two liquids with a new sphere. */
fluid_merge:
    mov eax,[rip+merge_a]
    cmp eax,-1
    je .fm_end
    mov edx,[rip+merge_b]
    cmp eax,edx
    je .fm_end
    mov r8d,eax
    imul eax,eax,SZ
    imul ecx,edx,SZ
    lea r9,[rip+bodies]
    mov esi,[r9+rax+LV]
    cmp esi,[r9+rcx+LV]
    jne .fm_end
    cmp esi,15
    jae .fm_end
    inc esi
    mov [r9+rax+LV],esi
    mov dword ptr [r9+rcx+LV],0
    mov dword ptr [r9+rax+AGE],0
    lea rdi,[rip+particles]
    mov ecx,[rip+pcount]
.fm_loop:
    test ecx,ecx
    jz .fm_score
    cmp [rdi+PG],edx
    jne .fm_next
    mov [rdi+PG],r8d
.fm_next:
    add rdi,PS
    dec ecx
    jmp .fm_loop
.fm_score:
    cmp esi,[rip+highest]
    jbe .fm_points
    mov [rip+highest],esi
.fm_points:
    mov ecx,esi
    mov eax,1
    shl eax,cl
    add [rip+score],eax
    mov eax,[rip+score]
    cmp eax,[rip+best]
    jbe .fm_win
    mov [rip+best],eax
.fm_win:
    cmp esi,8
    jne .fm_resize
    cmp dword ptr [rip+won],0
    jne .fm_resize
    mov dword ptr [rip+won],1
    mov dword ptr [rip+win_timer],180
.fm_resize:
    mov edi,r8d
    jmp fluid_resize
.fm_end:
    ret
/* The reference grows more slowly than 2x area per merge. Apply the level
 * size curve by scaling the existing particle cloud about its centroid and
 * deterministically retaining a distributed subset. No circle is regenerated.
 * rdi = merged group, esi = new level. */
FN fluid_resize
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,8
    mov r12d,edi
    lea rax,[rip+level_particles]
    mov r13d,[rax+rsi*4]
    lea r14,[rip+particles]
    mov r15d,[rip+pcount]
    mov rdi,r14
    mov ecx,r15d
    xor ebx,ebx
    xorps xmm4,xmm4
    xorps xmm5,xmm5
.fr_count:
    test ecx,ecx
    jz .fr_scale
    cmp [rdi+PG],r12d
    jne .fr_count_next
    inc ebx
    addss xmm4,[rdi+X]
    addss xmm5,[rdi+Y]
.fr_count_next:
    add rdi,PS
    dec ecx
    jmp .fr_count
.fr_scale:
    cmp ebx,r13d
    jbe .fr_done
    cvtsi2ss xmm3,ebx
    divss xmm4,xmm3
    divss xmm5,xmm3
    cvtsi2ss xmm3,r13d
    cvtsi2ss xmm2,ebx
    divss xmm3,xmm2
    sqrtss xmm3,xmm3
    mov rsi,r14
    mov rdi,r14
    xor r10d,r10d
    xor r11d,r11d
.fr_copy:
    test r15d,r15d
    jz .fr_count_store
    cmp [rsi+PG],r12d
    jne .fr_keep
    add r10d,r13d
    cmp r10d,ebx
    jb .fr_skip
    sub r10d,ebx
    movss xmm0,[rsi+X]
    subss xmm0,xmm4
    mulss xmm0,xmm3
    addss xmm0,xmm4
    movss [rsi+X],xmm0
    movss xmm0,[rsi+Y]
    subss xmm0,xmm5
    mulss xmm0,xmm3
    addss xmm0,xmm5
    movss [rsi+Y],xmm0
    /* Also move previous position to avoid injecting an artificial impulse. */
    movss xmm0,[rsi+16]
    subss xmm0,xmm4
    mulss xmm0,xmm3
    addss xmm0,xmm4
    movss [rsi+16],xmm0
    movss xmm0,[rsi+20]
    subss xmm0,xmm5
    mulss xmm0,xmm3
    addss xmm0,xmm5
    movss [rsi+20],xmm0
.fr_keep:
    movdqu xmm0,[rsi]
    movdqu xmm1,[rsi+16]
    movdqu [rdi],xmm0
    movdqu [rdi+16],xmm1
    add rdi,PS
    inc r11d
.fr_skip:
    add rsi,PS
    dec r15d
    jmp .fr_copy
.fr_count_store:
    mov [rip+pcount],r11d
.fr_done:
    add rsp,8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    END
/* Recompute centroids and counts from actual particles (for labels only). */
fluid_centers:
    lea r8,[rip+bodies]
    mov r9,r8
    mov ecx,N
.fc_clear:
    mov qword ptr [r9+X],0
    mov dword ptr [r9+16],0
    add r9,SZ
    loop .fc_clear
    lea rdi,[rip+particles]
    mov ecx,[rip+pcount]
.fc_add:
    test ecx,ecx
    jz .fc_normalize
    imul eax,[rdi+PG],SZ
    lea r9,[r8+rax]
    movss xmm0,[r9+X]
    addss xmm0,[rdi+X]
    movss [r9+X],xmm0
    movss xmm0,[r9+Y]
    addss xmm0,[rdi+Y]
    movss [r9+Y],xmm0
    inc dword ptr [r9+16]
    add rdi,PS
    dec ecx
    jmp .fc_add
.fc_normalize:
    mov ecx,N
.fc_div:
    cmp dword ptr [r8+16],0
    je .fc_next
    cvtsi2ss xmm0,dword ptr [r8+16]
    movss xmm1,[r8+X]
    divss xmm1,xmm0
    movss [r8+X],xmm1
    movss xmm1,[r8+Y]
    divss xmm1,xmm0
    movss [r8+Y],xmm1
    inc dword ptr [r8+AGE]
.fc_next:
    add r8,SZ
    loop .fc_div
    ret
/* Three substeps, four pressure iterations per substep. */
FN physics
    push r12
    push r13
    push r14
    push r15
    cmp dword ptr [rip+over],0
    jne .fp_done
    call reserve_tick
    cmp dword ptr [rip+power_group],-1
    jne .fp_done
    cmp dword ptr [rip+cooldown],0
    je .fp_cd
    dec dword ptr [rip+cooldown]
.fp_cd:
    cmp dword ptr [rip+win_timer],0
    je .fp_win
    dec dword ptr [rip+win_timer]
.fp_win:
    mov r15d,3
.fp_sub:
    lea r12,[rip+particles]
    mov r13d,[rip+pcount]
.fp_move:
    test r13d,r13d
    jz .fp_solve
    mov rax,[r12+X]
    mov [r12+16],rax
    movss xmm0,[r12+VX]
    mulss xmm0,[rip+pdamping]
    maxss xmm0,[rip+pvelmin]
    minss xmm0,[rip+pvelmax]
    movss [r12+VX],xmm0
    addss xmm0,[r12+X]
    movss [r12+X],xmm0
    movss xmm0,[r12+VY]
    addss xmm0,[rip+pgravity]
    maxss xmm0,[rip+pvelmin]
    minss xmm0,[rip+pvelmax]
    movss [r12+VY],xmm0
    addss xmm0,[r12+Y]
    movss [r12+Y],xmm0
    mov rdi,r12
    call particle_clamp
    add r12,PS
    dec r13d
    jmp .fp_move
.fp_solve:
    mov r14d,4
.fp_iter:
    call grid_build
    mov dword ptr [rip+merge_a],-1
    xor edi,edi
    call particle_pairs
    call fluid_merge
    dec r14d
    jnz .fp_iter
    lea r12,[rip+particles]
    mov r13d,[rip+pcount]
.fp_velocity:
    test r13d,r13d
    jz .fp_visc
    mov rdi,r12
    call particle_clamp
    /* Position-based velocity, so contact correction is physical. */
    movss xmm0,[r12+X]
    subss xmm0,[r12+16]
    movss xmm1,[r12+Y]
    subss xmm1,[r12+20]
    maxss xmm0,[rip+pvelmin]
    minss xmm0,[rip+pvelmax]
    maxss xmm1,[rip+pvelmin]
    minss xmm1,[rip+pvelmax]
    movss [r12+VX],xmm0
    movss [r12+VY],xmm1
    add r12,PS
    dec r13d
    jmp .fp_velocity
.fp_visc:
    call grid_build
    call connectivity_init
    mov edi,1
    call particle_pairs
    call reconnect_liquid
    dec r15d
    jnz .fp_sub
    call fluid_centers
    /* A full jar ends the game only after sustained occupancy of the neck. */
    lea r12,[rip+particles]
    lea r14,[rip+bodies]
    mov r13d,[rip+pcount]
.fp_danger:
    test r13d,r13d
    jz .fp_safe
    imul eax,[r12+PG],SZ
    cmp dword ptr [r14+rax+AGE],150
    jb .fp_next
    movss xmm0,[r12+Y]
    comiss xmm0,[rip+fdanger]
    jae .fp_next
    inc dword ptr [rip+danger_frames]
    cmp dword ptr [rip+danger_frames],100
    jb .fp_done
    mov dword ptr [rip+over],1
    jmp .fp_done
.fp_next:
    add r12,PS
    dec r13d
    jmp .fp_danger
.fp_safe:
    mov dword ptr [rip+danger_frames],0
.fp_done:
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* Liquid contour from a scalar field: local circular kernels are summed,
 * then thresholded into connected silhouettes. No rigid circle is rendered. */
FN draw_fluid
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,88
    mov r12d,edi
    imul eax,edi,SZ
    cmp edi,N
    jae .df_reserve
    lea r13,[rip+bodies]
    add r13,rax
    lea rdi,[rip+field]
    xor eax,eax
    mov ecx,FW*FH/4
    rep stosq
    jmp .df_init
.df_reserve:
    sub eax,N*SZ
    lea r13,[rip+reserve_bodies]
    add r13,rax
    /* Includes the full bounded grab displacement and its kernel radius. */
    lea rdi,[rip+field+FW*250*2]
    xor eax,eax
    mov ecx,FW*400/4
    rep stosq
.df_init:
    mov dword ptr [rbp-44],FW
    mov dword ptr [rbp-48],FH
    mov dword ptr [rbp-52],0
    mov dword ptr [rbp-56],0
    lea r14,[rip+particles]
    mov r15d,[rip+pcount]
    cmp r12d,N
    jb .df_particle
    lea r14,[rip+reserve_particles]
    mov r15d,[rip+reserve_pcount]
.df_particle:
    test r15d,r15d
    jz .df_raster
    cmp [r14+PG],r12d
    jne .df_next
    movss xmm0,[r14+X]
    mulss xmm0,[rip+field_fixed_scale]
    cvtss2si eax,xmm0
    mov ecx,eax
    and ecx,15
    mov [rbp-100],ecx
    sar eax,4
    movss xmm0,[r14+Y]
    mulss xmm0,[rip+field_fixed_scale]
    cvtss2si edx,xmm0
    mov ecx,edx
    and ecx,15
    mov [rbp-104],ecx
    sar edx,4
    mov [rbp-60],eax
    mov [rbp-64],edx
    lea ecx,[rax-28]
    cmp ecx,[rbp-44]
    jge .df_min_y
    mov [rbp-44],ecx
.df_min_y:
    lea ecx,[rdx-28]
    cmp ecx,[rbp-48]
    jge .df_max_x
    mov [rbp-48],ecx
.df_max_x:
    lea ecx,[rax+29]
    cmp ecx,[rbp-52]
    jle .df_max_y
    mov [rbp-52],ecx
.df_max_y:
    lea ecx,[rdx+29]
    cmp ecx,[rbp-56]
    jle .df_stamp
    mov [rbp-56],ecx
.df_stamp:
    mov r8d,-28
    lea r11,[rip+field]
.df_ky:
    mov eax,r8d
    shl eax,4
    sub eax,[rbp-104]
    imul eax,eax
    mov r9d,784*256
    sub r9d,eax
    mov eax,[rbp-64]
    add eax,r8d
    imul eax,FW
    add eax,[rbp-60]
    lea r10,[r11+rax*2]
    mov edx,-28
.df_kx:
    mov eax,edx
    shl eax,4
    sub eax,[rbp-100]
    imul eax,eax
    mov ecx,r9d
    sub ecx,eax
    jle .df_k_next
    sar ecx,10
    movsxd rax,edx
    add word ptr [r10+rax*2],cx
.df_k_next:
    inc edx
    cmp edx,29
    jle .df_kx
    inc r8d
    cmp r8d,29
    jle .df_ky
.df_next:
    add r14,PS
    dec r15d
    jmp .df_particle
/* Fractional coverage from the scalar field and its local gradient.
 * A hard iso-threshold produces stair steps even on a larger canvas. Here
 * each boundary texel has continuous opacity; interior texels are opaque.
 * Upload only the clipped dirty rectangle, then composite with SDL blending. */
.df_raster:
    lea rax,[rip+colors]
    mov ecx,[r13+LV]
    mov eax,[rax+rcx*4]
    cmp r12d,[rip+power_hover]
    jne .df_tint_done
    cmp dword ptr [rip+power_mode],0
    je .df_tint_done
    and eax,0xfefefe
    shr eax,1
    add eax,0x7f7f7f
.df_tint_done:
    mov [rbp-76],eax
    mov eax,[rbp-44]
    max_bound_left = 90
    cmp eax,max_bound_left
    mov ecx,max_bound_left
    cmovl eax,ecx
    mov [rbp-96],eax
    mov eax,[rbp-48]
    mov ecx,294
    cmp eax,ecx
    cmovl eax,ecx
    mov [rbp-92],eax
    mov eax,[rbp-52]
    mov ecx,869
    cmp eax,ecx
    cmovg eax,ecx
    sub eax,[rbp-96]
    inc eax
    jle .df_label
    mov [rbp-88],eax
    mov eax,[rbp-56]
    mov ecx,1364
    cmp eax,ecx
    cmovg eax,ecx
    sub eax,[rbp-92]
    inc eax
    jle .df_label
    mov [rbp-84],eax
    mov r14d,[rbp-92]
.df_row:
    mov eax,[rbp-92]
    add eax,[rbp-84]
    cmp r14d,eax
    jge .df_upload
    imul eax,r14d,FW
    lea r15,[rip+field]
    lea r15,[r15+rax*2]
    lea r10,[rip+art_pixels]
    lea r10,[r10+rax*4]
    movsxd rax,dword ptr [rbp-96]
    lea rdi,[r10+rax*4]
    mov eax,[rbp-76]
    mov ecx,[rbp-88]
    rep stosd
    /* The same vector silhouette used for the vessel clips every fluid
     * texel, including fractional coverage at the rounded bottom. */
    imul eax,r14d,FW
    lea r11,[rip+jar_inside]
    add r11,rax
    mov ebx,[rbp-96]
    mov eax,ebx
    add eax,[rbp-88]
    dec eax
    mov [rbp-72],eax
    mov r8d,[rbp-76]
.df_pixel:
    cmp ebx,[rbp-72]
    jg .df_row_next
    cmp byte ptr [r11+rbx],0
    je .df_next_pixel
    movzx r9d,word ptr [r15+rbx*2]
    test r9d,r9d
    jz .df_next_pixel
    cmp r9d,420
    jae .df_opaque
    /* L1 gradient from adjacent samples; alpha = 0.5 + d / |grad|. */
    movzx ecx,word ptr [r15+rbx*2+2]
    movzx eax,word ptr [r15+rbx*2-2]
    sub ecx,eax
    mov eax,ecx
    neg eax
    cmovs eax,ecx
    mov ecx,eax
    movzx eax,word ptr [r15+rbx*2+FW*2]
    movzx edx,word ptr [r15+rbx*2-FW*2]
    sub eax,edx
    mov edx,eax
    neg edx
    cmovs edx,eax
    add ecx,edx
    inc ecx
    mov eax,r9d
    sub eax,190
    shl eax,9
    cdq
    idiv ecx
    add eax,128
    test eax,eax
    jle .df_next_pixel
    cmp eax,255
    jae .df_opaque
    jmp .df_mask
.df_opaque:
    mov eax,255
.df_mask:
    movzx edx,byte ptr [r11+rbx]
    imul eax,edx
    add eax,128
    mov edx,eax
    shr edx,8
    add eax,edx
    shr eax,8
    shl eax,24
    or eax,r8d
    mov [r10+rbx*4],eax
.df_next_pixel:
    inc ebx
    jmp .df_pixel
.df_row_next:
    inc r14d
    jmp .df_row
.df_upload:
    mov eax,[rbp-92]
    imul eax,FW
    add eax,[rbp-96]
    lea rdx,[rip+art_pixels]
    lea rdx,[rdx+rax*4]
    mov rdi,[rip+fluid_texture]
    lea rsi,[rbp-96]
    mov ecx,FW*4
    call SDL_UpdateTexture_abi
    test eax,eax
    js .df_label
    mov rdi,[rip+renderer]
    mov rsi,[rip+fluid_texture]
    lea rdx,[rbp-96]
    mov rcx,rdx
    call SDL_RenderCopy_abi
.df_label:
    mov ecx,[r13+LV]
    mov edi,1
    shl edi,cl
    call number
    mov rdx,rax
    cvtss2si edi,[r13+X]
    cvtss2si esi,[r13+Y]
    sub esi,16
    mov ecx,2
    mov r8d,0x4a294a
    call center_text
    add rsp,88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    END
/* Deterministic tests: directional impulse, level sizing, no rest shape,
 * pressure separation, viscosity, bounded positions under repeated shots. */
FN test_physics
    push r12
    push r13
    call reset_game
    mov edi,-120
    mov esi,-80
    call shot_vector
    call drop
    cmp dword ptr [rip+pcount],0
    je .ft1
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fzero]
    jae .ft1
    movss xmm0,[rip+particles+VY]
    comiss xmm0,[rip+fzero]
    jae .ft1
    call reset_game
    mov edi,150
    mov esi,0
    call shot_vector
    call drop
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fone]
    jbe .ft1
    movss xmm0,[rip+particles+VY]
    comiss xmm0,[rip+fzero]
    jne .ft1
    mov edi,0
    mov esi,-150
    call shot_vector
    movss xmm0,[rip+launch_vy]
    comiss xmm0,[rip+fzero]
    jae .ft1
    movss xmm0,[rip+launch_vx]
    comiss xmm0,[rip+fzero]
    jne .ft1
    mov edi,-150
    xor esi,esi
    call shot_vector
    movss xmm0,[rip+launch_vx]
    comiss xmm0,[rip+fzero]
    jae .ft1
    mov edi,0
    mov esi,150
    call shot_vector
    movss xmm0,[rip+launch_vy]
    comiss xmm0,[rip+fone]
    jbe .ft1
    /* Same-value drops merge and adopt the level size curve. */
    call reset_game
    call drop
    mov r12d,[rip+pcount]
    mov dword ptr [rip+cooldown],0
    mov dword ptr [rip+queue+4],1
    call drop
    mov r13d,[rip+pcount]
    lea eax,[r12+r12]
    cmp eax,r13d
    jne .ft2
    call physics
    mov r13d,[rip+level_particles+8]
    cmp [rip+pcount],r13d
    jne .ft2
    call physics
    cmp [rip+pcount],r13d
    jne .ft2
    cmp dword ptr [rip+score],4
    jne .ft2
    cmp dword ptr [rip+highest],2
    jne .ft2
    /* Same fluid particles do not share a rest shape or a center velocity. */
    call reset_game
    mov dword ptr [rip+pcount],2
    mov dword ptr [rip+bodies+LV],1
    mov dword ptr [rip+particles+X],0x43480000
    mov dword ptr [rip+particles+Y],0x43fa0000
    mov dword ptr [rip+particles+PS+X],0x434f0000
    mov dword ptr [rip+particles+PS+Y],0x43fa0000
    mov dword ptr [rip+particles+VX],0x40800000
    mov dword ptr [rip+particles+PS+VX],0xc0800000
    mov dword ptr [rip+particles+PG],0
    mov dword ptr [rip+particles+PS+PG],0
    call grid_build
    call connectivity_init
    mov edi,1
    call particle_pairs
    movss xmm0,[rip+particles+VX]
    comiss xmm0,[rip+fone]
    jbe .ft3
    mov eax,0x40800000
    movd xmm1,eax
    comiss xmm0,xmm1
    jae .ft3
    /* Mixed levels remain separate on contact. */
    call reset_game
    call drop
    mov dword ptr [rip+cooldown],0
    mov dword ptr [rip+queue+4],2
    call drop
    mov r13d,[rip+pcount]
    call physics
    cmp dword ptr [rip+score],0
    jne .ft4
    cmp [rip+pcount],r13d
    jne .ft4
    /* Repeated gameplay and bounds, with horizontal and upward shots. */
    call reset_game
    mov r12d,1200
.ft_stress:
    cmp dword ptr [rip+over],0
    je .ft_cd
    call reset_game
.ft_cd:
    cmp dword ptr [rip+cooldown],0
    jne .ft_step
    call random32
    and eax,255
    sub eax,128
    mov edi,eax
    mov esi,70
    test r12d,2
    jz .ft_shoot
    neg esi
.ft_shoot:
    call shot_vector
    call drop
.ft_step:
    call physics
    lea rdi,[rip+particles]
    mov ecx,[rip+pcount]
.ft_bounds:
    test ecx,ecx
    jz .ft_frame
    movss xmm0,[rdi+X]
    ucomiss xmm0,[rip+pminx]
    jp .ft5
    jb .ft5
    comiss xmm0,[rip+pmaxx]
    ja .ft5
    movss xmm0,[rdi+Y]
    ucomiss xmm0,[rip+pminy]
    jp .ft5
    jb .ft5
    comiss xmm0,[rip+pmaxy]
    ja .ft5
    add rdi,PS
    dec ecx
    jmp .ft_bounds
.ft_frame:
    dec r12d
    jnz .ft_stress
    call reset_game
    xor eax,eax
    jmp .ft_end
.ft1: mov eax,31; jmp .ft_end
.ft2: mov eax,32; jmp .ft_end
.ft3: mov eax,33; jmp .ft_end
.ft4: mov eax,34; jmp .ft_end
.ft5: mov eax,35
.ft_end:
    pop r13
    pop r12
    END
