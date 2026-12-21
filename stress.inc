/* Hidden benchmark. Mode: 0 off, 1 ready, 2 fill, 3 ramp, 4 pause. */
.section .rodata
st_word: .ascii "test"
st_prompt: .asciz "TYPE TEST - RESET GAME"
st_testpathfmt: .asciz "%sstress-selftest.csv"
st_ready: .asciz "STRESS READY"
st_filling: .asciz "STRESS FILL"
st_ramping: .asciz "STRESS RAMP"
st_paused: .asciz "STRESS PAUSED"
st_keys: .asciz "1 FILL  2 RAMP  P PAUSE  ESC EXIT"
st_fmt1: .asciz "FPS %u  MAX %u MS  WORK %u MS"
st_fmt2: .asciz "CPU %u.%u%%  RAM %u MIB"
st_fmt3: .asciz "DROP %u MS  MASSES %u  P %u"
st_unavailable: .asciz "CPU RAM NOT AVAILABLE"
st_nofile: .asciz "CSV UNAVAILABLE"
st_org: .asciz "ButtClapDev"
st_app: .asciz "GelMerge"
st_pathfmt: .asciz "%sstress.csv"
st_wb: .asciz "wb"
st_header: .asciz "elapsed_ms,mode,interval_ms,drops,resets,masses,particles,fps,max_frame_us,mean_work_us,cpu_basis_points,working_set_kib,peak_working_set_kib,private_kib\n"
.bss
.align 8
st_mode: .zero 4
st_armed: .zero 4
st_shift: .zero 4
st_idx: .zero 4
st_best: .zero 4
st_rng: .zero 4
st_interval_ms: .zero 4
st_drops: .zero 4
st_resets: .zero 4
st_masses: .zero 4
st_fps: .zero 4
st_max: .zero 4
st_mean: .zero 4
st_cpu: .zero 4
st_ram: .zero 4
st_peak: .zero 4
st_private: .zero 4
st_elapsed: .zero 4
st_cores: .zero 4
st_frames: .zero 4
st_windowmax: .zero 4
st_epoch: .zero 4
st_sample: .zero 4
st_ramp_epoch: .zero 4
st_next: .zero 4
.align 8
st_freq: .zero 8
st_prev: .zero 8
st_begin: .zero 8
st_sum: .zero 8
st_cpu_prev: .zero 8
st_file: .zero 8
st_times: .zero 32
st_mem: .zero 80
st_path: .zero 1024
st_csv: .zero 512
st_line: .zero 96
.text
FN st_arm
    mov dword ptr [rip+st_armed],0
    mov dword ptr [rip+st_idx],0
    test edx,3
    jz .sta_no
    cmp edi,28
    jl .sta_no
    cmp edi,452
    jg .sta_no
    cmp esi,140
    jl .sta_no
    cmp esi,240
    jg .sta_no
    mov dword ptr [rip+st_armed],1
    mov eax,1
    END
.sta_no:
    xor eax,eax
    END
FN st_unlock
    cmp dword ptr [rip+st_armed],0
    je .stu_no
    mov eax,[rip+st_idx]
    lea rdx,[rip+st_word]
    or edi,32
    movzx edx,byte ptr [rdx+rax]
    cmp edi,edx
    jne .stu_cancel
    inc eax
    mov [rip+st_idx],eax
    cmp eax,4
    jne .stu_yes
    mov dword ptr [rip+st_armed],0
    mov dword ptr [rip+st_idx],0
    call st_enter
    jmp .stu_yes
.stu_cancel:
    mov dword ptr [rip+st_armed],0
    mov dword ptr [rip+st_idx],0
.stu_yes:
    mov eax,1
    END
.stu_no:
    xor eax,eax
    END
FN st_menu_event
    mov eax,[rip+event]
    cmp eax,0x300
    je .stm_key
    cmp eax,0x301
    je .stm_keyup
    cmp eax,0x401
    je .stm_mouse
    cmp eax,0x200
    jne .stm_no
    cmp byte ptr [rip+event+12],13
    jne .stm_no
    mov dword ptr [rip+st_shift],0
    mov dword ptr [rip+st_armed],0
    mov dword ptr [rip+st_idx],0
    jmp .stm_no
