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
.equ SZ,32
.equ X,0
.equ Y,4
.equ VX,8
.equ VY,12
.equ RAD,16
.equ LV,20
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
arrow_len: .float 13.0
arrow_width: .float 6.0
fhalf: .float 0.5
fone: .float 1.0
fleft: .float 44.0
fright: .float 436.0
ffloor: .float 684.0
fmin: .float 0.0001
fdanger: .float 249.0
fdrag: .float 0.095
shot_min: .float 2.0
shot_max: .float 12.0
shot_default: .float 3.0
.align 4
radii: .float 0,22,25,28,32,36,41,46,52,59,65,71,77,83,89,95
colors: .long 0,0xf8c7de,0xfac486,0xe778b5,0xffeacb,0xb66ddd,0xff789e,0xe8a4f4,0xffd877,0x96ddec,0x90d4a0,0x63c6ad,0xff91a1,0x94dafa,0xc1a9f4,0xfaf1ca
qpos: .long 125,240,355
window_name: .asciz "Jelly Merge | x86-64 ASM"
str_title: .asciz "JELLY MERGE"
str_arrow: .asciz "TO"
str_score: .asciz "SCORE"
str_best: .asciz "BEST"
str_next: .asciz "CHOOSE 1 2 3"
str_help: .asciz "DRAG A JELLY TO THROW"
str_keys: .asciz "1 2 3 SELECT   R RESTART"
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
drag_start_y: .zero 4
launch_vx: .zero 4
launch_vy: .zero 4
shot_x: .zero 4
shot_y: .zero 4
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
    mov dword ptr [rip+pcount],0
    mov dword ptr [rip+score],0
    mov dword ptr [rip+highest],1
    mov dword ptr [rip+cooldown],0
    mov dword ptr [rip+over],0
    mov dword ptr [rip+danger_frames],0
    mov dword ptr [rip+won],0
    mov dword ptr [rip+win_timer],0
    mov dword ptr [rip+mouse_down],0
    mov dword ptr [rip+launch_vx],0
    mov dword ptr [rip+launch_vy],0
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
    movss xmm1,[rip+pspawn]
    movss [rax+Y],xmm1
    movss xmm1,[rip+launch_vx]
    movss [rax+VX],xmm1
    movss xmm1,[rip+launch_vy]
    movss [rax+VY],xmm1
    mov dword ptr [rax+AGE],0
    lea rdx,[rip+bodies]
    sub rax,rdx
    shr rax,5
    mov edi,eax
    call fluid_spawn
    mov dword ptr [rip+launch_vx],0
    mov dword ptr [rip+launch_vy],0
    call next_level
    mov ecx,[rip+selected]
    lea rdx,[rip+queue]
    mov [rdx+rcx*4],eax
    mov dword ptr [rip+cooldown],17
.drop_end:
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
/* Visualizes actual direction; arrowhead follows normalized drag vector. */
FN draw_shot_arrow
    sub rsp,32
    mov edi,0xfff3fa
    call color
    mov edi,[rip+aim]
    mov esi,189
    mov edx,[rip+shot_x]
    mov ecx,[rip+shot_y]
    call line
    mov eax,[rip+shot_x]
    sub eax,[rip+aim]
    cvtsi2ss xmm0,eax
    mov eax,[rip+shot_y]
    sub eax,189
    cvtsi2ss xmm1,eax
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    sqrtss xmm2,xmm2
    comiss xmm2,[rip+arrow_len]
    jb .da_end
    divss xmm0,xmm2
    divss xmm1,xmm2
    movaps xmm2,xmm0
    mulss xmm2,[rip+arrow_len]
    movaps xmm3,xmm1
    mulss xmm3,[rip+arrow_len]
    cvtss2si eax,xmm2
    mov edx,[rip+shot_x]
    sub edx,eax
    mov [rbp-4],edx
    cvtss2si eax,xmm3
    mov ecx,[rip+shot_y]
    sub ecx,eax
    mov [rbp-8],ecx
    mulss xmm0,[rip+arrow_width]
    mulss xmm1,[rip+arrow_width]
    cvtss2si eax,xmm1
    mov [rbp-12],eax
    cvtss2si eax,xmm0
    mov [rbp-16],eax
    mov edi,[rip+shot_x]
    mov esi,[rip+shot_y]
    add edx,[rbp-12]
    sub ecx,[rbp-16]
    call line
    mov edi,[rip+shot_x]
    mov esi,[rip+shot_y]
    mov edx,[rbp-4]
    sub edx,[rbp-12]
    mov ecx,[rbp-8]
    add ecx,[rbp-16]
    call line
.da_end:
    END
FN render
    push r12
    push r13
    push r14
    push r15
    mov edi,0x1b0e1d
    call color
    mov rdi,[rip+renderer]
    call SDL_RenderClear_abi
    /* Reference-like small progress capsules; score stays secondary. */
    mov ecx,[rip+highest]
    mov edi,205
    mov esi,52
    mov edx,25
    mov r8d,ecx
    mov ecx,11
    call jelly
    LABEL 240,49,str_arrow,1,0xe4bdd5
    mov r8d,[rip+highest]
    cmp r8d,8
    jb .re_goal_default
    cmp r8d,15
    jae .re_goal_capsule
    inc r8d
    jmp .re_goal_capsule
