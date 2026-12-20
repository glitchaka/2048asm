/* Radial soft body, 32 independently moving perimeter masses.
 * Radial springs + adjacent-node springs + damping + area constraint.
 * The same mesh vertices define wall/pair support and scanline rendering.
 * Translational center uses the original four-substep contact solver. */
.section .rodata
.align 4
mesh_cos:
.float 1, .98078528, .92387953, .83146961, .70710678, .55557023, .38268343, .19509032
.float 0, -.19509032, -.38268343, -.55557023, -.70710678, -.83146961, -.92387953, -.98078528
.float -1, -.98078528, -.92387953, -.83146961, -.70710678, -.55557023, -.38268343, -.19509032
.float 0, .19509032, .38268343, .55557023, .70710678, .83146961, .92387953, .98078528
mesh_sin:
.float 0, .19509032, .38268343, .55557023, .70710678, .83146961, .92387953, .98078528
.float 1, .98078528, .92387953, .83146961, .70710678, .55557023, .38268343, .19509032
.float 0, -.19509032, -.38268343, -.55557023, -.70710678, -.83146961, -.92387953, -.98078528
.float -1, -.98078528, -.92387953, -.83146961, -.70710678, -.55557023, -.38268343, -.19509032
.text
/* Private leaf ABI: rdi=body; preserve all GPRs and xmm0..5 except outputs.
 * xmm6..15 are scratch in the internal engine ABI. */
mesh_reset:
    push rcx
    xor ecx,ecx
.mr_loop:
    mov dword ptr [rdi+D+rcx*4],0
    mov dword ptr [rdi+DV+rcx*4],0
    inc ecx
    cmp ecx,M
    jb .mr_loop
    pop rcx
    ret
/* Seed a nonuniform elastic ripple after a merge. */
mesh_merge_wave:
    push rcx
    lea r8,[rip+mesh_cos]
    xor ecx,ecx
.mm_loop:
    movss xmm6,[r8+rcx*4]
    mulss xmm6,xmm6
    addss xmm6,xmm6
    subss xmm6,[rip+fone]
    mulss xmm6,[rip+merge_wave]
    movss [rdi+DV+rcx*4],xmm6
    inc ecx
    cmp ecx,M
    jb .mm_loop
    pop rcx
    ret
/* rdi body, xmm0/1 unit normal; return max projected vertex in xmm3. */
shape_support:
    push rcx
    push r8
    push r9
    lea r8,[rip+mesh_cos]
    lea r9,[rip+mesh_sin]
    xor ecx,ecx
    xorps xmm3,xmm3
.ms_loop:
    movss xmm6,[r8+rcx*4]
    mulss xmm6,xmm0
    movss xmm7,[r9+rcx*4]
    mulss xmm7,xmm1
    addss xmm6,xmm7
    movss xmm7,[rdi+D+rcx*4]
    addss xmm7,[rip+fone]
    mulss xmm6,xmm7
    maxss xmm3,xmm6
    inc ecx
    cmp ecx,M
    jb .ms_loop
    mulss xmm3,[rdi+RAD]
    pop r9
    pop r8
    pop rcx
    ret
/* Axial supports, preserving xmm1..5; output xmm0. */
.macro AXIS_SUPPORT name,table,sign
\name:
    push rcx
    push r8
    lea r8,[rip+\table]
    xor ecx,ecx
    xorps xmm0,xmm0
.as_loop\@:
    movss xmm6,[r8+rcx*4]
.if \sign == -1
    mulss xmm6,[rip+fnegative]
.endif
    movss xmm7,[rdi+D+rcx*4]
    addss xmm7,[rip+fone]
    mulss xmm6,xmm7
    maxss xmm0,xmm6
    inc ecx
    cmp ecx,M
    jb .as_loop\@
    mulss xmm0,[rdi+RAD]
    pop r8
    pop rcx
    ret
.endm
AXIS_SUPPORT support_x,mesh_cos,1
AXIS_SUPPORT support_left,mesh_cos,-1
AXIS_SUPPORT support_y,mesh_sin,1
AXIS_SUPPORT support_top,mesh_sin,-1
/* Localized inward force, weighted by cos^4 of the contact angle.
 * xmm3=overlap pixels. This is physical state, not a render animation. */
