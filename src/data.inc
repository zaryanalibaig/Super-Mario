; HERO DATA
mario_x             dw 32
mario_y             dw 144

mario_velocity_x    dw 0
mario_velocity_y    dw 0

mario_health        db STARTING_HEALTH
mario_lives         db STARTING_LIVES

mario_direction     db 1
mario_is_jumping    db 0

; ENEMY DATA

enemy_count         db 0

; SCORE DATA

game_score          dd 0
coin_count          dw 0

; CLOCK DATA

game_time           dw STARTING_TIME

; INPUT DATA

key_left_pressed    db 0
key_right_pressed   db 0
key_jump_pressed    db 0
key_run_pressed     db 0

; GAME STATE

game_state          db 0
game_running        db 1


frame_seg           dw 0                ; segment of the frame buffer (set by alloc_buffer)
msg_alloc_failed    db 'Frame buffer allocation failed.', 13, 10, '$'


camera_x        dw 0                ; world x of the left edge of the screen
hero_x          dw HERO_START_X     ; Mario's WORLD x (whole pixels, high word of 16.8)
hero_x_frac     db 0                ; Mario's WORLD x fraction (1/256 px)
hero_y          dw HERO_START_Y     ; Mario's WORLD y (whole pixels, high word of 16.8)
hero_y_frac     db 0                ; Mario's WORLD y fraction (1/256 px)
hero_vx         dw 0                ; horizontal velocity (signed 8.8 fixed point)
hero_vy         dw 0                ; vertical velocity (signed 8.8 fixed point)
hero_face       dw 0                ; 0 = facing right, 1 = facing left
hero_prev_y_feet dw HERO_START_Y + HERO_SMALL_H ; previous frame bottom Y (stomp check)
hero_on_ground  db 1                ; 1 = standing on solid ground, 0 = airborne
hero_form       db HERO_FORM_SMALL  ; 0 = Small Mario (16x16), 1 = Super Mario (16x32)
hero_invuln_timer db 0              ; invulnerability frames remaining after hit
hero_stomp_chain db 0               ; consecutive stomps without touching ground
hero_jump_lock  db 0                ; 1 = Space already triggered jump until released

; Temporary test loop state (used until Phase 3 INT 09h / INT 08h are added)
temp_last_tick  dw 0
temp_hold_jump  db 0

; KEYBOARD INTERRUPT DATA (Module 7)
old_int09_off   dw 0
old_int09_seg   dw 0
key_state       times 128 db 0

; COLLISION EVENT DATA (Module 10)
hero_hit_block_flag db 0            ; 1 if head hit a solid block from below this frame
hero_hit_block_col  dw 0            ; map column of block hit from below
hero_hit_block_row  dw 0            ; map row of block hit from below
hero_pit_died       db 0            ; 1 if Mario fell below VIEW_HEIGHT (192)
hero_flag_touched   db 0            ; 1 if Mario overlapped TILE_FLAG_POLE
hero_flag_points    dw 0            ; points earned for flagpole contact height

; ENEMY & SHELL DATA (Module 11)
hero_died_flag      db 0            ; 1 if Mario was killed by an enemy this frame

; Enemy record layout (16 bytes = ENEMY_REC_SIZE):
ENEMY_TYPE          equ 0           ; db: ENEMY_NONE / ENEMY_GOOMBA / ENEMY_KOOPA
ENEMY_STATE         equ 1           ; db: ESTATE_*
ENEMY_X             equ 2           ; dw: world X (whole pixels)
ENEMY_X_FRAC        equ 4           ; db: world X fraction (1/256 px)
ENEMY_DIR           equ 5           ; db: DIR_RIGHT (0) or DIR_LEFT (1)
ENEMY_Y             equ 6           ; dw: world Y (whole pixels)
ENEMY_Y_FRAC        equ 8           ; db: world Y fraction (1/256 px)
ENEMY_GRACE         equ 9           ; db: frames remaining where shell ignores Mario
ENEMY_VY            equ 10          ; dw: vertical velocity (signed 8.8)
ENEMY_SPEED         equ 12          ; dw: horizontal speed magnitude (unsigned 8.8)
ENEMY_TIMER         equ 14          ; dw: flat Goomba countdown timer

enemies_table:      times (MAX_ENEMIES * ENEMY_REC_SIZE) db 0