.stm_mouse:
    cmp byte ptr [rip+event+16],1
    jne .stm_no
    call SDL_GetModState_abi
    mov edx,eax
    or edx,[rip+st_shift]
    mov edi,[rip+event+20]
    mov esi,[rip+event+24]
    call st_arm
    test eax,eax
    jz .stm_no
    mov dword ptr [rip+menu_pressed],0
    mov eax,1
    END
.stm_key:
    mov eax,[rip+event+20]
    cmp eax,0x400000e1
    je .stm_lshift
    cmp eax,0x400000e5
    je .stm_rshift
    movzx edx,word ptr [rip+event+24]
    and edx,3
    mov [rip+st_shift],edx
    cmp byte ptr [rip+event+13],0
    jne .stm_no
    cmp eax,27
    je .stm_cancel
    mov edi,eax
    call st_unlock
    END
.stm_lshift:
    or dword ptr [rip+st_shift],1
    jmp .stm_no
.stm_rshift:
    or dword ptr [rip+st_shift],2
    jmp .stm_no
.stm_keyup:
    mov eax,[rip+event+20]
    cmp eax,0x400000e1
    jne .stm_ru
    and dword ptr [rip+st_shift],-2
    jmp .stm_no
.stm_ru:
    cmp eax,0x400000e5
    jne .stm_no
    and dword ptr [rip+st_shift],-3
    jmp .stm_no
.stm_cancel:
    cmp dword ptr [rip+st_armed],0
    je .stm_no
    mov dword ptr [rip+st_armed],0
    mov dword ptr [rip+st_idx],0
    mov eax,1
    END
.stm_no:
    xor eax,eax
    END
FN st_enter
    mov eax,[rip+best]
    mov [rip+st_best],eax
    mov eax,[rip+rng]
    mov [rip+st_rng],eax
    call reset_game
    mov dword ptr [rip+rng],0x418be913
    mov dword ptr [rip+menu_active],0
    mov dword ptr [rip+st_mode],1
    mov dword ptr [rip+st_interval_ms],0
    mov dword ptr [rip+st_drops],0
    mov dword ptr [rip+st_resets],0
    mov dword ptr [rip+st_masses],0
    mov dword ptr [rip+st_fps],0
    mov dword ptr [rip+st_max],0
    mov dword ptr [rip+st_mean],0
    mov dword ptr [rip+st_frames],0
    mov dword ptr [rip+st_windowmax],0
    mov qword ptr [rip+st_sum],0
    mov qword ptr [rip+st_cpu_prev],0
    call SDL_GetCPUCount_abi
    test eax,eax
    jg .ste_cores
    mov eax,1
.ste_cores:
    mov [rip+st_cores],eax
    call SDL_GetTicks_abi
    mov [rip+st_epoch],eax
    mov [rip+st_sample],eax
    call SDL_GetPerformanceFrequency_abi
    mov [rip+st_freq],rax
    call SDL_GetPerformanceCounter_abi
    mov [rip+st_prev],rax
    mov [rip+st_begin],rax
    xor edi,edi
    call st_metrics
    call st_open
.ste_done:
    END
FN st_finish
    cmp dword ptr [rip+st_mode],0
    je .stf_done
    mov rdi,[rip+st_file]
    test rdi,rdi
    jz .stf_restore
    call SDL_RWclose_abi
    mov qword ptr [rip+st_file],0
.stf_restore:
    mov eax,[rip+st_best]
    mov [rip+best],eax
    mov eax,[rip+st_rng]
    mov [rip+rng],eax
    mov dword ptr [rip+st_mode],0
.stf_done:
    END
FN st_event
    mov eax,[rip+event]
    cmp eax,0x100
    je .stv_quit
    cmp eax,0x200
    jne .stv_key
    cmp byte ptr [rip+event+12],14
    je .stv_quit
    jmp .stv_done
.stv_key:
    cmp eax,0x300
    jne .stv_done
    cmp byte ptr [rip+event+13],0
    jne .stv_done
    mov eax,[rip+event+20]
    cmp eax,27
    je .stv_exit
    cmp eax,49
    je .stv_fill
    cmp eax,50
    je .stv_ramp
    cmp eax,112
    jne .stv_done
    cmp dword ptr [rip+st_mode],3
    je .stv_pause
    cmp dword ptr [rip+st_mode],4
    jne .stv_done
    call SDL_GetTicks_abi
    mov edx,eax
    sub edx,[rip+st_next]
    add [rip+st_ramp_epoch],edx
    mov [rip+st_next],eax
    mov dword ptr [rip+st_mode],3
    jmp .stv_done