elastic_contact:
    push rcx
    push r8
    push r9
    lea r8,[rip+mesh_cos]
    lea r9,[rip+mesh_sin]
    movaps xmm10,xmm3
    divss xmm10,[rdi+RAD]
    mulss xmm10,[rip+pressure]
    minss xmm10,[rip+shape_limit]
    xor ecx,ecx
.mc_loop:
    movss xmm6,[r8+rcx*4]
    mulss xmm6,xmm0
    movss xmm7,[r9+rcx*4]
    mulss xmm7,xmm1
    addss xmm6,xmm7
    maxss xmm6,[rip+fzero]
    mulss xmm6,xmm6
    mulss xmm6,xmm6
    mulss xmm6,xmm10
    movss xmm7,[rdi+DV+rcx*4]
    subss xmm7,xmm6
    movss [rdi+DV+rcx*4],xmm7
    inc ecx
    cmp ecx,M
    jb .mc_loop
    pop r9
    pop r8
    pop rcx
    ret
/* Integrate simultaneously: calculate velocities using the old ring, then
 * update radii. Polygon area is proportional to sum(r[i]*r[i+1]); project
 * back to the rest area by multiplying all radii by sqrt(M/sum). */
elastic_step:
    push rax
    push rcx
    push rdx
    xor ecx,ecx
.mv_loop:
    lea eax,[rcx-1]
    and eax,M-1
    lea edx,[rcx+1]
    and edx,M-1
    movss xmm6,[rdi+D+rcx*4]
    movss xmm7,[rdi+D+rax*4]
    addss xmm7,[rdi+D+rdx*4]
    subss xmm7,xmm6
    subss xmm7,xmm6
    mulss xmm7,[rip+neighbor]
    mulss xmm6,[rip+spring]
    subss xmm7,xmm6
    addss xmm7,[rdi+DV+rcx*4]
    mulss xmm7,[rip+shape_damp]
    minss xmm7,[rip+shape_limit]
    maxss xmm7,[rip+shape_low]
    movss [rdi+DV+rcx*4],xmm7
    inc ecx
    cmp ecx,M
    jb .mv_loop
    xor ecx,ecx
.mi_loop:
    movss xmm6,[rdi+D+rcx*4]
    addss xmm6,[rdi+DV+rcx*4]
    minss xmm6,[rip+mesh_pos]
    maxss xmm6,[rip+mesh_neg]
    movss [rdi+D+rcx*4],xmm6
    inc ecx
    cmp ecx,M
    jb .mi_loop
    xor ecx,ecx
    xorps xmm8,xmm8
.ma_area:
    lea eax,[rcx+1]
    and eax,M-1
    movss xmm6,[rdi+D+rcx*4]
    addss xmm6,[rip+fone]
    movss xmm7,[rdi+D+rax*4]
    addss xmm7,[rip+fone]
    mulss xmm6,xmm7
    addss xmm8,xmm6
    inc ecx
    cmp ecx,M
    jb .ma_area
    movss xmm9,[rip+node_count]
    divss xmm9,xmm8
    sqrtss xmm9,xmm9
    xor ecx,ecx
.ma_project:
    movss xmm6,[rdi+D+rcx*4]
    addss xmm6,[rip+fone]
    mulss xmm6,xmm9
    subss xmm6,[rip+fone]
    movss [rdi+D+rcx*4],xmm6
    inc ecx
    cmp ecx,M
    jb .ma_project
    pop rdx
    pop rcx
    pop rax
    ret
/* Relative area error, independently recomputed. rdi=body. */
mesh_area_error:
    push rcx
    push rax
    xor ecx,ecx
    xorps xmm0,xmm0
.me_loop:
    lea eax,[rcx+1]
    and eax,M-1
    movss xmm6,[rdi+D+rcx*4]
    addss xmm6,[rip+fone]
    movss xmm7,[rdi+D+rax*4]
    addss xmm7,[rip+fone]
    mulss xmm6,xmm7
    addss xmm0,xmm6
    inc ecx
    cmp ecx,M
    jb .me_loop
    divss xmm0,[rip+node_count]
    subss xmm0,[rip+fone]
    movaps xmm6,xmm0
    mulss xmm6,[rip+fnegative]
    maxss xmm0,xmm6
    pop rax
    pop rcx
    ret
/* Mesh rasterizer: scanline intersections against the 32 perimeter edges.
 * A star-shaped ring can have multiple intersections. Draw each interior
 * interval after insertion-sorting intersections, not a convex hull. */
