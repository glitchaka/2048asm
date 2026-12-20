/* Jelly Merge - x86-64 assembly, GNU assembler Intel syntax. */
.intel_syntax noprefix
#ifdef _WIN32
/* Internal calls use SysV registers. Translate at SDL boundary for Win64. */
.macro SDLWRAP name
\name\()_abi:
    sub rsp,56
    mov [rsp+32],r8
    mov [rsp+40],r9
    mov r9,rcx
    mov r8,rdx
    mov rdx,rsi
    mov rcx,rdi
    call \name
    add rsp,56
    ret
.endm
#else
.macro SDLWRAP name
.set \name\()_abi, \name
.endm
#endif
.text
SDLWRAP SDL_Init
SDLWRAP SDL_CreateWindow
SDLWRAP SDL_CreateRenderer
SDLWRAP SDL_RenderSetLogicalSize
SDLWRAP SDL_SetRenderDrawColor
SDLWRAP SDL_RenderClear
SDLWRAP SDL_RenderPresent
SDLWRAP SDL_RenderDrawLine
SDLWRAP SDL_RenderFillRect
SDLWRAP SDL_PollEvent
SDLWRAP SDL_Delay
SDLWRAP SDL_GetTicks
SDLWRAP SDL_DestroyRenderer
SDLWRAP SDL_DestroyWindow
SDLWRAP SDL_Quit

.equ N,96
.equ SZ,320
.equ X,0
.equ Y,4
.equ VX,8
.equ VY,12
.equ RAD,16
.equ LV,20
.equ M,32
.equ D,32
.equ DV,160
.equ AGE,28
.equ LEFT,44
.equ RIGHT,436
.equ FLOOR,684
.equ W,480
.equ H,760
.macro FN name
\name:
    push rbp
    mov rbp,rsp
.endm
.macro END
    leave
    ret
.endm
.section .rodata
.align 4
fzero: .float 0.0
fhalf: .float 0.5
fone: .float 1.0
fgrav: .float 0.115
fdamp: .float 0.997
fbounce: .float -0.30
ffriction: .float 0.90
fleft: .float 44.0
fright: .float 436.0
ffloor: .float 684.0
fmin: .float 0.0001
fmerge: .float 0.98
fcorrection: .float 0.52
fimpulse: .float 1.12
spring: .float 0.045
neighbor: .float 0.16
node_count: .float 32.0
broad_factor: .float 2.5
area_tolerance: .float 0.001
mesh_neg: .float -0.42
mesh_pos: .float 0.42
merge_wave: .float 0.065
shape_damp: .float 0.91
shape_limit: .float 0.22
shape_low: .float -0.22
pressure: .float 0.18
fspawn: .float 222.0
fmaxv: .float 9.0
fdanger: .float 249.0
fslow: .float 0.22
fdrag: .float 0.012
fnegative: .float -1.0
.align 4
radii: .float 0,17,20,24,28,33,39,45,52,59,65,71,77,83,89,95
colors: .long 0,0xf8c7de,0xfac486,0xe778b5,0xffeacb,0xb66ddd,0xff789e,0xe8a4f4,0xffd877,0x96ddec,0x90d4a0,0x63c6ad,0xff91a1,0x94dafa,0xc1a9f4,0xfaf1ca
qpos: .long 125,240,355
window_name: .asciz "Jelly Merge | x86-64 ASM"
str_title: .asciz "JELLY MERGE"
str_score: .asciz "SCORE"
str_best: .asciz "BEST"
str_next: .asciz "CHOOSE 1 2 3"
str_help: .asciz "CLICK OR SPACE TO DROP"
str_keys: .asciz "ARROWS AIM   R RESTART"
str_over: .asciz "GAME OVER"
str_restart: .asciz "PRESS R TO RESTART"
str_goal: .asciz "GOAL"
str_win: .asciz "256 MERGED!"
str_cont: .asciz "KEEP MERGING"
str_test: .asciz "--self-test"
/* 5x7 font: space, !, then digits, then uppercase A-Z. */
font:
.byte 0,0,0,0,0,0,0
.byte 4,4,4,4,4,0,4
.byte 14,17,19,21,25,17,14
.byte 4,12,4,4,4,4,14
.byte 14,17,1,2,4,8,31
.byte 30,1,1,14,1,1,30
.byte 2,6,10,18,31,2,2
.byte 31,16,16,30,1,1,30
.byte 14,16,16,30,17,17,14
.byte 31,1,2,4,8,8,8
.byte 14,17,17,14,17,17,14
.byte 14,17,17,15,1,1,14
.byte 14,17,17,31,17,17,17
.byte 30,17,17,30,17,17,30
.byte 14,17,16,16,16,17,14
.byte 30,17,17,17,17,17,30
.byte 31,16,16,30,16,16,31
.byte 31,16,16,30,16,16,16
.byte 14,17,16,23,17,17,15
.byte 17,17,17,31,17,17,17
.byte 14,4,4,4,4,4,14
.byte 7,2,2,2,2,18,12
.byte 17,18,20,24,20,18,17
.byte 16,16,16,16,16,16,31
.byte 17,27,21,21,17,17,17
.byte 17,25,21,19,17,17,17
.byte 14,17,17,17,17,17,14
.byte 30,17,17,30,16,16,16
.byte 14,17,17,17,21,18,13
.byte 30,17,17,30,20,18,17
.byte 15,16,16,14,1,1,30
.byte 31,4,4,4,4,4,4
.byte 17,17,17,17,17,17,14
.byte 17,17,17,17,17,10,4
.byte 17,17,17,21,21,21,10
.byte 17,17,10,4,10,17,17
.byte 17,17,10,4,4,4,4
.byte 31,1,2,4,8,16,31
.data
.align 8
rng: .long 0x418be913
best: .long 0
.bss
.align 16
bodies: .zero N*SZ
queue: .zero 12
selected: .zero 4
aim: .zero 4
score: .zero 4
highest: .zero 4
cooldown: .zero 4
over: .zero 4
danger_frames: .zero 4
win_timer: .zero 4
won: .zero 4
running: .zero 4
mouse_down: .zero 4
drag_start: .zero 4
launch_vx: .zero 4
selftest: .zero 4
.align 8
window: .zero 8
renderer: .zero 8
.align 16
event: .zero 64
num_buf: .zero 16
.text
/* xorshift32, returns random uint32 */
random32:
    mov eax,[rip+rng]
    mov edx,eax
    shl edx,13
    xor eax,edx
    mov edx,eax
    shr edx,17
    xor eax,edx
    mov edx,eax
    shl edx,5
    xor eax,edx
    mov [rip+rng],eax
    ret
