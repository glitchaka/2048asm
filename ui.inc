/* Supersampled 2x render canvas, raster glyph texture, and drag feedback.
 * Simulation and input remain in logical 480x760 coordinates. */
.section .rodata
hint_quality: .asciz "SDL_RENDER_SCALE_QUALITY"
hint_touch: .asciz "SDL_TOUCH_MOUSE_EVENTS"
hint_linear: .asciz "linear"
hint_off: .asciz "0"
selected_text: .asciz "SELECTED"
preview_four: .float 4.0
preview_gravity: .float 0.34
.bss
.align 8
canvas: .zero 8
glyph_texture: .zero 8
.align 16
glyph_pixels: .zero 360*216*4
.text
#include "glyphs.inc"
/* Texture creation uses SDL ARGB8888, target access for the 2x canvas. */
FN init_ui
    mov rdi,[rip+renderer]
    mov esi,0x16362004
    mov edx,2
    mov ecx,W*2
    mov r8d,H*2
    call SDL_CreateTexture_abi
    mov [rip+canvas],rax
    test rax,rax
    jz .iu_fail
    mov rdi,rax
    mov esi,1 /* linear filtering */
    call SDL_SetTextureScaleMode_abi
    test eax,eax
    js .iu_fail
    mov rdi,[rip+renderer]
    mov esi,0x16362004
    xor edx,edx
    mov ecx,360
    mov r8d,216
    call SDL_CreateTexture_abi
    mov [rip+glyph_texture],rax
    test rax,rax
    jz .iu_fail
    lea rsi,[rip+glyph_rle]
    lea rdx,[rip+glyph_rle_end]
    lea rdi,[rip+glyph_pixels]
.iu_unpack:
    cmp rsi,rdx
    jae .iu_texture
    movzx ecx,byte ptr [rsi]
    movzx eax,byte ptr [rsi+1]
    add rsi,2
    shl eax,24
    or eax,0xffffff
    rep stosd
    jmp .iu_unpack
.iu_texture:
    mov rdi,[rip+glyph_texture]
    xor esi,esi
    lea rdx,[rip+glyph_pixels]
    mov ecx,360*4
    call SDL_UpdateTexture_abi
    test eax,eax
    js .iu_fail
    mov rdi,[rip+glyph_texture]
    mov esi,1
    call SDL_SetTextureBlendMode_abi
    test eax,eax
    js .iu_fail
    mov rdi,[rip+glyph_texture]
    mov esi,1
    call SDL_SetTextureScaleMode_abi
    test eax,eax
    js .iu_fail
    xor eax,eax
    END
.iu_fail:
    mov eax,1
    END
/* Fill raw framebuffer coordinates. */
FN rect_raw
    sub rsp,16
    mov [rbp-16],edi
    mov [rbp-12],esi
    mov [rbp-8],edx
    mov [rbp-4],ecx
    lea rsi,[rbp-16]
    mov rdi,[rip+renderer]
    call SDL_RenderFillRect_abi
    END
/* 2x ellipse. The logical interface matches the old helper. */
FN ellipse
    sub rsp,32
    add edi,edi
    add esi,esi
    add edx,edx
    add ecx,ecx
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
    sub edi,eax
    lea edx,[rax+rax+1]
    mov esi,[rbp-8]
    add esi,[rbp-20]
    mov ecx,1
    call rect_raw
    inc dword ptr [rbp-20]
    mov eax,[rbp-20]
    cmp eax,[rbp-16]
    jle .el_loop
.el_done:
    END
/* Glyph sprite text. Text height 16*scale logical units, advance varies. */
FN text
    push r12
    push r13
    push r14
    push r15
    sub rsp,48
    mov r12d,edi
    mov r13d,esi
    mov r14,rdx
    mov r15d,ecx
    mov edi,r8d
    mov ecx,edi
    and ecx,255
    mov edx,edi
    shr edx,8
    and edx,255
    mov esi,edi
    shr esi,16
    and esi,255
    mov rdi,[rip+glyph_texture]
    call SDL_SetTextureColorMod_abi
.tx_char:
    movzx eax,byte ptr [r14]
    test eax,eax
    jz .tx_done
    sub eax,32
    cmp eax,58
    jbe .tx_valid
    xor eax,eax
.tx_valid:
    mov [rbp-68],eax
    lea rdx,[rip+glyph_adv]
    movzx ecx,byte ptr [rdx+rax]
    imul ecx,r15d
    mov [rbp-72],ecx
    test eax,eax
    jz .tx_advance
    lea rdx,[rip+glyph_srcw]
    movzx ecx,byte ptr [rdx+rax]
    mov [rbp-56],ecx
    mov dword ptr [rbp-52],36
    xor edx,edx
    mov ecx,10
    div ecx
    imul edx,36
    imul eax,36
    mov [rbp-64],edx
    mov [rbp-60],eax
    lea eax,[r12+r12]
    mov [rbp-48],eax
    lea eax,[r13+r13]
    mov [rbp-44],eax
    mov eax,[rbp-72]
    add eax,r15d
    add eax,eax
    mov [rbp-40],eax
    mov eax,r15d
    shl eax,5
    mov [rbp-36],eax
    mov rdi,[rip+renderer]
    mov rsi,[rip+glyph_texture]
    lea rdx,[rbp-64]
    lea rcx,[rbp-48]
    call SDL_RenderCopy_abi
