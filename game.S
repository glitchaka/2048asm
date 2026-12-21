/* Gel Merge - x86-64 assembly, GNU assembler Intel syntax. */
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
SDLWRAP SDL_SetHint
SDLWRAP SDL_CreateTexture
SDLWRAP SDL_DestroyTexture
SDLWRAP SDL_SetTextureScaleMode
SDLWRAP SDL_SetTextureBlendMode
SDLWRAP SDL_SetTextureColorMod
SDLWRAP SDL_UpdateTexture
SDLWRAP SDL_SetRenderTarget
SDLWRAP SDL_RenderCopy
SDLWRAP SDL_CaptureMouse
SDLWRAP SDL_InitSubSystem
SDLWRAP SDL_RWFromConstMem
SDLWRAP Mix_Init
SDLWRAP Mix_OpenAudioDevice
SDLWRAP Mix_AllocateChannels
SDLWRAP Mix_QuickLoad_RAW
SDLWRAP Mix_LoadMUS_RW
SDLWRAP Mix_VolumeMusic
SDLWRAP Mix_PlayMusic
SDLWRAP Mix_PlayChannelTimed
SDLWRAP Mix_PlayingMusic
SDLWRAP Mix_HaltMusic
SDLWRAP Mix_HaltChannel
SDLWRAP Mix_FreeMusic
SDLWRAP Mix_FreeChunk
SDLWRAP Mix_CloseAudio
SDLWRAP Mix_Quit
SDLWRAP SDL_SetWindowHitTest
SDLWRAP SDL_GetModState
SDLWRAP SDL_SetModState
SDLWRAP SDL_PushEvent
SDLWRAP SDL_GetPerformanceCounter
SDLWRAP SDL_GetPerformanceFrequency
SDLWRAP SDL_GetCPUCount
SDLWRAP SDL_GetPrefPath
SDLWRAP SDL_free
SDLWRAP SDL_snprintf
SDLWRAP SDL_RWFromFile
SDLWRAP SDL_RWwrite
SDLWRAP SDL_RWclose
#ifdef _WIN32
SDLWRAP GetProcessTimes
SDLWRAP K32GetProcessMemoryInfo
#endif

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
window_name: .asciz "Gel Merge | ButtClapDev | x86-64 ASM"
str_title: .asciz "GEL MERGE"
str_arrow: .asciz "TO"
str_score: .asciz "SCORE"
str_best: .asciz "BEST"
str_next: .asciz "CHOOSE 1 2 3"
str_help: .asciz "DRAG A GEL TO THROW"
str_keyaim: .asciz "ARROWS AIM   SPACE THROW"
str_keys: .asciz "1 2 3 SELECT   R RESTART"
str_over: .asciz "GAME OVER"
str_restart: .asciz "PRESS R TO RESTART"
str_goal: .asciz "GOAL"
str_win: .asciz "256 MERGED!"
str_cont: .asciz "KEEP MERGING"
str_test: .asciz "--self-test"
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
mouse_moved: .zero 4
mouse_device: .zero 4
mouse_window: .zero 4
drag_start: .zero 4
drag_start_y: .zero 4
launch_vx: .zero 4
launch_vy: .zero 4
shot_x: .zero 4
shot_y: .zero 4
key_aim: .zero 4
key_dx: .zero 4
key_dy: .zero 4
key_held: .zero 4
key_ticks: .zero 4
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
    mov dword ptr [rip+mouse_moved],0
    mov dword ptr [rip+launch_vx],0
    mov dword ptr [rip+launch_vy],0
    mov dword ptr [rip+selected],1
    /* Independent launcher origin: not a property of the three queue slots. */
    mov dword ptr [rip+aim],240
    mov dword ptr [rip+key_aim],0
    mov dword ptr [rip+key_dx],0
    mov dword ptr [rip+key_dy],60
    mov dword ptr [rip+key_held],0
    mov dword ptr [rip+key_ticks],0
    call reset_power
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
    mov edi,3
    call play_sound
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
/* Logical rect helper; all other primitives use the 2x canvas. */
rect:
    add edi,edi
    add esi,esi
    add edx,edx
    add ecx,ecx
    jmp rect_raw
#include "ui.inc"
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
    mov eax,[rbp-20]
    xor edx,edx
    mov ecx,3
    div ecx
    mov r9d,edx
    mov edx,[rbp-12]
    mov ecx,[rbp-16]
    mov r8d,[rbp-24]
    call organic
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
    mov eax,ecx
    shl eax,3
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
.macro RECT x,y,w,h
    mov edi,\x
    mov esi,\y
    mov edx,\w
    mov ecx,\h
    call rect