; Initial enemy placements (4 Goombas, 2 Koopas; ground top is Y = 144)
; Format: db type, state | dw x | db x_frac, dir | dw y | db y_frac, grace | dw vy, speed, timer
initial_enemies:
    ; 1. Goomba at col 10 (x=160) walking left
    db ENEMY_GOOMBA, ESTATE_SLEEP
    dw 160
    db 0, DIR_LEFT
    dw 144
    db 0, 0
    dw 0, GOOMBA_SPEED, 0

    ; 2. Goomba at col 14 (x=224) walking left (pairs with #1 for stomp chain)
    db ENEMY_GOOMBA, ESTATE_SLEEP
    dw 224
    db 0, DIR_LEFT
    dw 144
    db 0, 0
    dw 0, GOOMBA_SPEED, 0

    ; 3. Goomba at col 21 (x=336) walking right (walks off Pit 1 ledge at col 24)
    db ENEMY_GOOMBA, ESTATE_SLEEP
    dw 336
    db 0, DIR_RIGHT
    dw 144
    db 0, 0
    dw 0, GOOMBA_SPEED, 0

    ; 4. Koopa at col 36 (x=576) walking left
    db ENEMY_KOOPA, ESTATE_SLEEP
    dw 576
    db 0, DIR_LEFT
    dw 144
    db 0, 0
    dw 0, KOOPA_SPEED, 0

    ; 5. Goomba at col 39 (x=624) walking left (target for kicked Koopa shell)
    db ENEMY_GOOMBA, ESTATE_SLEEP
    dw 624
    db 0, DIR_LEFT
    dw 144
    db 0, 0
    dw 0, GOOMBA_SPEED, 0

    ; 6. Koopa at col 48 (x=768) walking left (turns at Pit 2 and stairs)
    db ENEMY_KOOPA, ESTATE_SLEEP
    dw 768
    db 0, DIR_LEFT
    dw 144
    db 0, 0
    dw 0, KOOPA_SPEED, 0

    ; Slots 7-8 unused
    times (2 * ENEMY_REC_SIZE) db 0

stomp_points_table:
    dw 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000

; MUSHROOM POWER-UP DATA (Module 12)
MUSH_ACTIVE         equ 0           ; db: 0 = inactive, 1 = active
MUSH_DIR            equ 1           ; db: DIR_RIGHT (0) or DIR_LEFT (1)
MUSH_X              equ 2           ; dw: world X (whole pixels)
MUSH_X_FRAC         equ 4           ; db: world X fraction
MUSH_Y_FRAC         equ 5           ; db: world Y fraction
MUSH_Y              equ 6           ; dw: world Y (whole pixels)
MUSH_VY             equ 8           ; dw: vertical velocity (signed 8.8)

mushrooms_table:    times (MAX_MUSHROOMS * MUSH_REC_SIZE) db 0

popup_coin_timer    db 0            ; frames remaining for ?-block pop-up coin
popup_coin_x        dw 0            ; world X of pop-up coin
popup_coin_y        dw 0            ; world Y of pop-up coin

; GAME STATE MACHINE & SCREEN DATA (Module 14)
title_selection     db 0            ; 0 = START GAME, 1 = EXIT
state_timer         dw 0            ; frame countdown for DYING / LIFE_LOST / WIN_SEQ
death_is_pit        db 0            ; 1 if pit death (skip upward hop)
win_time_bonus      dw 0            ; time_left * 50 displayed on Level Complete
win_pre_score       dd 0            ; score before time bonus

; Edge-triggered key states for menus and state transitions
prev_key_up         db 0
prev_key_down       db 0
prev_key_enter      db 0
prev_key_esc        db 0
prev_key_p          db 0

edge_up             db 0
edge_down           db 0
edge_enter          db 0
edge_esc            db 0
edge_p              db 0

LEVEL_PIXEL_WIDTH   equ LEVEL_WIDTH * TILE_WIDTH
MAX_CAMERA_X        equ LEVEL_PIXEL_WIDTH - SCREEN_WIDTH
WORLD_MAX_X         equ LEVEL_PIXEL_WIDTH - 16
CAMERA_FOLLOW_X     equ 160
HERO_START_X        equ 32

hero_anim_timer db 0  ; frame counter for run animation

old_int08           dd 0            ; original timer vector (offset, then segment)
timer_installed     dw 0            ; 1 while our handler is installed
timer_ticks         dw 0            ; incremented 30 times a second by timer_isr
bios_acc            dw 0            ; running total of timer counts (for chaining)
clock_last_tick     dw 0            ; timer_ticks at the last update_clock
clock_sub_ticks     dw 0            ; ticks counted towards the next second
time_left           dw CLOCK_START_TIME ; level clock in seconds
frame_last_tick     dw 0            ; timer_ticks of the previous frame (wait_for_tick)
