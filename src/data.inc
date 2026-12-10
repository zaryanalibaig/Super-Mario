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

LEVEL_PIXEL_WIDTH   equ LEVEL_WIDTH * TILE_WIDTH
MAX_CAMERA_X        equ LEVEL_PIXEL_WIDTH - SCREEN_WIDTH
WORLD_MAX_X         equ LEVEL_PIXEL_WIDTH - 16
CAMERA_FOLLOW_X     equ 160
HERO_START_X        equ 32

hero_anim_timer db 0  ; frame counter for run animation
