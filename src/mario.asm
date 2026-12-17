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
    %include "hud.inc"
    %include "enemies.inc"
    %include "blocks.inc"
    %include "states.inc"

KEY_R               equ 13h         ; scan codes of the debug keys
KEY_T               equ 14h
KEY_C               equ 2Eh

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

    mov byte [game_state], STATE_TITLE
    mov byte [game_running], 1
    call NewGame

; ---------------------------------------------------------------------------
; Main Loop (Module 14): paced at 30 Hz, dispatched by game_state jump table
; ---------------------------------------------------------------------------
.game_loop:
    call wait_for_tick              ; 1. one frame per timer tick (30 per second)
    call run_state_machine
    cmp byte [game_running], 0
    jne .game_loop

    jmp ExitToDos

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