FN next_level
    call random32
    and eax,15
    mov edx,1
    cmp eax,6
    jb .nl_done
    inc edx
    cmp eax,10
    jb .nl_done
    inc edx
    cmp eax,13
    jb .nl_done
    inc edx
    cmp eax,15
    jb .nl_done
    mov edx,[rip+highest]
    sub edx,2
    cmp edx,4
    jge .nl_cap
    mov edx,4
.nl_cap:
    cmp edx,10
    jle .nl_done
    mov edx,10
.nl_done:
    mov eax,edx
    END
FN reset_game
    lea rdi,[rip+bodies]
    xor eax,eax
    mov ecx,N*SZ/8
    rep stosq
    mov dword ptr [rip+score],0
    mov dword ptr [rip+highest],1
    mov dword ptr [rip+cooldown],0
    mov dword ptr [rip+over],0
    mov dword ptr [rip+danger_frames],0
    mov dword ptr [rip+won],0
    mov dword ptr [rip+win_timer],0
    mov dword ptr [rip+mouse_down],0
    mov dword ptr [rip+launch_vx],0
    mov dword ptr [rip+selected],1
    mov dword ptr [rip+aim],240
    mov dword ptr [rip+queue],1
    mov dword ptr [rip+queue+4],1
    mov dword ptr [rip+queue+8],2
    END
/* spawn selected jelly, replace queue slot. */
FN drop
    sub rsp,16
    cmp dword ptr [rip+over],0
    jne .drop_end
    cmp dword ptr [rip+cooldown],0
    jne .drop_end
    lea rax,[rip+bodies]
    mov ecx,N
.drop_find:
    cmp dword ptr [rax+LV],0
    je .drop_found
    add rax,SZ
    loop .drop_find
    mov dword ptr [rip+over],1
    jmp .drop_end
.drop_found:
    mov [rbp-8],rax
    mov ecx,[rip+selected]
    lea rdx,[rip+queue]
    mov edx,[rdx+rcx*4]
    mov [rax+LV],edx
    lea rcx,[rip+radii]
    movss xmm0,[rcx+rdx*4]
    movss [rax+RAD],xmm0
    cvtsi2ss xmm1,dword ptr [rip+aim]
    movss xmm2,[rip+fleft]
    addss xmm2,xmm0
    maxss xmm1,xmm2
    movss xmm2,[rip+fright]
    subss xmm2,xmm0
    minss xmm1,xmm2
    movss [rax+X],xmm1
    movss xmm1,[rip+fspawn]
    movss [rax+Y],xmm1
    movss xmm1,[rip+launch_vx]
    movss [rax+VX],xmm1
    mov dword ptr [rax+VY],0
    mov rdi,rax
    call mesh_reset
    mov dword ptr [rax+AGE],0
    mov dword ptr [rip+launch_vx],0
    call next_level
    mov ecx,[rip+selected]
    lea rdx,[rip+queue]
    mov [rdx+rcx*4],eax
    mov dword ptr [rip+cooldown],17
.drop_end:
    END
/* Four substeps: translational dynamics and 32-node elastic ring. */
FN physics
    push r12
    push r13
    push r14
    push r15
    cmp dword ptr [rip+over],0
    jne .ph_end
    cmp dword ptr [rip+cooldown],0
    je .ph_nocd
    dec dword ptr [rip+cooldown]
.ph_nocd:
    cmp dword ptr [rip+win_timer],0
    je .ph_nowin
    dec dword ptr [rip+win_timer]
.ph_nowin:
    mov r15d,4
.ph_step:
    lea r12,[rip+bodies]
    mov r14d,N
.ph_integrate:
    cmp dword ptr [r12+LV],0
    je .ph_int_next
    movss xmm0,[r12+VX]
    mulss xmm0,[rip+fdamp]
    movss [r12+VX],xmm0
    addss xmm0,[r12+X]
    movss [r12+X],xmm0
    movss xmm0,[r12+VY]
    addss xmm0,[rip+fgrav]
    minss xmm0,[rip+fmaxv]
    movss [r12+VY],xmm0
    addss xmm0,[r12+Y]
    movss [r12+Y],xmm0
    mov rdi,r12
    call elastic_step
    inc dword ptr [r12+AGE]
    /* left wall */
    mov rdi,r12
    call support_left
    addss xmm0,[rip+fleft]
    comiss xmm0,[r12+X]
    jbe .ph_right
    movaps xmm3,xmm0
    subss xmm3,[r12+X]
    movss [r12+X],xmm0
    movss xmm0,[rip+fnegative]
    xorps xmm1,xmm1
    call elastic_contact
    movss xmm1,[r12+VX]
    comiss xmm1,[rip+fzero]
    jae .ph_right
    mulss xmm1,[rip+fbounce]
    movss [r12+VX],xmm1