.endm
/* Visualizes actual direction; arrowhead follows normalized drag vector. */
FN render
    push r12
    push r13
    push r14
    push r15
    mov rdi,[rip+renderer]
    mov rsi,[rip+canvas]
    call SDL_SetRenderTarget_abi
    mov rdi,[rip+renderer]
    mov esi,W*2
    mov edx,H*2
    call SDL_RenderSetLogicalSize_abi
    mov edi,0x1b0e1d
    call color
    mov rdi,[rip+renderer]
    call SDL_RenderClear_abi
    cmp dword ptr [rip+menu_active],0
    je .re_game
    call draw_menu
    jmp .re_present
.re_game:
    /* Reference-like small progress capsules; score stays secondary. */
    mov ecx,[rip+highest]
    mov edi,192
    mov esi,52
    mov edx,27
    mov r8d,ecx
    mov ecx,22
    call jelly
    LABEL 240,44,str_arrow,1,0xe4bdd5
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
    mov edi,288
    mov esi,52
    mov edx,35
    mov ecx,22
    call jelly
    LABEL 81,701,str_score,1,0xc48eaf
    mov edi,[rip+score]
    call number
    mov rdx,rax
    mov edi,81
    mov esi,719
    mov ecx,1
    mov r8d,0xffe5ee
    call center_text
    call jar_outline
    call draw_powers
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
    cmp dword ptr [rip+power_mode],0
    jne .re_queue
    /* Guide is visible for drag or persistent keyboard aim. */
    cmp dword ptr [rip+mouse_down],0
    jne .re_guide
    cmp dword ptr [rip+key_aim],0
    je .re_queue
.re_guide:
    call draw_shot_guide
.re_queue:
    mov r12d,0
.re_qloop:
    lea rax,[rip+qpos]
    mov r13d,[rax+r12*4]
    lea rax,[rip+queue]
    mov r14d,[rax+r12*4]
    lea rax,[rip+radii]
    cvtss2si r15d,[rax+r14*4]
    cmp r15d,43
    jle .re_qsize
    mov r15d,43
.re_qsize:
    add r15d,10
    cmp r12d,[rip+selected]
    jne .re_qfill
    /* Selection persists after a click: bright continuous outline. */
    mov edi,r13d
    mov esi,189
    lea edx,[r15+5]
    mov ecx,19
    mov r8d,0xffe5ef
    mov eax,r14d
    xor edx,edx
    mov ecx,3
    div ecx
    mov r9d,edx
    lea edx,[r15+5]
    mov ecx,26
    call organic
    mov edi,r13d
    mov esi,189
    lea edx,[r15+3]
    mov ecx,17
    mov r8d,0x382039
    mov eax,r14d
    xor edx,edx
    mov ecx,3
    div ecx
    mov r9d,edx
    lea edx,[r15+3]
    mov ecx,24
    call organic
.re_qfill:
    mov edi,r13d
    mov esi,189
    mov edx,r15d
    mov ecx,22
    mov r8d,r14d
    call jelly
    cmp r12d,[rip+selected]
    jne .re_qnext
    mov edi,r13d
    mov esi,218
    lea rdx,[rip+selected_text]
    mov ecx,1
    mov r8d,0xffe5ef
    call center_text
.re_qnext:
    inc r12d
    cmp r12d,3
    jl .re_qloop
    cmp dword ptr [rip+power_mode],0
    je .re_normalhelp
    call draw_power_hint
    jmp .re_status
.re_normalhelp:
    cmp dword ptr [rip+key_aim],0
    jne .re_keyhelp
    LABEL 282,701,str_help,1,0xc68eac
    jmp .re_helpdone
.re_keyhelp:
    LABEL 282,701,str_keyaim,1,0xc68eac
.re_helpdone:
    LABEL 282,721,str_keys,1,0x956b88
.re_status:
    cmp dword ptr [rip+over],0
    je .re_win
    mov edi,0x160d1a
    call color
    RECT 70,355,340,112
    mov edi,0xf4a0c8
    call color
    RECT 70,355,340,3
    RECT 70,464,340,3
    LABEL 240,365,str_over,3,0xffa4c6
    LABEL 240,420,str_restart,2,0xffe5ee
    jmp .re_present
.re_win:
    cmp dword ptr [rip+win_timer],0
    je .re_present
    mov edi,0x4b2854
    call color
    RECT 83,290,314,68
    LABEL 240,292,str_win,3,0xffdf88
    LABEL 240,328,str_cont,2,0xffe5ee
.re_present:
    cmp dword ptr [rip+st_mode],0
    je .re_no_stress
    call st_draw