.stv_pause:
    call SDL_GetTicks_abi
    mov [rip+st_next],eax
    mov dword ptr [rip+st_mode],4
    jmp .stv_done
.stv_fill:
    call st_fill
    jmp .stv_done
.stv_ramp:
    call st_ramp
    jmp .stv_done
.stv_exit:
    call st_finish
    call reset_game
    mov dword ptr [rip+menu_active],1
    mov dword ptr [rip+menu_started],0
    jmp .stv_done
.stv_quit:
    mov dword ptr [rip+running],0
.stv_done:
    END
/* Actual fluid bodies, 6x8 alternating levels, placed inside the jar. */
FN st_fill
    push r12
    push r13
    push r14
    push r15
    call reset_game
    mov dword ptr [rip+st_mode],2
    mov dword ptr [rip+st_interval_ms],0
    xor r12d,r12d
    xor r13d,r13d
.stfi_row:
    xor r14d,r14d
.stfi_col:
    lea r15,[rip+bodies]
    mov eax,r12d
    shl eax,5
    add r15,rax
    lea eax,[r13+r14]
    and eax,1
    inc eax
    mov [r15+LV],eax
    lea rdx,[rip+radii]
    movss xmm0,[rdx+rax*4]
    movss [r15+RAD],xmm0
    imul eax,r14d,60
    add eax,90
    cvtsi2ss xmm0,eax
    movss [r15+X],xmm0
    imul eax,r13d,60
    neg eax
    add eax,650
    cvtsi2ss xmm0,eax
    movss [r15+Y],xmm0
    mov edi,r12d
    call fluid_spawn
    inc r12d
    inc r14d
    cmp r14d,6
    jb .stfi_col
    inc r13d
    cmp r13d,8
    jb .stfi_row
    mov dword ptr [rip+st_masses],48
    pop r15
    pop r14
    pop r13
    pop r12
    END
FN st_ramp
    call reset_game
    mov dword ptr [rip+rng],0x418be913
    mov dword ptr [rip+st_mode],3
    mov dword ptr [rip+st_interval_ms],1000
    call SDL_GetTicks_abi
    mov [rip+st_ramp_epoch],eax
    mov [rip+st_next],eax
    END
st_interval:
    mov eax,edi
    xor edx,edx
    mov ecx,5000
    div ecx
    cmp eax,10
    jae .sti_min
    imul eax,eax,100
    neg eax
    add eax,1000
    ret
.sti_min:
    mov eax,16
    ret
FN st_tick
    sub rsp,16
    /* Stress only: ignore sustained neck occupancy; hard engine caps remain. */
    mov dword ptr [rip+danger_frames],0
    cmp dword ptr [rip+st_mode],3
    jne .stt_done
    cmp dword ptr [rip+over],0
    je .stt_time
    inc dword ptr [rip+st_resets]
    call reset_game
.stt_time:
    call SDL_GetTicks_abi
    mov [rbp-4],eax
    sub eax,[rip+st_ramp_epoch]
    mov edi,eax
    call st_interval
    mov [rip+st_interval_ms],eax
    mov eax,[rbp-4]
    sub eax,[rip+st_next]
    js .stt_done
    mov eax,[rbp-4]
    add eax,[rip+st_interval_ms]
    mov [rip+st_next],eax
    mov dword ptr [rip+cooldown],0
    call random32
    xor edx,edx
    mov ecx,260
    div ecx
    add edx,110
    mov [rip+aim],edx
    call random32
    and eax,127
    sub eax,64
    mov edi,eax
    mov esi,65
    call shot_vector
    mov eax,[rip+pcount]
    mov [rbp-8],eax
    call drop
    mov eax,[rip+pcount]
    cmp eax,[rbp-8]
    jbe .stt_done
    inc dword ptr [rip+st_drops]
.stt_done:
    END
FN st_frame_start
    call SDL_GetPerformanceCounter_abi
    mov [rip+st_begin],rax
    END
st_us:
    mov ecx,1000000
    mul rcx
    div qword ptr [rip+st_freq]
    ret