FN draw_elastic
    sub rsp,432
    mov [rbp-8],rdi
    cvtss2si eax,[rdi+X]
    mov [rbp-12],eax
    cvtss2si eax,[rdi+Y]
    mov [rbp-16],eax
    lea r8,[rip+mesh_cos]
    lea r9,[rip+mesh_sin]
    xor ecx,ecx
    mov dword ptr [rbp-20],10000
    mov dword ptr [rbp-24],-10000
.de_vertices:
    movss xmm0,[rdi+D+rcx*4]
    addss xmm0,[rip+fone]
    mulss xmm0,[rdi+RAD]
    movss xmm1,[r8+rcx*4]
    mulss xmm1,xmm0
    cvtss2si eax,xmm1
    mov [rbp-176+rcx*4],eax
    mulss xmm0,[r9+rcx*4]
    cvtss2si eax,xmm0
    mov [rbp-304+rcx*4],eax
    cmp eax,[rbp-20]
    jge .de_max
    mov [rbp-20],eax
.de_max:
    cmp eax,[rbp-24]
    jle .de_vert_next
    mov [rbp-24],eax
.de_vert_next:
    inc ecx
    cmp ecx,M
    jb .de_vertices
    mov eax,[rdi+LV]
    lea rdx,[rip+colors]
    mov edi,[rdx+rax*4]
    call color
    mov eax,[rbp-20]
    mov [rbp-28],eax
.de_row:
    xor ecx,ecx
    xor r10d,r10d
    mov r11d,[rbp-28]
.de_edge:
    lea edx,[rcx+1]
    and edx,M-1
    mov eax,[rbp-304+rcx*4]
    mov r8d,[rbp-304+rdx*4]
    cmp eax,r8d
    je .de_edge_next
    mov r9d,eax
    cmp eax,r8d
    cmovg r9d,r8d
    cmp r11d,r9d
    jl .de_edge_next
    mov r9d,eax
    cmp eax,r8d
    cmovl r9d,r8d
    cmp r11d,r9d
    jge .de_edge_next
    /* x = x0 + (x1-x0)*(y-y0)/(y1-y0) */
    cvtsi2ss xmm0,r11d
    cvtsi2ss xmm1,eax
    subss xmm0,xmm1
    sub r8d,eax
    cvtsi2ss xmm1,r8d
    divss xmm0,xmm1
    mov eax,[rbp-176+rdx*4]
    sub eax,[rbp-176+rcx*4]
    cvtsi2ss xmm1,eax
    mulss xmm0,xmm1
    cvtsi2ss xmm1,dword ptr [rbp-176+rcx*4]
    addss xmm0,xmm1
    cvtss2si eax,xmm0
    /* Insertion sort into the current scanline's intersection array. */
    mov r8d,r10d
.de_sort:
    test r8d,r8d
    jz .de_insert
    mov r9d,[rbp-432+r8*4-4]
    cmp eax,r9d
    jge .de_insert
    mov [rbp-432+r8*4],r9d
    dec r8d
    jmp .de_sort
.de_insert:
    mov [rbp-432+r8*4],eax
    inc r10d
.de_edge_next:
    inc ecx
    cmp ecx,M
    jb .de_edge
    mov [rbp-32],r10d
    mov dword ptr [rbp-36],0
.de_span:
    mov eax,[rbp-36]
    lea edx,[rax+1]
    cmp edx,[rbp-32]
    jae .de_row_next
    mov edi,[rbp-432+rax*4]
    add edi,[rbp-12]
    mov edx,[rbp-432+rax*4+4]
    add edx,[rbp-12]
    mov esi,[rbp-16]
    add esi,[rbp-28]
    mov ecx,esi
    call line
    add dword ptr [rbp-36],2
    jmp .de_span
.de_row_next:
    inc dword ptr [rbp-28]
    mov eax,[rbp-28]
    cmp eax,[rbp-24]
    jl .de_row
    mov rdi,[rbp-8]
    mov ecx,[rdi+LV]
    mov edi,1
    shl edi,cl
    call number
    mov rdx,rax
    mov edi,[rbp-12]
    mov esi,[rbp-16]
    mov ecx,2
    cmp dword ptr [rbp-24],20
    jge .de_label
    mov ecx,1
.de_label:
    lea eax,[rcx+rcx*2]
    sub esi,eax
    mov r8d,0x4a294a
    call center_text
    END