.ph_right:
    mov rdi,r12
    call support_x
    movss xmm2,[rip+fright]
    subss xmm2,xmm0
    movaps xmm0,xmm2
    comiss xmm0,[r12+X]
    jae .ph_floor
    movss xmm3,[r12+X]
    subss xmm3,xmm0
    movss [r12+X],xmm0
    movss xmm0,[rip+fone]
    xorps xmm1,xmm1
    call elastic_contact
    movss xmm1,[r12+VX]
    comiss xmm1,[rip+fzero]
    jbe .ph_floor
    mulss xmm1,[rip+fbounce]
    movss [r12+VX],xmm1
.ph_floor:
    mov rdi,r12
    call support_y
    movss xmm2,[rip+ffloor]
    subss xmm2,xmm0
    movaps xmm0,xmm2
    comiss xmm0,[r12+Y]
    jae .ph_int_next
    movss xmm3,[r12+Y]
    subss xmm3,xmm0
    movss [r12+Y],xmm0
    xorps xmm0,xmm0
    movss xmm1,[rip+fone]
    call elastic_contact
    movss xmm1,[r12+VY]
    comiss xmm1,[rip+fzero]
    jbe .ph_int_next
    mulss xmm1,[rip+fbounce]
    movss [r12+VY],xmm1
    movss xmm1,[r12+VX]
    mulss xmm1,[rip+ffriction]
    movss [r12+VX],xmm1
.ph_int_next:
    add r12,SZ
    dec r14d
    jnz .ph_integrate
    /* all unique pairs */
    lea r12,[rip+bodies]
    mov r14d,N-1
.ph_outer:
    cmp dword ptr [r12+LV],0
    je .ph_outer_next
    lea r13,[r12+SZ]
    mov r11d,r14d
.ph_inner:
    cmp dword ptr [r13+LV],0
    je .ph_pair_next
    movss xmm0,[r13+X]
    subss xmm0,[r12+X]
    movss xmm1,[r13+Y]
    subss xmm1,[r12+Y]
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    /* Conservative broad phase: bounded affine deformation. */
    movss xmm3,[r12+RAD]
    addss xmm3,[r13+RAD]
    mulss xmm3,[rip+broad_factor]
    mulss xmm3,xmm3
    comiss xmm2,xmm3
    ja .ph_pair_next
    comiss xmm2,[rip+fmin]
    ja .ph_pair_normal
    movss xmm0,[rip+fone]
    xorps xmm1,xmm1
    xorps xmm2,xmm2
    jmp .ph_pair_support
.ph_pair_normal:
    sqrtss xmm2,xmm2
    divss xmm0,xmm2
    divss xmm1,xmm2
.ph_pair_support:
    mov rdi,r12
    call shape_support
    movaps xmm4,xmm3
    mulss xmm0,[rip+fnegative]
    mulss xmm1,[rip+fnegative]
    mov rdi,r13
    call shape_support
    mulss xmm0,[rip+fnegative]
    mulss xmm1,[rip+fnegative]
    addss xmm3,xmm4
    comiss xmm2,xmm3
    ja .ph_pair_next
    mov eax,[r12+LV]
    cmp eax,[r13+LV]
    jne .ph_separate
    cmp eax,15
    jae .ph_separate
    /* Merge into first body and recycle second. */
    inc eax
    mov [r12+LV],eax
    mov dword ptr [r13+LV],0
    lea rdx,[rip+radii]
    movss xmm4,[rdx+rax*4]
    movss [r12+RAD],xmm4
    movss xmm4,[r12+X]
    addss xmm4,[r13+X]
    mulss xmm4,[rip+fhalf]
    movss [r12+X],xmm4
    movss xmm4,[r12+Y]
    addss xmm4,[r13+Y]
    mulss xmm4,[rip+fhalf]
    movss [r12+Y],xmm4
    movss xmm4,[r12+VX]
    addss xmm4,[r13+VX]
    mulss xmm4,[rip+fhalf]
    movss [r12+VX],xmm4
    movss xmm4,[r12+VY]
    addss xmm4,[r13+VY]
    mulss xmm4,[rip+fhalf]
    movss [r12+VY],xmm4
    mov rdi,r12
    call mesh_reset
    call mesh_merge_wave
    mov dword ptr [r12+AGE],0
    cmp eax,[rip+highest]
    jbe .ph_score
    mov [rip+highest],eax
.ph_score:
    mov ecx,eax
    mov edx,1
    shl edx,cl
    add [rip+score],edx
    mov edx,[rip+score]
    cmp edx,[rip+best]
    jbe .ph_checkwin
    mov [rip+best],edx
.ph_checkwin:
    cmp eax,8
    jne .ph_pair_next
    cmp dword ptr [rip+won],0
    jne .ph_pair_next
    mov dword ptr [rip+won],1
    mov dword ptr [rip+win_timer],180
    jmp .ph_pair_next
