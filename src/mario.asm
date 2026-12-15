; ============================================================================
; mario.asm - Super Mario Engine, main program (Module 8 test build)
; Build:  nasm mario.asm -f bin -o mario.com
;
; The game loop is now paced by the timer interrupt (30 frames per second).
; A temporary bar at the top of the screen shows the level clock: it gets one
; pixel shorter every real second (300 pixels = 300 seconds) until the HUD
; (Module 13) replaces it.
;
; Debug keys (list them in the README):
;   R  reset the level            T  set the clock to 5 seconds
;   C  set the coin counter to 99 Esc exit to DOS
; ============================================================================

bits 16
org 0x0100

jmp start

    %include "consta~1.inc"         ; (rename to 8.3 names such as consts.inc)
    %include "data.inc"
    %include "video.inc"
    %include "level.inc"
    %include "sprite.inc"
    %include "sprdata.inc"
    %include "camera.inc"
    %include "buffer.inc"
    %include "keyboard.inc"
    %include "timer.inc"
    %include "physics.inc"
    %include "collis~1.inc"         ; (rename to 8.3 names such as collide.inc)
    %include "enemies.inc"
    %include "blocks.inc"

KEY_R               equ 13h         ; scan codes of the debug keys
KEY_T               equ 14h
KEY_C               equ 2Eh
CLOCK_BAR_COLOUR    equ 0Eh         ; yellow
CLOCK_BAR_HEIGHT    equ 4

start:
    ; ---- Set up segment registers and the stack -------------------------
    mov ax, cs
    mov ds, ax                      ; .COM program: every segment is the same
    mov es, ax
    mov ss, ax
    mov sp, 0FFFEh

    ; ---- Checks that can fail run in text mode first ---------------------
    call Validate_map
    call alloc_buffer               ; second segment for the frame buffer
    jnc .buffer_ok
    jmp .alloc_failed
.buffer_ok:

    ; ---- Graphics mode and palette ---------------------------------------
    mov ax, 0x0013                  ; VGA mode 13h
    int 0x10
    call set_sprite_palette         ; palette registers 32..48

    ; ---- Install the interrupt handlers (restored on every exit path) ----
    call install_keyboard
    call install_timer
    call clock_reset                ; 300 seconds, counting from now

    call reset_map
    call reset_view
    call reset_enemies
    call reset_mushrooms

; ---------------------------------------------------------------------------
; Frame loop (Section 5.13): wait for the tick, read keys, update, draw, show
; ---------------------------------------------------------------------------
.game_loop:
    call wait_for_tick              ; 1. one frame per timer tick (30 per second)

    ; Frames per second counter (temporary diagnostics, drawn as a red bar)
    inc word [fps_frames]
    mov ax, [timer_ticks]
    sub ax, [fps_last_tick]
    cmp ax, TICKS_PER_SECOND
    jb .fps_done
    mov ax, [fps_frames]
    mov [fps_shown], ax             ; frames counted during the last second
    mov word [fps_frames], 0
    mov ax, [timer_ticks]
    mov [fps_last_tick], ax
.fps_done:

    ; ---- 2. Keys from the keyboard interrupt table -----------------------
    cmp byte [key_state + KEY_ESCAPE], 0
    je .check_reset_key
    jmp ExitToDos
.check_reset_key:
    cmp byte [key_state + KEY_R], 0
    je .check_time_key
    call reset_level_now
.check_time_key:
    cmp byte [key_state + KEY_T], 0
    je .check_coin_key
    mov word [time_left], 5         ; debug: let the clock run out soon
    mov word [clock_sub_ticks], 0
.check_coin_key:
    cmp byte [key_state + KEY_C], 0
    je .run_physics
    mov word [coin_count], 99       ; debug: one more coin gives a life

    ; ---- 3-5. Mario, enemies, items --------------------------------------