FN st_frame_end
    sub rsp,32
    cmp qword ptr [rip+st_freq],0
    je .stfe_done
    call SDL_GetPerformanceCounter_abi
    mov [rbp-8],rax
    sub rax,[rip+st_begin]
    call st_us
    add [rip+st_sum],rax
    mov rax,[rbp-8]
    sub rax,[rip+st_prev]
    call st_us
    mov edx,0x7fffffff
    cmp rax,rdx
    jbe .stfe_max
    mov eax,edx
.stfe_max:
    cmp eax,[rip+st_windowmax]
    jbe .stfe_prev
    mov [rip+st_windowmax],eax
.stfe_prev:
    mov rax,[rbp-8]
    mov [rip+st_prev],rax
    inc dword ptr [rip+st_frames]
    call SDL_GetTicks_abi
    mov [rbp-12],eax
    sub eax,[rip+st_sample]
    cmp eax,1000
    jb .stfe_done
    mov [rbp-16],eax
    mov ecx,eax
    mov eax,[rip+st_frames]
    imul rax,rax,1000
    xor edx,edx
    div rcx
    mov [rip+st_fps],eax
    mov rax,[rip+st_sum]
    mov ecx,[rip+st_frames]
    xor edx,edx
    div rcx
    mov [rip+st_mean],eax
    mov eax,[rip+st_windowmax]
    mov [rip+st_max],eax
    mov eax,[rbp-12]
    sub eax,[rip+st_epoch]
    mov [rip+st_elapsed],eax
    mov edi,[rbp-16]
    call st_metrics
    lea rdx,[rip+bodies]
    mov ecx,N
    xor eax,eax
.stfe_count:
    cmp dword ptr [rdx+LV],0
    je .stfe_next
    inc eax
.stfe_next:
    add rdx,SZ
    loop .stfe_count
    mov [rip+st_masses],eax
    call st_write
    mov eax,[rbp-12]
    mov [rip+st_sample],eax
    mov dword ptr [rip+st_frames],0
    mov dword ptr [rip+st_windowmax],0
    mov qword ptr [rip+st_sum],0
.stfe_done:
    END
/* Process CPU in hundredths of percent of all cores; RAM in KiB. */
FN st_metrics
    mov dword ptr [rip+st_cpu],-1
    mov dword ptr [rip+st_ram],-1
    mov dword ptr [rip+st_peak],-1
    mov dword ptr [rip+st_private],-1
#ifdef _WIN32
    sub rsp,16
    mov [rbp-8],rdi
    mov rdi,-1
    lea rsi,[rip+st_times]
    lea rdx,[rip+st_times+8]
    lea rcx,[rip+st_times+16]
    lea r8,[rip+st_times+24]
    call GetProcessTimes_abi
    test eax,eax
    jz .stme_mem
    mov rax,[rip+st_times+16]
    add rax,[rip+st_times+24]
    mov rcx,[rip+st_cpu_prev]
    mov [rip+st_cpu_prev],rax
    sub rax,rcx
    mov rcx,[rbp-8]
    test rcx,rcx
    jz .stme_mem
    mov edx,[rip+st_cores]
    imul rcx,rdx
    xor edx,edx
    div rcx
    cmp rax,10000
    jbe .stme_cpu
    mov eax,10000
.stme_cpu:
    mov [rip+st_cpu],eax
.stme_mem:
    mov dword ptr [rip+st_mem],80
    mov rdi,-1
    lea rsi,[rip+st_mem]
    mov edx,80
    call K32GetProcessMemoryInfo_abi
    test eax,eax
    jz .stme_end
    mov rax,[rip+st_mem+16]
    shr rax,10
    mov [rip+st_ram],eax
    mov rax,[rip+st_mem+8]
    shr rax,10
    mov [rip+st_peak],eax
    mov rax,[rip+st_mem+72]
    shr rax,10
    mov [rip+st_private],eax
.stme_end:
#endif
    END
FN st_open
    sub rsp,16
    lea rdi,[rip+st_org]
    lea rsi,[rip+st_app]
    call SDL_GetPrefPath_abi
    test rax,rax
    jz .sto_done
    mov [rbp-8],rax
    mov rcx,rax
    lea rdi,[rip+st_path]
    mov esi,1024
    lea rdx,[rip+st_pathfmt]
    cmp dword ptr [rip+selftest],0
    je .sto_format
    lea rdx,[rip+st_testpathfmt]