.ph_separate:
    /* The same shape used for drawing defines the contact extent. */
    subss xmm3,xmm2
    mov rdi,r12
    call elastic_contact
    mulss xmm0,[rip+fnegative]
    mulss xmm1,[rip+fnegative]
    mov rdi,r13
    call elastic_contact
    mulss xmm0,[rip+fnegative]
    mulss xmm1,[rip+fnegative]
    mulss xmm3,[rip+fcorrection]
    movaps xmm4,xmm0
    mulss xmm4,xmm3
    movaps xmm5,xmm1
    mulss xmm5,xmm3
    movss xmm2,[r12+X]
    subss xmm2,xmm4
    movss [r12+X],xmm2
    movss xmm2,[r13+X]
    addss xmm2,xmm4
    movss [r13+X],xmm2
    movss xmm2,[r12+Y]
    subss xmm2,xmm5
    movss [r12+Y],xmm2
    movss xmm2,[r13+Y]
    addss xmm2,xmm5
    movss [r13+Y],xmm2
    /* relative velocity projected onto normal */
    movss xmm2,[r13+VX]
    subss xmm2,[r12+VX]
    mulss xmm2,xmm0
    movss xmm3,[r13+VY]
    subss xmm3,[r12+VY]
    mulss xmm3,xmm1
    addss xmm2,xmm3
    comiss xmm2,[rip+fzero]
    jae .ph_pair_next
    mulss xmm2,[rip+fnegative]
    mulss xmm2,[rip+fimpulse]
    mulss xmm2,[rip+fhalf]
    mulss xmm0,xmm2
    mulss xmm1,xmm2
    movss xmm3,[r12+VX]
    subss xmm3,xmm0
    movss [r12+VX],xmm3
    movss xmm3,[r13+VX]
    addss xmm3,xmm0
    movss [r13+VX],xmm3
    movss xmm3,[r12+VY]
    subss xmm3,xmm1
    movss [r12+VY],xmm3
    movss xmm3,[r13+VY]
    addss xmm3,xmm1
    movss [r13+VY],xmm3
.ph_pair_next:
    add r13,SZ
    dec r11d
    jnz .ph_inner
.ph_outer_next:
    add r12,SZ
    dec r14d
    jnz .ph_outer
    /* Post-solve clamp: contacts can push a body outside a wall. */
    lea r12,[rip+bodies]
    mov r14d,N
.ph_clamp:
    cmp dword ptr [r12+LV],0
    je .ph_clamp_next
    mov rdi,r12
    call support_left
    movss xmm1,[rip+fleft]
    addss xmm1,xmm0
    maxss xmm1,[r12+X]
    call support_x
    movss xmm2,[rip+fright]
    subss xmm2,xmm0
    minss xmm1,xmm2
    movss [r12+X],xmm1
    call support_y
    movss xmm1,[rip+ffloor]
    subss xmm1,xmm0
    minss xmm1,[r12+Y]
    movss [r12+Y],xmm1
.ph_clamp_next:
    add r12,SZ
    dec r14d
    jnz .ph_clamp
    dec r15d
    jnz .ph_step
    /* Overfill must persist 100 frames, excluding freshly dropped pieces. */
    lea r12,[rip+bodies]
    mov r14d,N
.ph_danger:
    cmp dword ptr [r12+LV],0
    je .ph_danger_next
    cmp dword ptr [r12+AGE],150
    jb .ph_danger_next
    mov rdi,r12
    call support_top
    movss xmm1,[r12+Y]
    subss xmm1,xmm0
    comiss xmm1,[rip+fdanger]
    jae .ph_danger_next
    inc dword ptr [rip+danger_frames]
    cmp dword ptr [rip+danger_frames],100
    jb .ph_end
    mov dword ptr [rip+over],1
    jmp .ph_end
.ph_danger_next:
    add r12,SZ
    dec r14d
    jnz .ph_danger
    mov dword ptr [rip+danger_frames],0
.ph_end:
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* Drawing helpers: all coordinates in the 480x760 logical canvas. */
FN color
    mov ecx,edi
    and ecx,255
    mov edx,edi
    shr edx,8
    and edx,255
    mov esi,edi
    shr esi,16
    and esi,255
    mov r8d,255
    mov rdi,[rip+renderer]
    call SDL_SetRenderDrawColor_abi
    END
FN line
    mov r8d,ecx
    mov ecx,edx
    mov edx,esi
    mov esi,edi
    mov rdi,[rip+renderer]
    call SDL_RenderDrawLine_abi
    END
FN rect
    sub rsp,16
    mov [rbp-16],edi
    mov [rbp-12],esi
    mov [rbp-8],edx
    mov [rbp-4],ecx
    lea rsi,[rbp-16]
    mov rdi,[rip+renderer]
    call SDL_RenderFillRect_abi
    END
/* ellipse(x,y,rx,ry,rgb): rasterized in assembly using horizontal spans. */
FN ellipse
    sub rsp,32
    mov [rbp-4],edi
    mov [rbp-8],esi
    mov [rbp-12],edx
    mov [rbp-16],ecx
    test edx,edx
    jle .el_done
    test ecx,ecx
    jle .el_done
    mov edi,r8d
    call color
    mov eax,[rbp-16]
    neg eax
    mov [rbp-20],eax
.el_loop:
    cvtsi2ss xmm0,dword ptr [rbp-20]
    cvtsi2ss xmm1,dword ptr [rbp-16]
    divss xmm0,xmm1
    mulss xmm0,xmm0
    movss xmm1,[rip+fone]
    subss xmm1,xmm0
    maxss xmm1,[rip+fzero]
    sqrtss xmm1,xmm1
    cvtsi2ss xmm0,dword ptr [rbp-12]
    mulss xmm1,xmm0
    cvtss2si eax,xmm1
    mov edi,[rbp-4]
    mov edx,edi
    sub edi,eax
    add edx,eax
    mov esi,[rbp-8]
    add esi,[rbp-20]
    mov ecx,esi
    call line
    inc dword ptr [rbp-20]
    mov eax,[rbp-20]
    cmp eax,[rbp-16]
    jle .el_loop
.el_done:
    END
/* text(x,y,cstr,scale,rgb): x is left edge. */
FN text
    push r12
    push r13
    push r14
    push r15
    sub rsp,32
    mov r12d,edi
    mov r13d,esi
    mov r14,rdx
    mov r15d,ecx
    mov edi,r8d
    call color
