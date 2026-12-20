/* Alpha-mask art renderer. Static vector artwork and dynamic fluid coverage
 * are composited as SDL textures. No scanline SDL primitives for silhouettes. */
.section .rodata
hint_dpi: .asciz "SDL_WINDOWS_DPI_AWARENESS"
hint_permonitor: .asciz "permonitorv2"
.bss
.align 8
shape_texture: .zero 8
jar_texture: .zero 8
fluid_texture: .zero 8
.align 16
art_pixels: .zero 960*1520*4
jar_inside: .zero 960*1520
.text
#include "art_masks.inc"
.text
/* rdi/rsi: RLE begin/end; edx/ecx: width/height. Returns texture or zero. */
FN mask_texture
    push r12
    push r13
    push r14
    push r15
    mov r12,rdi
    mov r13,rsi
    mov r14d,edx
    mov r15d,ecx
    lea rdi,[rip+art_pixels]
.mt_decode:
    cmp r12,r13
    jae .mt_create
    mov eax,[r12]
    add r12,4
    mov ecx,eax
    shr ecx,8
    shl eax,24
    or eax,0xffffff
    rep stosd
    jmp .mt_decode
.mt_create:
    mov rdi,[rip+renderer]
    mov esi,0x16362004
    xor edx,edx
    mov ecx,r14d
    mov r8d,r15d
    call SDL_CreateTexture_abi
    test rax,rax
    jz .mt_return
    mov r12,rax
    mov rdi,rax
    xor esi,esi
    lea rdx,[rip+art_pixels]
    lea ecx,[r14*4]
    call SDL_UpdateTexture_abi
    test eax,eax
    js .mt_fail
    mov rdi,r12
    mov esi,1
    call SDL_SetTextureBlendMode_abi
    test eax,eax
    js .mt_fail
    mov rdi,r12
    mov esi,1
    call SDL_SetTextureScaleMode_abi
    test eax,eax
    js .mt_fail
    mov rax,r12
    jmp .mt_return
.mt_fail:
    mov rdi,r12
    call SDL_DestroyTexture_abi
    xor eax,eax
.mt_return:
    pop r15
    pop r14
    pop r13
    pop r12
    END
FN init_art
    lea rsi,[rip+jar_interior_mask]
    lea rdx,[rip+jar_interior_mask_end]
    lea rdi,[rip+jar_inside]
.ia_decode:
    cmp rsi,rdx
    jae .ia_textures
    lodsd
    mov ecx,eax
    shr ecx,8
    rep stosb
    jmp .ia_decode
.ia_textures:
    lea rdi,[rip+shape_mask]
    lea rsi,[rip+shape_mask_end]
    mov edx,1536
    mov ecx,192
    call mask_texture
    mov [rip+shape_texture],rax
    test rax,rax
    jz .ia_fail
    lea rdi,[rip+jar_mask]
    lea rsi,[rip+jar_mask_end]
    mov edx,960
    mov ecx,1520
    call mask_texture
    mov [rip+jar_texture],rax
    test rax,rax
    jz .ia_fail
    mov rdi,[rip+renderer]
    mov esi,0x16362004
    mov edx,1 /* streaming */
    mov ecx,960
    mov r8d,1520
    call SDL_CreateTexture_abi
    mov [rip+fluid_texture],rax
    test rax,rax
    jz .ia_fail
    mov rdi,rax
    mov esi,1
    call SDL_SetTextureBlendMode_abi
    test eax,eax
    js .ia_fail
    mov rdi,[rip+fluid_texture]
    mov esi,1
    call SDL_SetTextureScaleMode_abi
    test eax,eax
    js .ia_fail
    xor eax,eax
    END
.ia_fail:
    mov eax,1
    END
FN destroy_art
    mov rdi,[rip+fluid_texture]
    test rdi,rdi
    jz .da_jar
    call SDL_DestroyTexture_abi
.da_jar:
    mov rdi,[rip+jar_texture]
    test rdi,rdi
    jz .da_shape
    call SDL_DestroyTexture_abi
.da_shape:
    mov rdi,[rip+shape_texture]
    test rdi,rdi
    jz .da_done
    call SDL_DestroyTexture_abi
.da_done:
    END
/* Tint alpha artwork. rdi texture, esi RGB. */
art_tint:
    mov ecx,esi
    and ecx,255
    mov edx,esi
    shr edx,8
    and edx,255
    shr esi,16
    and esi,255
    jmp SDL_SetTextureColorMod_abi
/* Logical center, extents, RGB, variant 0..2. Cubic vector artwork. */
FN organic
    sub rsp,48
    sub edi,edx
    sub esi,ecx
    add edi,edi
    add esi,esi
    shl edx,2
    shl ecx,2
    mov [rbp-16],edi
    mov [rbp-12],esi
    mov [rbp-8],edx
    mov [rbp-4],ecx
    imul eax,r9d,384
    mov [rbp-32],eax
    mov dword ptr [rbp-28],0
    mov dword ptr [rbp-24],384
    mov dword ptr [rbp-20],192
    cmp r9d,3
    jne .or_tint
    add dword ptr [rbp-32],96
    mov dword ptr [rbp-24],192
.or_tint:
    mov rdi,[rip+shape_texture]
    mov esi,r8d
    call art_tint
    mov rdi,[rip+renderer]
    mov rsi,[rip+shape_texture]
    lea rdx,[rbp-32]
    lea rcx,[rbp-16]
    call SDL_RenderCopy_abi
    END
/* Only circular trajectory markers use the circular vector artwork. */
ellipse:
    mov r9d,3
    jmp organic
FN jar_outline
    mov rdi,[rip+jar_texture]
    mov esi,0xb96c92
    call art_tint
    mov rdi,[rip+renderer]
    mov rsi,[rip+jar_texture]
    xor edx,edx
    xor ecx,ecx
    call SDL_RenderCopy_abi
    END
