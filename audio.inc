/* Embedded PCM effects and compressed music. SDL_mixer mixes and streams
 * the MP3 from read-only executable memory. No working-directory paths. */
.section .rodata
.align 16
sfx0: .incbin "audio/0.pcm"
sfx0_end:
sfx1: .incbin "audio/1.pcm"
sfx1_end:
sfx2: .incbin "audio/2.pcm"
sfx2_end:
sfx3: .incbin "audio/3.pcm"
sfx3_end:
sfx4: .incbin "audio/4.pcm"
sfx4_end:
.align 4
sfx_lengths: .long sfx0_end-sfx0,sfx1_end-sfx1,sfx2_end-sfx2,sfx3_end-sfx3,sfx4_end-sfx4
sfx_offsets: .long 0,sfx1-sfx0,sfx2-sfx0,sfx3-sfx0,sfx4-sfx0
.align 16
music_data: .incbin "audio/background.mp3"
music_end:
.equ MUSIC_BYTES,music_end-music_data
.bss
.align 8
music_handle: .zero 8
sfx_chunks: .zero 40
mixer_open: .zero 4
mixer_initialized: .zero 4
.text
FN init_audio
    push r12
    sub rsp,8
    mov edi,0x10
    call SDL_InitSubSystem_abi
    test eax,eax
    js .ia_done
    mov edi,8 /* MIX_INIT_MP3 */
    call Mix_Init_abi
    mov dword ptr [rip+mixer_initialized],1
    test eax,8
    jz .ia_done
    mov edi,22050
    mov esi,0x8010 /* AUDIO_S16LSB */
    mov edx,1
    mov ecx,512
    xor r8d,r8d
    xor r9d,r9d /* no format changes for embedded raw effects */
    call Mix_OpenAudioDevice_abi
    test eax,eax
    js .ia_done
    mov dword ptr [rip+mixer_open],1
    mov edi,8
    call Mix_AllocateChannels_abi
    xor r12d,r12d
.ia_chunks:
    lea rax,[rip+sfx_offsets]
    mov eax,[rax+r12*4]
    lea rdi,[rip+sfx0]
    add rdi,rax
    lea rax,[rip+sfx_lengths]
    mov esi,[rax+r12*4]
    call Mix_QuickLoad_RAW_abi
    lea rdx,[rip+sfx_chunks]
    mov [rdx+r12*8],rax
    inc r12d
    cmp r12d,5
    jl .ia_chunks
    lea rdi,[rip+music_data]
    mov esi,OFFSET MUSIC_BYTES /* immediate in GAS and LLVM COFF; never dereference the length */
    call SDL_RWFromConstMem_abi
    test rax,rax
    jz .ia_done
    mov rdi,rax
    mov esi,1 /* music owns the RWops */
    call Mix_LoadMUS_RW_abi
    mov [rip+music_handle],rax
    test rax,rax
    jz .ia_done
    mov edi,32 /* 25 percent, effects stay at full volume */
    call Mix_VolumeMusic_abi
    mov rdi,[rip+music_handle]
    mov esi,-1 /* loop, including menu and between rounds */
    call Mix_PlayMusic_abi
.ia_done:
    add rsp,8
    pop r12
    END
/* 0 start, 1 power, 2 exit, 3 throw, 4 exhausted power. */
FN play_sound
    push r12
    sub rsp,8
    mov r12d,edi
    cmp edi,4
    ja .ps_fail
    cmp dword ptr [rip+mixer_open],1
    jne .ps_fail
    lea rax,[rip+sfx_chunks]
    cmp qword ptr [rax+r12*8],0
    je .ps_fail
    cmp r12d,2
    jne .ps_play
    call Mix_HaltMusic_abi
    mov edi,-1
    call Mix_HaltChannel_abi
.ps_play:
    lea rax,[rip+sfx_chunks]
    mov rsi,[rax+r12*8]
    mov edi,-1
    xor edx,edx
    mov ecx,-1
    call Mix_PlayChannelTimed_abi
    jmp .ps_done
.ps_fail:
    mov eax,-1
.ps_done:
    add rsp,8
    pop r12
    END
FN close_audio
    push r12
    sub rsp,8
    cmp dword ptr [rip+mixer_open],0
    je .ca_quit
    cmp dword ptr [rip+selftest],0
    jne .ca_halt
    mov edi,220
    call SDL_Delay_abi
.ca_halt:
    call Mix_HaltMusic_abi
    mov edi,-1
    call Mix_HaltChannel_abi
    mov rdi,[rip+music_handle]
    test rdi,rdi
    jz .ca_chunks_init
    call Mix_FreeMusic_abi
    mov qword ptr [rip+music_handle],0
.ca_chunks_init:
    xor r12d,r12d
.ca_chunks:
    lea rax,[rip+sfx_chunks]
    mov rdi,[rax+r12*8]
    test rdi,rdi
    jz .ca_next
    call Mix_FreeChunk_abi
    lea rax,[rip+sfx_chunks]
    mov qword ptr [rax+r12*8],0
.ca_next:
    inc r12d
    cmp r12d,5
    jl .ca_chunks
    call Mix_CloseAudio_abi
    mov dword ptr [rip+mixer_open],0
.ca_quit:
    cmp dword ptr [rip+mixer_initialized],0
    je .ca_done
    call Mix_Quit_abi
    mov dword ptr [rip+mixer_initialized],0
.ca_done:
    add rsp,8
    pop r12
    END
FN test_audio
    cmp dword ptr [rip+mixer_open],1
    jne .ta_fail
    cmp qword ptr [rip+music_handle],0
    je .ta_fail
    call Mix_PlayingMusic_abi
    test eax,eax
    jz .ta_fail
    xor edi,edi
    call play_sound
    test eax,eax
    js .ta_fail
    mov edi,1
    call play_sound
    test eax,eax
    js .ta_fail
    mov edi,3
    call play_sound
    test eax,eax
    js .ta_fail
    mov edi,4
    call play_sound
    test eax,eax
    js .ta_fail
    call Mix_PlayingMusic_abi
    test eax,eax
    jz .ta_fail
    mov edi,2
    call play_sound
    test eax,eax
    js .ta_fail
    call Mix_PlayingMusic_abi
    test eax,eax
    jnz .ta_fail
    mov edi,-1
    call Mix_HaltChannel_abi
    mov rdi,[rip+music_handle]
    mov esi,-1
    call Mix_PlayMusic_abi
    test eax,eax
    jnz .ta_fail
    xor eax,eax
    END
.ta_fail: mov eax,72; END