.tx_char:
    movzx eax,byte ptr [r14]
    test eax,eax
    jz .tx_done
    xor edx,edx
    cmp eax,33
    je .tx_bang
    cmp eax,48
    jb .tx_index
    cmp eax,57
    jbe .tx_digit
    cmp eax,65
    jb .tx_index
    cmp eax,90
    ja .tx_index
    lea edx,[rax-53]
    jmp .tx_index
.tx_bang:
    mov edx,1
    jmp .tx_index
.tx_digit:
    lea edx,[rax-46]
.tx_index:
    imul edx,7
    lea rax,[rip+font]
    add rax,rdx
    mov [rbp-40],rax
    mov dword ptr [rbp-44],0
.tx_row:
    mov rax,[rbp-40]
    mov ecx,[rbp-44]
    movzx eax,byte ptr [rax+rcx]
    mov [rbp-48],eax
    mov dword ptr [rbp-52],0
.tx_col:
    mov ecx,4
    sub ecx,[rbp-52]
    bt dword ptr [rbp-48],ecx
    jnc .tx_skip
    mov edi,[rbp-52]
    imul edi,r15d
    add edi,r12d
    mov esi,[rbp-44]
    imul esi,r15d
    add esi,r13d
    mov edx,r15d
    mov ecx,r15d
    call rect
.tx_skip:
    inc dword ptr [rbp-52]
    cmp dword ptr [rbp-52],5
    jl .tx_col
    inc dword ptr [rbp-44]
    cmp dword ptr [rbp-44],7
    jl .tx_row
    lea eax,[r15+r15*2]
    lea r12d,[r12+rax*2]
    inc r14
    jmp .tx_char
.tx_done:
    add rsp,32
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* centered text, same arguments as text. */
center_text:
    xor eax,eax
.ct_len:
    cmp byte ptr [rdx+rax],0
    je .ct_center
    inc eax
    jmp .ct_len
.ct_center:
    imul eax,6
    dec eax
    imul eax,ecx
    sar eax,1
    sub edi,eax
    jmp text
/* uint32 -> ASCII, returned pointer in rax. */
number:
    lea r8,[rip+num_buf+15]
    mov byte ptr [r8],0
    mov eax,edi
    mov ecx,10
.nb_loop:
    xor edx,edx
    div ecx
    add dl,48
    dec r8
    mov [r8],dl
    test eax,eax
    jnz .nb_loop
    mov rax,r8
    ret
/* jelly(x,y,rx,ry,level). Original assets not required. */
FN jelly
    sub rsp,32
    mov [rbp-4],edi
    mov [rbp-8],esi
    mov [rbp-12],edx
    mov [rbp-16],ecx
    mov [rbp-20],r8d
    lea rax,[rip+colors]
    mov eax,[rax+r8*4]
    mov [rbp-24],eax
    mov r8d,[rbp-24]
    call ellipse
    mov ecx,[rbp-20]
    mov edi,1
    shl edi,cl
    call number
    mov rdx,rax
    mov edi,[rbp-4]
    mov esi,[rbp-8]
    mov ecx,2
    cmp dword ptr [rbp-12],22
    jae .je_scale
    mov ecx,1
.je_scale:
    lea eax,[rcx+rcx*2]
    sub esi,eax
    mov r8d,0x4a294a
    call center_text
    END
.macro LABEL x,y,s,scale,c
    mov edi,\x
    mov esi,\y
    lea rdx,[rip+\s]
    mov ecx,\scale
    mov r8d,\c
    call center_text
.endm
.macro LINE x1,y1,x2,y2
    mov edi,\x1
    mov esi,\y1
    mov edx,\x2
    mov ecx,\y2
    call line
.endm
.macro RECT x,y,w,h
    mov edi,\x
    mov esi,\y
    mov edx,\w
    mov ecx,\h
    call rect
.endm
FN render
    push r12
    push r13
    push r14
    push r15
    mov edi,0x1b0e1d
    call color
    mov rdi,[rip+renderer]
    call SDL_RenderClear_abi
    LABEL 240,22,str_title,2,0xe8a4c8
    LABEL 90,65,str_score,2,0xc48eaf
    LABEL 240,65,str_goal,2,0xc48eaf
    LABEL 390,65,str_best,2,0xc48eaf
    mov edi,[rip+score]
    call number
    mov rdx,rax
    mov edi,90
    mov esi,87
    mov ecx,3
    mov r8d,0xffe5ee
    call center_text
    mov ecx,[rip+highest]
    cmp ecx,8
    jae .re_goal_high
    mov ecx,8
    jmp .re_goal_value
.re_goal_high:
    cmp ecx,15
    jae .re_goal_value
    inc ecx
.re_goal_value:
    mov edi,1
    shl edi,cl
    call number
    mov rdx,rax
    mov edi,240
    mov esi,87
    mov ecx,3
    mov r8d,0xffd877
    call center_text
    mov edi,[rip+best]
    call number
    mov rdx,rax
    mov edi,390
    mov esi,87
    mov ecx,3
    mov r8d,0xffe5ee
    call center_text
    /* jar interior and outline */
    mov edi,0x1b0e1d
    call color
    RECT 45,181,391,503
    RECT 76,151,329,31
    mov r12d,0