.run_physics:
    call sync_input_keys
    call update_player_physics
    call move_hero_x
    call move_hero_y
    call handle_block_hit
    call collect_map_coins
    call update_enemies
    call update_mushrooms
    call resolve_hero_enemies
    call resolve_hero_mushrooms

    ; ---- 6. Clocks: invulnerability timer and the level clock ------------
    cmp byte [hero_invuln_timer], 0
    je .after_invuln
    dec byte [hero_invuln_timer]
.after_invuln:
    call update_clock               ; AX = seconds left
    test ax, ax
    jnz .time_left_ok
    mov byte [hero_died_flag], 1    ; clock reached 0: Mario dies (Section 5.10)
.time_left_ok:

    ; ---- 7. Death and flag pole (temporary until Modules 14-15) ----------
    call check_world_events
    cmp byte [hero_pit_died], 0
    jne .temp_reset_level
    cmp byte [hero_flag_touched], 0
    jne .temp_reset_level
    cmp byte [hero_died_flag], 0
    je .after_events
.temp_reset_level:
    call reset_level_now
.after_events:

    ; ---- 8. Camera -------------------------------------------------------
    call update_camera

    ; ---- 9. Draw everything into the off-screen frame buffer -------------
    mov al, [tile_colours + TILE_SKY]   ; clear to the sky colour: sky tiles are
    call clear_buffer                   ; skipped by drawLevel_scrolled (much faster)
    push es
    mov es, [frame_seg]             ; all drawing now goes to the buffer
    call drawLevel_scrolled
    push word 0                     ; the bottom 8 pixel rows stay black
    push word VIEW_HEIGHT
    push word SCREEN_WIDTH
    push word 8
    push word COLOR_BLACK
    call fill_rect
    pop es

    call draw_mushrooms
    call draw_enemies

    ; Temporary clock bar (one pixel per second) until the HUD exists
    push es
    mov es, [frame_seg]
    cmp word [time_left], 0
    je .no_clock_bar
    push word 0                     ; x
    push word 0                     ; y
    push word [time_left]           ; width = seconds left
    push word CLOCK_BAR_HEIGHT
    push word CLOCK_BAR_COLOUR
    call fill_rect
.no_clock_bar:
    mov ax, [fps_shown]             ; red bar: 8 pixels per frame per second
    shl ax, 3
    jz .no_fps_bar
    push word 0
    push word 6
    push ax
    push word 3
    push word 0Ch
    call fill_rect
.no_fps_bar:
    pop es

    ; Blink Mario on alternate frames while invulnerable
    test byte [hero_invuln_timer], 1
    jz .render_hero
    jmp .present_frame
.render_hero:
    push es
    mov es, [frame_seg]
    call get_hero_sprite            ; AX = sprite, DX = flags, BX = x adjustment
    add bx, [hero_x]
    sub bx, [camera_x]              ; screen x = world x - camera x
    push bx
    push word [hero_y]
    push ax
    push dx
    call drawsprite
    pop es

.present_frame:
    call present_buffer             ; 10. copy the frame to video memory
    jmp .game_loop

; ---------------------------------------------------------------------------
; Exit paths: every one restores the timer and the keyboard
; ---------------------------------------------------------------------------
.alloc_failed:
    call restore_timer
    call restore_keyboard
    mov ax, 0x0003
    int 0x10
    mov dx, msg_alloc_failed
    mov ah, 09h
    int 0x21
    mov ax, 0x4c01
    int 0x21

ExitToDos:
    call restore_timer              ; original INT 08h vector and 18.2 Hz rate
    call restore_keyboard           ; original INT 09h vector
    mov ax, 0x0003                  ; back to text mode
    int 0x10
    mov ax, 0x4c00
    int 0x21


; Name:      reset_level_now
; Purpose:   put the level back to its start (map, Mario, camera, enemies,
;            mushrooms, clock). Temporary: Module 15 splits this into
;            ResetLevel and NewGame.
; Inputs:    none
; Outputs:   level and clock restarted
; Registers: none changed
reset_level_now:
    call reset_map
    call reset_view
    call reset_enemies
    call reset_mushrooms
    call clock_reset
    ret