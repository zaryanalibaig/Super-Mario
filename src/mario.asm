bits 16
org 0x0100

jmp start

    %include "consta~1.inc"
    %include "data.inc"
    %include "video.inc"
    %include "level.inc"
    %include "sprite.inc"
    %include "camera.inc"
    %include "buffer.inc"
    %include "keyboard.inc"
    %include "physics.inc"
    %include "collis~1.inc"
    %include "enemies.inc"

start:
    ; Initialize segment registers.
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0FFFEh

    call Validate_map
    mov ax, 0x0013              ; VGA mode 13h
    int 0x10

    ; --- Module 7 + Module 9 interactive loop (boots straight into level) ---
    call alloc_buffer
    jnc .buffer_ok
    jmp .alloc_failed
.buffer_ok:

    call install_keyboard
    call reset_map
    call reset_view
    call reset_enemies

.physics_test_loop:
    ; 1. Pace loop at ~35 FPS (two 70 Hz VGA vertical retraces = ~28.5 ms/frame)
    call wait_retrace
    call wait_retrace

    ; 2. Read real-time multi-key state from INT 09h key_state table
    cmp byte [key_state + KEY_ESCAPE], 0
    je .check_reset_key
    jmp ExitToDos
.check_reset_key:
    cmp byte [key_state + 13h], 0   ; R key
    je .run_physics
    call reset_view
    call reset_enemies

.run_physics:
    call sync_input_keys
    call update_player_physics
    call move_hero_x
    call move_hero_y
    call update_enemies
    call resolve_hero_enemies

    cmp byte [hero_invuln_timer], 0
    je .after_invuln
    dec byte [hero_invuln_timer]
.after_invuln:

    call check_world_events

    ; Temporary death/win reset until Modules 14-15 Death/Win states are added
    cmp byte [hero_pit_died], 0
    jne .temp_reset_level
    cmp byte [hero_flag_touched], 0
    jne .temp_reset_level
    cmp byte [hero_died_flag], 0
    je .after_events
.temp_reset_level:
    call reset_map
    call reset_view
    call reset_enemies
.after_events:

    call update_camera

    ; 3. Render into off-screen frame buffer and present
    mov al, COLOR_BLACK
    call clear_buffer
    push es
    mov es, [frame_seg]
    call drawLevel_scrolled
    pop es
    call draw_enemies

    ; Blink Mario on alternate frames while invulnerable
    test byte [hero_invuln_timer], 1
    jnz .present_frame

    push es
    mov es, [frame_seg]
    mov ax, [hero_x]
    sub ax, [camera_x]
    push ax                         ; screen x
    push word [hero_y]              ; screen y
    push word hero_stand1           ; sprite
    push word [hero_face]           ; flags (mirror bit 0)
    call drawsprite
    pop es

.present_frame:
    call present_buffer
    jmp .physics_test_loop

.alloc_failed:
    call restore_keyboard
    mov ax, 0x0003
    int 0x10
    mov dx, msg_alloc_failed
    mov ah, 09h
    int 0x21
    mov ax, 0x4c01
    int 0x21

ExitToDos:
    call restore_keyboard
    mov ax, 0x0003
    int 0x10

    mov ax, 0x4c00
    int 0x21


; Preserved Module 2 & 3 startup verification routine (call if needed)
run_legacy_tests:
    mov ax, 0xA000
    mov es, ax
    xor si, si                  ; SI = colour number 0..15
    mov bx, 64                  ; BX = x of the first stripe
colour_test_loop:
    push bx                     ; x
    push word 80                ; y
    push word 12                ; width
    push word 40                ; height
    push si                     ; colour = stripe number
    call fill_rect
    add bx, 12                  ; next stripe to the right
    inc si
    cmp si, 16
    jb colour_test_loop

    mov ah, 0
    int 0x16                    ; wait for a key

    mov ax, 0x0013
    int 0x10
    mov ax, 0xA000
    mov es, ax

    call reset_map
    mov byte [working_map+ 6*60 +45],5 ; changed the working map for testing 
    
    push word 40
    call drawLevel
    ; Wait for a key
    mov ah, 0
    int 0x16

    call reset_map
    push word 40
    call drawLevel


    ; Wait for a key
    mov ah, 0
    int 0x16
    ret