.re_border:
    mov edi,0xb96c92
    call color
    mov edi,75
    mov esi,145
    add esi,r12d
    mov edx,405
    mov ecx,esi
    call line
    mov edi,75
    mov esi,145
    add edi,r12d
    mov edx,edi
    mov ecx,156
    call line
    mov edi,405
    sub edi,r12d
    mov esi,145
    mov edx,edi
    mov ecx,156
    call line
    mov edi,75
    add edi,r12d
    mov esi,156
    mov edx,44
    add edx,r12d
    mov ecx,188
    call line
    mov edi,405
    sub edi,r12d
    mov esi,156
    mov edx,436
    sub edx,r12d
    mov ecx,188
    call line
    mov edi,44
    add edi,r12d
    mov esi,188
    mov edx,edi
    mov ecx,669
    call line
    mov edi,436
    sub edi,r12d
    mov esi,188
    mov edx,edi
    mov ecx,669
    call line
    mov edi,44
    add edi,r12d
    mov esi,669
    mov edx,59
    mov ecx,684
    sub ecx,r12d
    call line
    mov edi,436
    sub edi,r12d
    mov esi,669
    mov edx,421
    mov ecx,684
    sub ecx,r12d
    call line
    mov edi,59
    mov esi,684
    sub esi,r12d
    mov edx,421
    mov ecx,esi
    call line
    inc r12d
    cmp r12d,3
    jl .re_border
    /* danger line and aim guide */
    mov edi,0x624052
    cmp dword ptr [rip+danger_frames],0
    je .re_dcolor
    mov edi,0xff789e
.re_dcolor:
    call color
    mov r12d,55
.re_dash:
    mov edi,r12d
    mov esi,249
    lea edx,[r12+8]
    mov ecx,249
    call line
    add r12d,16
    cmp r12d,425
    jl .re_dash
    cmp dword ptr [rip+over],0
    jne .re_queue
    cmp dword ptr [rip+mouse_down],0
    je .re_queue
    mov edi,0xa36b8d
    call color
    mov r12d,267
.re_aim:
    mov edi,[rip+aim]
    mov esi,r12d
    mov edx,edi
    lea ecx,[r12+5]
    call line
    add r12d,15
    cmp r12d,670
    jl .re_aim
.re_queue:
    mov r12d,0
.re_qloop:
    lea rax,[rip+qpos]
    mov r13d,[rax+r12*4]
    cmp r12d,[rip+selected]
    jne .re_nosel
    mov edi,0xa45f86
    call color
    lea edi,[r13-46]
    mov esi,169
    mov edx,92
    mov ecx,4
    call rect
    lea edi,[r13-46]
    mov esi,207
    mov edx,92
    mov ecx,3
    call rect
.re_nosel:
    lea rax,[rip+queue]
    mov r8d,[rax+r12*4]
    mov edi,r13d
    mov esi,189
    lea rax,[rip+radii]
    cvtss2si edx,[rax+r8*4]
    cmp edx,47
    jle .re_qsize
    mov edx,47
.re_qsize:
    mov ecx,edx
    sar ecx,1
    add ecx,5
    call jelly
    inc r12d
    cmp r12d,3
    jl .re_qloop
    /* bodies */
    lea r12,[rip+bodies]
    mov r13d,N
.re_body:
    mov r8d,[r12+LV]
    test r8d,r8d
    jz .re_body_next
    mov rdi,r12
    call draw_elastic
.re_body_next:
    add r12,SZ
    dec r13d
    jnz .re_body
    LABEL 240,704,str_help,2,0xc68eac
    LABEL 240,728,str_keys,2,0x956b88
    cmp dword ptr [rip+over],0
    je .re_win
    mov edi,0x160d1a
    call color
    RECT 70,355,340,112
    mov edi,0xf4a0c8
    call color
    RECT 70,355,340,3
    RECT 70,464,340,3
    LABEL 240,374,str_over,3,0xffa4c6
    LABEL 240,423,str_restart,2,0xffe5ee
    jmp .re_present
.re_win:
    cmp dword ptr [rip+win_timer],0
    je .re_present
    mov edi,0x4b2854
    call color
    RECT 83,290,314,68
    LABEL 240,301,str_win,3,0xffdf88
    LABEL 240,335,str_cont,2,0xffe5ee
.re_present:
    mov rdi,[rip+renderer]
    call SDL_RenderPresent_abi
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* aim clamping based on selected queue jelly. */
set_aim:
    mov ecx,[rip+selected]
    lea rdx,[rip+queue]
    mov ecx,[rdx+rcx*4]
    lea rdx,[rip+radii]
    cvtss2si ecx,[rdx+rcx*4]
    lea eax,[rcx+LEFT]
    cmp edi,eax
    cmovl edi,eax
    mov eax,RIGHT
    sub eax,ecx
    cmp edi,eax
    cmovg edi,eax
    mov [rip+aim],edi
    ret
/* choose queue by x coordinate */
select_mouse:
    xor eax,eax
    cmp edi,182
    jl .sm_done
    inc eax
    cmp edi,298
    jl .sm_done
    inc eax
.sm_done:
    mov [rip+selected],eax
    ret
FN input
    lea rdi,[rip+event]
    call SDL_PollEvent_abi
    test eax,eax
    jz .in_done
.in_dispatch:
    mov eax,[rip+event]
    cmp eax,0x100
    je .in_quit
    cmp eax,0x300
    je .in_key
    cmp eax,0x400
    je .in_motion
    cmp eax,0x401
    je .in_down
    cmp eax,0x402
    je .in_up
    jmp input_again
.in_key:
    mov eax,[rip+event+20]
    cmp eax,27
    je .in_quit
    cmp eax,114
    je .in_reset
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
    mov edi,[rip+aim]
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
    mov edi,[rip+event+20]
    call set_aim
    jmp input_again
.in_down:
    cmp byte ptr [rip+event+16],1
    jne input_again
    cmp dword ptr [rip+over],0
    jne .in_reset
    mov eax,[rip+event+24]
    cmp eax,158
    jl input_again
    cmp eax,684
    jg input_again
    mov dword ptr [rip+mouse_down],1
    mov edi,[rip+event+20]
    mov [rip+drag_start],edi
    cmp eax,213
    jg .in_setaim
    call select_mouse
    mov dword ptr [rip+mouse_down],2
.in_setaim:
    mov edi,[rip+event+20]
    call set_aim
    jmp input_again