.sto_format:
    xor eax,eax
    call SDL_snprintf_abi
    mov [rbp-12],eax
    mov rdi,[rbp-8]
    call SDL_free_abi
    cmp dword ptr [rbp-12],1024
    jae .sto_done
    lea rdi,[rip+st_path]
    lea rsi,[rip+st_wb]
    call SDL_RWFromFile_abi
    mov [rip+st_file],rax
    test rax,rax
    jz .sto_done
    mov rdi,rax
    lea rsi,[rip+st_header]
    xor ecx,ecx
.sto_len:
    cmp byte ptr [rsi+rcx],0
    je .sto_write
    inc ecx
    jmp .sto_len
.sto_write:
    mov edx,1
    call SDL_RWwrite_abi
.sto_done:
    END
/* Append signed integer to rdi cursor, no CRT. */
st_int:
    test eax,eax
    jns .stint_positive
    mov byte ptr [rdi],45
    inc rdi
    neg eax
.stint_positive:
    sub rsp,16
    lea r8,[rsp+16]
    xor ecx,ecx
.stint_digit:
    xor edx,edx
    mov r9d,10
    div r9d
    add dl,48
    dec r8
    mov [r8],dl
    inc ecx
    test eax,eax
    jnz .stint_digit
.stint_copy:
    mov al,[r8]
    mov [rdi],al
    inc r8
    inc rdi
    loop .stint_copy
    add rsp,16
    ret
.macro ST_COL sym
    mov eax,[rip+\sym]
    call st_int
    mov byte ptr [rdi],44
    inc rdi
.endm
FN st_write
    cmp qword ptr [rip+st_file],0
    je .stw_done
    lea rdi,[rip+st_csv]
    ST_COL st_elapsed
    ST_COL st_mode
    ST_COL st_interval_ms
    ST_COL st_drops
    ST_COL st_resets
    ST_COL st_masses
    ST_COL pcount
    ST_COL st_fps
    ST_COL st_max
    ST_COL st_mean
    ST_COL st_cpu
    ST_COL st_ram
    ST_COL st_peak
    mov eax,[rip+st_private]
    call st_int
    mov byte ptr [rdi],10
    inc rdi
    lea rsi,[rip+st_csv]
    mov rcx,rdi
    sub rcx,rsi
    mov rdi,[rip+st_file]
    mov edx,1
    call SDL_RWwrite_abi
.stw_done:
    END
FN st_draw
    mov edi,0x160d1a
    call color
    RECT 25,237,430,100
    cmp dword ptr [rip+st_mode],2
    je .std_fill
    cmp dword ptr [rip+st_mode],3
    je .std_ramp
    cmp dword ptr [rip+st_mode],4
    je .std_pause
    LABEL 240,239,st_ready,1,0xffdf88
    jmp .std_common
.std_fill:
    LABEL 240,239,st_filling,1,0xffdf88
    jmp .std_common
.std_ramp:
    LABEL 240,239,st_ramping,1,0xffdf88
    jmp .std_common
.std_pause:
    LABEL 240,239,st_paused,1,0xffdf88
.std_common:
    mov eax,[rip+st_max]
    xor edx,edx
    mov ecx,1000
    div ecx
    mov r8d,eax
    mov eax,[rip+st_mean]
    xor edx,edx
    div ecx
    mov r9d,eax
    mov ecx,[rip+st_fps]
    lea rdi,[rip+st_line]
    mov esi,96
    lea rdx,[rip+st_fmt1]
    xor eax,eax
    call SDL_snprintf_abi
    LABEL 240,255,st_line,1,0xffe5ee
    cmp dword ptr [rip+st_cpu],0
    jl .std_na
    cmp dword ptr [rip+st_ram],0
    jl .std_na
    mov eax,[rip+st_cpu]
    xor edx,edx
    mov ecx,100
    div ecx
    mov r10d,eax
    mov eax,edx
    xor edx,edx
    mov ecx,10
    div ecx
    mov r8d,eax
    mov ecx,r10d
    mov r9d,[rip+st_ram]
    shr r9d,10
    lea rdi,[rip+st_line]
    mov esi,96
    lea rdx,[rip+st_fmt2]
    xor eax,eax
    call SDL_snprintf_abi
    LABEL 240,271,st_line,1,0xffe5ee
    jmp .std_count
