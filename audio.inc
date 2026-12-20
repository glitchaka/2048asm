/* All user-supplied effects compiled into read-only data. SDL queues native PCM. */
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
 .align 8
sfx_lengths: .long sfx0_end-sfx0,sfx1_end-sfx1,sfx2_end-sfx2,sfx3_end-sfx3,sfx4_end-sfx4
.bss
.align 8
audio_device: .zero 4
.align 8
audio_spec: .zero 32
.text
FN init_audio
    mov edi,0x10
    call SDL_InitSubSystem_abi
    test eax,eax
    js .iaudio_done
    mov dword ptr [rip+audio_spec],22050
    mov word ptr [rip+audio_spec+4],0x8010
    mov byte ptr [rip+audio_spec+6],1
    mov word ptr [rip+audio_spec+8],512
    xor edi,edi
    xor esi,esi
    lea rdx,[rip+audio_spec]
    xor ecx,ecx
    xor r8d,r8d
    call SDL_OpenAudioDevice_abi
    mov [rip+audio_device],eax
    test eax,eax
    jz .iaudio_done
    mov edi,eax
    xor esi,esi
    call SDL_PauseAudioDevice_abi
.iaudio_done:
    END
/* index 0 start, 1 power, 2 exit, 3 throw, 4 exhausted power. */
FN play_sound
    push r12
    sub rsp,8
    mov r12d,edi
    cmp edi,4
    ja .psound_done
    mov edi,[rip+audio_device]
    test edi,edi
    jz .psound_done
    /* Keep exit immediate, and bound queue latency for rapid input. */
    cmp r12d,2
    je .psound_clear
    call SDL_GetQueuedAudioSize_abi
    cmp eax,22050
    jb .psound_data
.psound_clear:
    mov edi,[rip+audio_device]
    call SDL_ClearQueuedAudio_abi
.psound_data:
    lea rsi,[rip+sfx0]
    cmp r12d,0
    je .psound_queue
    lea rsi,[rip+sfx1]
    cmp r12d,1
    je .psound_queue
    lea rsi,[rip+sfx2]
    cmp r12d,2
    je .psound_queue
    lea rsi,[rip+sfx3]
    cmp r12d,3
    je .psound_queue
    lea rsi,[rip+sfx4]
.psound_queue:
    lea rax,[rip+sfx_lengths]
    mov edx,[rax+r12*4]
    mov edi,[rip+audio_device]
    call SDL_QueueAudio_abi
.psound_done:
    add rsp,8
    pop r12
    END
FN close_audio
    cmp dword ptr [rip+audio_device],0
    je .ca_done
    cmp dword ptr [rip+selftest],0
    jne .ca_close
    /* Allow the short exit sample to finish. Upper bound avoids a stuck device. */
    mov edi,220
    call SDL_Delay_abi
.ca_close:
    mov edi,[rip+audio_device]
    call SDL_CloseAudioDevice_abi
    mov dword ptr [rip+audio_device],0
.ca_done:
    END
FN test_audio
    cmp dword ptr [rip+audio_device],0
    je .ta_fail
    mov edi,[rip+audio_device]
    mov esi,1
    call SDL_PauseAudioDevice_abi
    mov edi,[rip+audio_device]
    call SDL_ClearQueuedAudio_abi
    xor edi,edi
    call play_sound
    mov edi,[rip+audio_device]
    call SDL_GetQueuedAudioSize_abi
    cmp eax,[rip+sfx_lengths]
    jne .ta_fail
    mov edi,1
    call play_sound
    mov edi,3
    call play_sound
    mov edi,4
    call play_sound
    mov edi,2
    call play_sound
    mov edi,[rip+audio_device]
    call SDL_GetQueuedAudioSize_abi
    cmp eax,[rip+sfx_lengths+8]
    jne .ta_fail
    mov edi,[rip+audio_device]
    call SDL_ClearQueuedAudio_abi
    mov edi,[rip+audio_device]
    xor esi,esi
    call SDL_PauseAudioDevice_abi
    xor eax,eax
    END
.ta_fail: mov eax,72; END