.tx_advance:
    add r12d,[rbp-72]
    inc r14
    jmp .tx_char
.tx_done:
    add rsp,48
    pop r15
    pop r14
    pop r13
    pop r12
    END
center_text:
    xor eax,eax
    xor r9d,r9d
    lea r10,[rip+glyph_adv]
.ct_len:
    movzx r11d,byte ptr [rdx+r9]
    test r11d,r11d
    jz .ct_center
    sub r11d,32
    cmp r11d,58
    jbe .ct_valid
    xor r11d,r11d
.ct_valid:
    movzx r11d,byte ptr [r10+r11]
    add eax,r11d
    inc r9d
    jmp .ct_len
.ct_center:
    imul eax,ecx
    sar eax,1
    sub edi,eax
    jmp text
/* Jar drawn with filled high-resolution scanlines. Straight neck, tapered
 * shoulder and rounded base; no overlapping 1px line segments. */
FN jar_outline
    push r12
    push r13
    push r14
    push r15
    mov r12d,0
.jo_pass:
    mov edi,0xb96c92
    test r12d,r12d
    jz .jo_color
    mov edi,0x1b0e1d
.jo_color:
    call color
    mov r13d,290
    add r13d,r12d
    mov r14d,1368
    sub r14d,r12d
.jo_row:
    mov eax,150
    cmp r13d,312
    jle .jo_inset
    mov eax,376
    sub eax,r13d
    xor edx,edx
    test eax,eax
    cmovl eax,edx
    imul eax,31
    sar eax,5
    add eax,88
.jo_inset:
    add eax,r12d
    /* Rounded base: radius 19 logical units. */
    mov r15d,r13d
    sub r15d,1330
    jle .jo_span
    mov edx,38
    sub edx,r12d
    imul edx,edx
    imul r15d,r15d
    sub edx,r15d
    jle .jo_corner_end
    cvtsi2ss xmm0,edx
    sqrtss xmm0,xmm0
    cvtss2si edx,xmm0
    jmp .jo_corner
.jo_corner_end:
    xor edx,edx
.jo_corner:
    mov eax,126
    sub eax,edx
.jo_span:
    mov edi,eax
    mov esi,r13d
    mov edx,960
    sub edx,eax
    sub edx,eax
    mov ecx,1
    call rect_raw
    inc r13d
    cmp r13d,r14d
    jl .jo_row
    add r12d,5
    cmp r12d,5
    je .jo_pass
    pop r15
    pop r14
    pop r13
    pop r12
    END
/* 10 discreet dots instead of a jagged arrow; approximate free-flight path
 * using the same launch velocity and gravity, stopping at jar boundaries. */
FN draw_shot_guide
    sub rsp,32
    cmp dword ptr [rip+mouse_moved],0
    je .dg_done
    mov edi,[rip+shot_x]
    sub edi,[rip+aim]
    mov esi,[rip+shot_y]
    sub esi,189
    call drag_distance
    cmp eax,100
    jl .dg_done
    mov edi,[rip+shot_x]
    sub edi,[rip+aim]
    mov esi,[rip+shot_y]
    sub esi,189
    call shot_vector
    cvtsi2ss xmm0,dword ptr [rip+aim]
    movss [rbp-4],xmm0
    movss xmm0,[rip+pspawn]
    movss [rbp-8],xmm0
    movss xmm0,[rip+launch_vx]
    movss [rbp-12],xmm0
    movss xmm0,[rip+launch_vy]
    movss [rbp-16],xmm0
    mov dword ptr [rip+launch_vx],0
    mov dword ptr [rip+launch_vy],0
    mov dword ptr [rbp-20],0
.dg_loop:
    movss xmm0,[rbp-12]
    mulss xmm0,[rip+preview_four]
    addss xmm0,[rbp-4]
    movss [rbp-4],xmm0
    movss xmm0,[rbp-16]
    addss xmm0,[rip+preview_gravity]
    movss [rbp-16],xmm0
    mulss xmm0,[rip+preview_four]
    addss xmm0,[rbp-8]
    movss [rbp-8],xmm0
    cvtss2si edi,[rbp-4]
    cvtss2si esi,[rbp-8]
    cmp edi,54
    jl .dg_done
    cmp edi,426
    jg .dg_done
    cmp esi,155
    jl .dg_done
    cmp esi,670
    jg .dg_done
    mov edx,2
    mov ecx,2
    mov r8d,0xb18baf
    cmp dword ptr [rbp-20],4
    jl .dg_draw
    mov r8d,0x79516f
.dg_draw:
    call ellipse
    inc dword ptr [rbp-20]
    cmp dword ptr [rbp-20],10
    jl .dg_loop
.dg_done:
    END