.in_up:
    cmp byte ptr [rip+event+16],1
    jne input_again
    mov eax,[rip+mouse_down]
    mov dword ptr [rip+mouse_down],0
    test eax,eax
    jz input_again
    cmp dword ptr [rip+event+24],213
    jle input_again
    mov edi,[rip+event+20]
    call set_aim
    /* small horizontal impulse from a swipe */
    mov eax,[rip+event+20]
    sub eax,[rip+drag_start]
    cmp eax,180
    jle .in_vmin
    mov eax,180
.in_vmin:
    cmp eax,-180
    jge .in_vset
    mov eax,-180
.in_vset:
    cvtsi2ss xmm0,eax
    mulss xmm0,[rip+fdrag]
    movss [rip+launch_vx],xmm0
.in_drop:
    call drop
    mov dword ptr [rip+launch_vx],0
    jmp input_again
.in_reset:
    call reset_game
    jmp input_again
.in_quit:
    mov dword ptr [rip+running],0
    jmp .in_done
input_again:
    lea rdi,[rip+event]
    call SDL_PollEvent_abi
    test eax,eax
    jz .in_done
    /* reuse event dispatch without allocating another frame */
    jmp .in_dispatch
.in_done:
    END
/* Deterministic regression checks. Return 0 or a numbered failure. */
FN test_physics
    call reset_game
    call drop
    cmp dword ptr [rip+bodies+LV],1
    jne .t1
    call drop
    cmp dword ptr [rip+bodies+SZ+LV],0
    jne .t1
    /* Gravity and floor clamp. */
    mov dword ptr [rip+bodies+Y],0x44280000 /* 672 */
    mov dword ptr [rip+bodies+VY],0x41000000 /* 8 */
    call physics
    lea rdi,[rip+bodies]
    call support_y
    movss xmm1,[rip+ffloor]
    subss xmm1,xmm0
    comiss xmm1,[rip+bodies+Y]
    jb .t2
    movss xmm0,[rip+bodies+D+8*4]
    comiss xmm0,[rip+fzero]
    jae .t7
    /* Area projection is checked independently of rendering. */
    call mesh_area_error
    comiss xmm0,[rip+area_tolerance]
    ja .t9
    call support_x
    comiss xmm0,[rip+bodies+RAD]
    jbe .t7
    call support_y
    comiss xmm0,[rip+bodies+RAD]
    jae .t7
    /* Elastic recovery in the absence of contact. */
    mov ecx,250
.t_recover:
    call elastic_step
    loop .t_recover
    movss xmm0,[rip+bodies+D+8*4]
    mulss xmm0,xmm0
    comiss xmm0,[rip+fmin]
    ja .t8
    /* Two 2s become one 4. */
    call reset_game
    lea rax,[rip+bodies]
    mov dword ptr [rax+X],0x43480000 /* 200 */
    mov dword ptr [rax+Y],0x43fa0000 /* 500 */
    mov dword ptr [rax+RAD],0x41880000 /* 17 */
    mov dword ptr [rax+LV],1
    mov dword ptr [rax+SZ+X],0x435c0000 /* 220 */
    mov dword ptr [rax+SZ+Y],0x43fa0000
    mov dword ptr [rax+SZ+RAD],0x41880000
    mov dword ptr [rax+SZ+LV],1
    call physics
    cmp dword ptr [rip+bodies+LV],2
    jne .t3
    cmp dword ptr [rip+bodies+SZ+LV],0
    jne .t3
    cmp dword ptr [rip+score],4
    jne .t3
    /* Chain into 8. */
    lea rax,[rip+bodies]
    mov edx,[rax+X]
    mov [rax+SZ+X],edx
    mov edx,[rax+Y]
    mov [rax+SZ+Y],edx
    mov dword ptr [rax+SZ+RAD],0x41a00000 /* 20 */
    mov dword ptr [rax+SZ+LV],2
    lea rdi,[rax+SZ]
    call mesh_reset
    call physics
    cmp dword ptr [rip+bodies+LV],3
    jne .t4
    cmp dword ptr [rip+score],12
    jne .t4
    /* 128 + 128 triggers the 256 milestone. */
    call reset_game
    lea rax,[rip+bodies]
    mov dword ptr [rax+X],0x43480000
    mov dword ptr [rax+Y],0x43fa0000
    mov dword ptr [rax+RAD],0x42340000 /* 45 */
    mov dword ptr [rax+LV],7
    mov dword ptr [rax+SZ+X],0x435c0000
    mov dword ptr [rax+SZ+Y],0x43fa0000
    mov dword ptr [rax+SZ+RAD],0x42340000
    mov dword ptr [rax+SZ+LV],7
    call physics
    cmp dword ptr [rip+won],1
    jne .t5
    cmp dword ptr [rip+score],256
    jne .t5
    cmp dword ptr [rip+highest],8
    jne .t5
    /* Different values separate instead of merging. */
    call reset_game
    lea rax,[rip+bodies]
    mov dword ptr [rax+X],0x43480000
    mov dword ptr [rax+Y],0x43fa0000
    mov dword ptr [rax+RAD],0x41880000
    mov dword ptr [rax+LV],1
    mov dword ptr [rax+SZ+X],0x43480000
    mov dword ptr [rax+SZ+Y],0x43fa0000
    mov dword ptr [rax+SZ+RAD],0x41a00000
    mov dword ptr [rax+SZ+LV],2
    call physics
    cmp dword ptr [rip+bodies+LV],1
    jne .t6
    cmp dword ptr [rip+bodies+SZ+LV],2
    jne .t6
    movss xmm0,[rip+bodies+SZ+X]
    subss xmm0,[rip+bodies+X]
    comiss xmm0,[rip+fzero]
    jbe .t6
    /* A deformed mesh can collide before its original rest circles do. */
    call reset_game
    lea rax,[rip+bodies]
    mov dword ptr [rax+X],0x43480000 /* 200 */
    mov dword ptr [rax+Y],0x43fa0000
    mov dword ptr [rax+RAD],0x41880000
    mov dword ptr [rax+LV],1
    mov dword ptr [rax+D],0x3ed70a3d /* +.42, toward other body */
    mov dword ptr [rax+D+4],0x3ed70a3d
    mov dword ptr [rax+D+31*4],0x3ed70a3d
    mov dword ptr [rax+SZ+X],0x436d0000 /* 237 */
    mov dword ptr [rax+SZ+Y],0x43fa0000
    mov dword ptr [rax+SZ+RAD],0x41880000
    mov dword ptr [rax+SZ+LV],1
    call physics
    cmp dword ptr [rip+bodies+LV],2
    jne .t10
    /* Repeated deterministic drops, bounded finite geometry and area. */
    call reset_game
    push r12
    push r13
    push r14
    push r15
    mov r15d,1200