.std_na:
    LABEL 240,271,st_unavailable,1,0xffe5ee
.std_count:
    lea rdi,[rip+st_line]
    mov esi,96
    lea rdx,[rip+st_fmt3]
    mov ecx,[rip+st_interval_ms]
    mov r8d,[rip+st_masses]
    mov r9d,[rip+pcount]
    xor eax,eax
    call SDL_snprintf_abi
    LABEL 240,287,st_line,1,0xffe5ee
    LABEL 240,303,st_keys,1,0xffdf88
    cmp qword ptr [rip+st_file],0
    jne .std_done
    LABEL 240,319,st_nofile,1,0xffa4c6
.std_done:
    END
/* Regression sends SDL events through the actual poll/dispatch path. */
.macro ST_PUSH type,sym,mods=0
    mov dword ptr [rip+event],\type
    mov byte ptr [rip+event+12],1
    mov byte ptr [rip+event+13],0
    mov dword ptr [rip+event+20],\sym
    mov dword ptr [rip+event+24],\mods
    lea rdi,[rip+event]
    call SDL_PushEvent_abi
    cmp eax,1
    jne .sttest_fail
.endm
.macro ST_CLICK type,x,y
    mov dword ptr [rip+event],\type
    mov dword ptr [rip+event+12],0
    mov dword ptr [rip+event+16],1
    mov dword ptr [rip+event+20],\x
    mov dword ptr [rip+event+24],\y
    lea rdi,[rip+event]
    call SDL_PushEvent_abi
    cmp eax,1
    jne .sttest_fail
.endm
FN st_test
    mov dword ptr [rip+menu_started],1
    mov dword ptr [rip+menu_active],1
    mov dword ptr [rip+running],1
    xor edi,edi
    call SDL_SetModState_abi
    call input
    mov dword ptr [rip+running],1
    ST_CLICK 0x401,240,190
    ST_CLICK 0x402,240,190
    ST_PUSH 0x300,116
    ST_PUSH 0x300,101
    ST_PUSH 0x300,115
    ST_PUSH 0x300,116
    call input
    cmp dword ptr [rip+st_mode],0
    jne .sttest_fail
    ST_PUSH 0x300,0x400000e1,1
    ST_CLICK 0x401,240,190
    ST_CLICK 0x402,240,190
    ST_PUSH 0x301,0x400000e1,0
    ST_PUSH 0x300,116
    ST_PUSH 0x300,101
    ST_PUSH 0x300,115
    ST_PUSH 0x300,116
    call input
    cmp dword ptr [rip+st_mode],1
    jne .sttest_fail
    cmp qword ptr [rip+st_file],0
    je .sttest_fail
    cmp dword ptr [rip+menu_active],0
    jne .sttest_fail
    call st_fill
    cmp dword ptr [rip+st_masses],48
    jne .sttest_fail
    cmp dword ptr [rip+pcount],800
    jb .sttest_fail
    cmp dword ptr [rip+pcount],PMAX
    ja .sttest_fail
    call physics
    call st_frame_start
    call render
    sub dword ptr [rip+st_sample],1000
    call st_frame_end
    cmp dword ptr [rip+st_frames],0
    jne .sttest_fail
#ifdef _WIN32
    cmp dword ptr [rip+st_ram],0
    jle .sttest_fail
#endif
    call st_ramp
    call st_tick
    cmp dword ptr [rip+st_drops],1
    jne .sttest_fail
    cmp dword ptr [rip+pcount],0
    je .sttest_fail
    xor edi,edi
    call st_interval
    cmp eax,1000
    jne .sttest_fail
    mov edi,5000
    call st_interval
    cmp eax,900
    jne .sttest_fail
    mov edi,50000
    call st_interval
    cmp eax,16
    jne .sttest_fail
    ST_PUSH 0x300,27
    call input
    cmp dword ptr [rip+st_mode],0
    jne .sttest_fail
    cmp qword ptr [rip+st_file],0
    jne .sttest_fail
    mov dword ptr [rip+menu_active],0
    xor eax,eax
    END
.sttest_fail:
    call st_finish
    mov eax,76
    END