.re_no_stress:
    mov rdi,[rip+renderer]
    xor esi,esi
    call SDL_SetRenderTarget_abi
    mov rdi,[rip+renderer]
    mov esi,W
    mov edx,H
    call SDL_RenderSetLogicalSize_abi
    mov edi,0x1b0e1d
    call color
    mov rdi,[rip+renderer]
    call SDL_RenderClear_abi
    mov rdi,[rip+renderer]
    mov rsi,[rip+canvas]
    xor edx,edx
    xor ecx,ecx
    call SDL_RenderCopy_abi
    mov rdi,[rip+renderer]
    call SDL_RenderPresent_abi
    pop r15
    pop r14
    pop r13
    pop r12
    END
#include "input.inc"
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
    lea rdi,[rip+hint_dpi]
    lea rsi,[rip+hint_permonitor]
    call SDL_SetHint_abi
    mov edi,0x20
    call SDL_Init_abi
    test eax,eax
    js .ma_fail
    lea rdi,[rip+hint_quality]
    lea rsi,[rip+hint_linear]
    call SDL_SetHint_abi
    lea rdi,[rip+hint_touch]
    lea rsi,[rip+hint_off]
    call SDL_SetHint_abi
    call SDL_GetTicks_abi
    or eax,1
    xor [rip+rng],eax
    lea rdi,[rip+window_name]
    mov esi,0x2fff0000
    mov edx,0x2fff0000
    mov ecx,W
    mov r8d,H
    mov r9d,0x2014 /* shown + borderless + high DPI */
    call SDL_CreateWindow_abi
    mov [rip+window],rax
    test rax,rax
    jz .ma_quitfail
    mov rdi,rax
    mov esi,-1
    mov edx,10 /* accelerated + target texture */
    call SDL_CreateRenderer_abi
    test rax,rax
    jnz .ma_renderer
    mov rdi,[rip+window]
    mov esi,-1
    mov edx,9 /* software fallback + target texture */
    call SDL_CreateRenderer_abi
.ma_renderer:
    mov [rip+renderer],rax
    test rax,rax
    jz .ma_windowfail
    mov rdi,rax
    mov esi,W
    mov edx,H
    call SDL_RenderSetLogicalSize_abi
    call init_ui
    test eax,eax
    jnz .ma_uifail
    call init_audio
    mov rdi,[rip+window]
    lea rsi,[rip+window_hit_test]
    xor edx,edx
    call SDL_SetWindowHitTest_abi
    call reset_game
    mov dword ptr [rip+running],1
    mov dword ptr [rbp-24],0
    cmp dword ptr [rip+selftest],0
    jne .ma_test
    mov dword ptr [rip+menu_active],1
    jmp .ma_loop
.ma_test:
    call test_audio
    mov [rbp-24],eax
    test eax,eax
    jnz .ma_cleanup
    call test_menu
    mov [rbp-24],eax
    test eax,eax
    jnz .ma_cleanup
    call test_input
    mov [rbp-24],eax
    test eax,eax
    jnz .ma_cleanup
    call test_power
    mov [rbp-24],eax
    test eax,eax
    jnz .ma_cleanup
    call st_test
    mov [rbp-24],eax
    test eax,eax
    jnz .ma_cleanup
    call reset_game
    call drop
    call physics
    call render
    jmp .ma_cleanup
.ma_loop:
    call SDL_GetTicks_abi
    mov [rbp-20],eax
    call input
    cmp dword ptr [rip+st_mode],0
    je .ma_normal
    call st_frame_start
    call st_tick
    call physics
    jmp .ma_draw
.ma_normal:
    cmp dword ptr [rip+menu_active],0
    jne .ma_draw
    call aim_tick
    call physics
.ma_draw:
    call render
    cmp dword ptr [rip+st_mode],0
    je .ma_no_sample
    call st_frame_end
.ma_no_sample:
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
.ma_uifail:
    mov dword ptr [rbp-24],1
.ma_cleanup:
    call st_finish
    call close_audio
    call destroy_art
    mov rdi,[rip+glyph_texture]
    test rdi,rdi
    jz .ma_canvas
    call SDL_DestroyTexture_abi
.ma_canvas:
    mov rdi,[rip+canvas]
    test rdi,rdi
    jz .ma_renderer_destroy
    call SDL_DestroyTexture_abi
.ma_renderer_destroy:
    mov rdi,[rip+renderer]
    call SDL_DestroyRenderer_abi
    mov rdi,[rip+window]
    call SDL_DestroyWindow_abi
    call SDL_Quit_abi
    mov eax,[rbp-24]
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
#include "power.inc"
#include "audio.inc"
#include "menu.inc"
#include "stress.inc"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