.t_stress:
    cmp dword ptr [rip+over],0
    je .t_stress_drop
    call reset_game
.t_stress_drop:
    cmp dword ptr [rip+cooldown],0
    jne .t_stress_step
    call random32
    xor edx,edx
    mov ecx,340
    div ecx
    lea edi,[rdx+70]
    call set_aim
    call drop
.t_stress_step:
    call physics
    lea r12,[rip+bodies]
    mov r13d,N
.t_stress_body:
    cmp dword ptr [r12+LV],0
    je .t_stress_next
    mov rdi,r12
    call mesh_area_error
    ucomiss xmm0,[rip+area_tolerance]
    jp .t_stress_fail
    ja .t_stress_fail
    call support_y
    addss xmm0,[r12+Y]
    subss xmm0,[rip+ffloor]
    ucomiss xmm0,[rip+area_tolerance]
    jp .t_stress_fail
    ja .t_stress_fail
.t_stress_next:
    add r12,SZ
    dec r13d
    jnz .t_stress_body
    dec r15d
    jnz .t_stress
    xor eax,eax
    jmp .t_stress_end
.t_stress_fail:
    mov eax,21
.t_stress_end:
    pop r15
    pop r14
    pop r13
    pop r12
    test eax,eax
    jnz .tend
    call reset_game
    mov dword ptr [rip+best],0
    xor eax,eax
    jmp .tend
.t1: mov eax,11; jmp .tend
.t2: mov eax,12; jmp .tend
.t3: mov eax,13; jmp .tend
.t4: mov eax,14; jmp .tend
.t5: mov eax,15; jmp .tend
.t6: mov eax,16; jmp .tend
.t7: mov eax,17; jmp .tend
.t8: mov eax,18; jmp .tend
.t9: mov eax,19; jmp .tend
.t10: mov eax,20
.tend:
    END
.global main
FN main
    push rdi
    push rsi
    sub rsp,16
#ifdef _WIN32
    mov edi,ecx
    mov rsi,rdx
#endif
    cmp edi,2
    jl .ma_init
    mov rax,[rsi+8]
    lea rdx,[rip+str_test]
.ma_arg:
    mov cl,[rax]
    cmp cl,[rdx]
    jne .ma_init
    inc rax
    inc rdx
    test cl,cl
    jnz .ma_arg
    mov dword ptr [rip+selftest],1
    call test_physics
    test eax,eax
    jnz .ma_return
.ma_init:
    mov edi,0x20
    call SDL_Init_abi
    test eax,eax
    js .ma_fail
    call SDL_GetTicks_abi
    or eax,1
    xor [rip+rng],eax
    lea rdi,[rip+window_name]
    mov esi,0x2fff0000
    mov edx,0x2fff0000
    mov ecx,W
    mov r8d,H
    mov r9d,0x24 /* shown + resizable */
    call SDL_CreateWindow_abi
    mov [rip+window],rax
    test rax,rax
    jz .ma_quitfail
    mov rdi,rax
    mov esi,-1
    mov edx,2 /* accelerated */
    call SDL_CreateRenderer_abi
    test rax,rax
    jnz .ma_renderer
    mov rdi,[rip+window]
    mov esi,-1
    mov edx,1 /* software fallback */
    call SDL_CreateRenderer_abi
.ma_renderer:
    mov [rip+renderer],rax
    test rax,rax
    jz .ma_windowfail
    mov rdi,rax
    mov esi,W
    mov edx,H
    call SDL_RenderSetLogicalSize_abi
    call reset_game
    mov dword ptr [rip+running],1
    cmp dword ptr [rip+selftest],0
    je .ma_loop
    call drop
    call physics
    call render
    jmp .ma_cleanup
.ma_loop:
    call SDL_GetTicks_abi
    mov [rbp-20],eax
    call input
    call physics
    call render
    cmp dword ptr [rip+running],0
    je .ma_cleanup
    call SDL_GetTicks_abi
    sub eax,[rbp-20]
    cmp eax,16
    jae .ma_loop
    mov edi,16
    sub edi,eax
    call SDL_Delay_abi
    jmp .ma_loop
.ma_cleanup:
    mov rdi,[rip+renderer]
    call SDL_DestroyRenderer_abi
    mov rdi,[rip+window]
    call SDL_DestroyWindow_abi
    call SDL_Quit_abi
    xor eax,eax
    jmp .ma_return
.ma_windowfail:
    mov rdi,[rip+window]
    call SDL_DestroyWindow_abi
.ma_quitfail:
    call SDL_Quit_abi
.ma_fail:
    mov eax,1
.ma_return:
    add rsp,16
    pop rsi
    pop rdi
    END
#include "elastic.inc"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