.re_goal_default:
    mov r8d,8
.re_goal_capsule:
    mov edi,278
    mov esi,52
    mov edx,31
    mov ecx,11
    call jelly
    LABEL 81,708,str_score,1,0xc48eaf
    mov edi,[rip+score]
    call number
    mov rdx,rax
    mov edi,81
    mov esi,721
    mov ecx,1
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
    mov ecx,665
    call line
    mov edi,436
    sub edi,r12d
    mov esi,188
    mov edx,edi
    mov ecx,665
    call line
    /* Rounded base, small circular arc segments. */
    mov edi,44
    add edi,r12d
    mov esi,665
    mov edx,46
    add edx,r12d
    mov ecx,674
    call line
    mov edi,46
    add edi,r12d
    mov esi,674
    mov edx,51
    add edx,r12d
    mov ecx,680
    sub ecx,r12d
    call line
    mov edi,51
    add edi,r12d
    mov esi,680
    sub esi,r12d
    mov edx,60
    mov ecx,684
    sub ecx,r12d
    call line
    mov edi,436
    sub edi,r12d
    mov esi,665
    mov edx,434
    sub edx,r12d
    mov ecx,674
    call line
    mov edi,434
    sub edi,r12d
    mov esi,674
    mov edx,429
    sub edx,r12d
    mov ecx,680
    sub ecx,r12d
    call line
    mov edi,429
    sub edi,r12d
    mov esi,680
    sub esi,r12d
    mov edx,420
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
    /* aim vector: draw the direction of the actual throw */
    cmp dword ptr [rip+mouse_down],0
    je .re_queue
    call draw_shot_arrow
.re_queue:
    mov r12d,0
.re_qloop:
    lea rax,[rip+qpos]
    mov r13d,[rax+r12*4]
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
    add edx,10
    mov ecx,13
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
    mov edi,N
    sub edi,r13d
    call draw_fluid
.re_body_next:
    add r12,SZ
    dec r13d
    jnz .re_body
    LABEL 282,708,str_help,1,0xc68eac
    LABEL 282,722,str_keys,1,0x956b88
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
    mov eax,[rip+event+20]
    sub eax,[rip+drag_start]
    add eax,[rip+aim]
    mov [rip+shot_x],eax
    mov eax,[rip+event+24]
    sub eax,[rip+drag_start_y]
    add eax,189
    mov [rip+shot_y],eax
    jmp input_again
.in_down:
    cmp byte ptr [rip+event+16],1
    jne input_again
    cmp dword ptr [rip+over],0
    jne .in_reset
    mov eax,[rip+event+24]
    cmp eax,158
    jl input_again
    cmp eax,213
    jg input_again
    mov edi,[rip+event+20]
    call select_mouse
    lea rdx,[rip+qpos]
    mov eax,[rip+selected]
    mov edi,[rdx+rax*4]
    call set_aim
    mov dword ptr [rip+mouse_down],1
    mov eax,[rip+event+20]
    mov [rip+drag_start],eax
    mov eax,[rip+event+24]
    mov [rip+drag_start_y],eax
    mov eax,[rip+aim]
    mov [rip+shot_x],eax
    mov dword ptr [rip+shot_y],189
    jmp input_again
.in_up:
    cmp byte ptr [rip+event+16],1
    jne input_again
    mov eax,[rip+mouse_down]
    mov dword ptr [rip+mouse_down],0
    test eax,eax
    jz input_again
    mov edi,[rip+event+20]
    sub edi,[rip+drag_start]
    mov esi,[rip+event+24]
    sub esi,[rip+drag_start_y]
    call shot_vector
    call drop
    jmp input_again
.in_drop:
    mov dword ptr [rip+launch_vx],0
    mov eax,[rip+shot_default]
    mov [rip+launch_vy],eax
    call drop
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
/* Pixel drag vector -> bounded velocity, direction preserved. */
shot_vector:
    cvtsi2ss xmm0,edi
    cvtsi2ss xmm1,esi
    movaps xmm2,xmm0
    mulss xmm2,xmm0
    movaps xmm3,xmm1
    mulss xmm3,xmm1
    addss xmm2,xmm3
    sqrtss xmm2,xmm2
    comiss xmm2,[rip+shot_min]
    jae .sv_norm
    xorps xmm0,xmm0
    movss xmm1,[rip+shot_default]
    jmp .sv_store
.sv_norm:
    movaps xmm3,xmm2
    mulss xmm3,[rip+fdrag]
    maxss xmm3,[rip+shot_min]
    minss xmm3,[rip+shot_max]
    divss xmm3,xmm2
    mulss xmm0,xmm3
    mulss xmm1,xmm3
.sv_store:
    movss [rip+launch_vx],xmm0
    movss [rip+launch_vy],xmm1
    ret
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
#include "fluid.inc"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
