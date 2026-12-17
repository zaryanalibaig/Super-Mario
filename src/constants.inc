; Screen Dimensions
SCREEN_WIDTH       equ 320
SCREEN_HEIGHT      equ 200

VIEW_HEIGHT     equ 192         ; 12 rows * 16 px; the bottom 8 rows stay black

; Tile dimensions
TILE_WIDTH         equ 16
TILE_HEIGHT        equ 16

; Level dimensions
LEVEL_WIDTH        equ 60
LEVEL_HEIGHT       equ 12
LEVEL_SIZE   equ LEVEL_WIDTH * LEVEL_HEIGHT

; Visible tile grid
VISIBLE_COLUMNS    equ 20
VISIBLE_ROWS       equ 12

; Video memory
VIDEO_SEGMENT      equ 0A000h

; Mario properties
STARTING_LIVES     equ 3
STARTING_HEALTH    equ 1

; Game limits
STARTING_TIME      equ 300
MAX_LIVES          equ 99
MAX_SCORE          equ 999999

; Keyboard scan codes
KEY_LEFT           equ 4Bh
KEY_RIGHT          equ 4Dh
KEY_UP             equ 48h
KEY_DOWN           equ 50h
KEY_SPACE          equ 39h
KEY_SHIFT          equ 2Ah
KEY_ESCAPE         equ 01h
KEY_ENTER          equ 1Ch
KEY_PAUSE equ 19h

; VGA palette indices
COLOR_BLACK        equ 0
COLOR_BLUE         equ 1
COLOR_GREEN        equ 2
COLOR_RED          equ 4
COLOR_BROWN        equ 6
COLOR_WHITE        equ 15

; Tile codes
TILE_SKY	equ 0 	
TILE_GROUND	equ 1
TILE_BRICK	equ 2
TILE_QUESTION_COIN equ 3
TILE_QUESTION_MUSHROOM	equ 4
TILE_EMPTY_BLOCK equ 5
TILE_PIPE_TOP_LEFT equ 6
TILE_PIPE_TOP_RIGHT equ 7
TILE_PIPE_BODY_LEFT equ 8
TILE_PIPE_BODY_RIGHT equ 9
TILE_STAIR equ 10
TILE_COIN equ 11
TILE_FLAG_POLE equ 12

tile_colours:
    db 0x0B    ; 0  sky
    db 0x06    ; 1  ground
    db 0x06    ; 2  brick
    db 0x0E    ; 3  ? block (coin)
    db 0x0A    ; 4  ? block (mushroom)
    db 0x08    ; 5  empty block
    db 0x02    ; 6  pipe top-left
    db 0x02    ; 7  pipe top-right
    db 0x02    ; 8  pipe body-left
    db 0x02    ; 9  pipe body-right
    db 0x06    ; 10 stair block
    db 0x0E    ; 11 coin
    db 0x0F    ; 12 flag pole


test_colours:
    db 9        ; sky
    db 2        ; ground top (green)
    db 6        ; ground body (brown)
    db 4        ; brick
    db 10       ; pipe
    db 12       ; Mario hat/shirt
    db 14       ; coin / HUD text
    db 6        ; Goomba
    db 2        ; Koopa
    db 12       ; mushroom cap
    db 15       ; text / mushroom spots
    db 0        ; HUD background
    db 7        ; stair block
    db 8        ; empty block
    db 13       ; spare
    db 1        ; spare


BUFFER_PARAGRAPHS   equ 0FA0h       ; 4000 paragraphs * 16 = 64,000 bytes
PROGRAM_PARAGRAPHS  equ 1000h       ; 4096 paragraphs = 64 KB kept for the .COM
BUFFER_WORDS        equ 32000       ; 64,000 bytes / 2 (STOSW and MOVSW use words)
MAX_HERO_X          equ 304         ; 320 - 16: rightmost position that fits

; Hero forms and hitbox dimensions
HERO_START_Y        equ 144         ; Row 9 * 16 (ground is rows 10 and 11)
HERO_FORM_SMALL     equ 0
HERO_FORM_SUPER     equ 1
HERO_HITBOX_W       equ 12
HERO_SMALL_H        equ 16
HERO_SUPER_H        equ 32

WALK_ACCEL          equ 0020h
BRAKE_ACCEL         equ 0030h
FRICTION            equ 0010h 
MAX_WALK_SPEED      equ 0180h 
MAX_RUN_SPEED       equ 0280h 
GRAVITY             equ 0040h 
JUMP_START_SPEED    equ 0FA80h
JUMP_CUTOFF_SPEED   equ 0FE00h 
MAX_FALL_SPEED      equ 0400h
STOMP_BOUNCE_SPEED  equ 0FD00h 

; Hero hitbox and collision constants
HERO_HITBOX_OX      equ 2           ; horizontal offset of 12 px hitbox inside 16 px sprite

; Enemy & shell constants (Module 11)
MAX_ENEMIES         equ 8
ENEMY_REC_SIZE      equ 16
ENEMY_W             equ 16
ENEMY_H             equ 16

ENEMY_NONE          equ 0
ENEMY_GOOMBA        equ 1
ENEMY_KOOPA         equ 2

ESTATE_DEAD         equ 0
ESTATE_SLEEP        equ 1
ESTATE_WALK         equ 2
ESTATE_FLAT         equ 3
ESTATE_SHELL_IDLE   equ 4
ESTATE_SHELL_SLIDE  equ 5

DIR_RIGHT           equ 0
DIR_LEFT            equ 1

GOOMBA_SPEED        equ 0080h       ; 0.5 px/frame
KOOPA_SPEED         equ 00C0h       ; 0.75 px/frame
SHELL_SLIDE_SPEED   equ 0300h       ; 3.0 px/frame

FLAT_GOOMBA_FRAMES  equ 30         ; ~1 s at 35 FPS
SHELL_GRACE_FRAMES  equ 8           ; frames shell ignores Mario after kick
INVULN_FRAMES       equ 60         ; ~2 s invulnerability at 35 FPS

; Blocks & Power-ups constants (Module 12)
MUSHROOM_SPEED      equ 0100h       ; 1.0 px/frame
MAX_MUSHROOMS       equ 4
MUSH_REC_SIZE       equ 12

; Game states (Module 14)
STATE_TITLE         equ 0
STATE_PLAYING       equ 1
STATE_PAUSED        equ 2
STATE_DYING         equ 3
STATE_LIFE_LOST     equ 4
STATE_WIN_SEQ       equ 5
STATE_LEVEL_COMPLETE equ 6
STATE_GAME_OVER     equ 7
STATE_EXIT          equ 8

DYING_FRAMES        equ 45          ; ~1.5 s at 30 FPS
LIFE_LOST_FRAMES    equ 60          ; ~2.0 s at 30 FPS
WIN_SLIDE_FRAMES    equ 30          ; ~1.0 s slide down flagpole
WIN_WALK_FRAMES     equ 30          ; ~1.0 s walk to castle
DEATH_HOP_VY        equ 0FB80h      ; -4.5 px/frame upward hop (~48 px)

; Flagpole zone scores
FLAG_SCORE_TOP      equ 5000        ; rows 2-3
FLAG_SCORE_4        equ 2000        ; row 4
FLAG_SCORE_5        equ 800         ; row 5
FLAG_SCORE_6_7      equ 400         ; rows 6-7
FLAG_SCORE_BOT      equ 100         ; row 8+

; Tile solidness table indexed by tile code (0..12)
; 0 = non-solid (sky, coin, flag pole), 1 = solid
tile_solid:
    db 0    ; 0  sky
    db 1    ; 1  ground
    db 1    ; 2  brick
    db 1    ; 3  ? block (coin)
    db 1    ; 4  ? block (mushroom)
    db 1    ; 5  empty block
    db 1    ; 6  pipe top-left
    db 1    ; 7  pipe top-right
    db 1    ; 8  pipe body-left
    db 1    ; 9  pipe body-right
    db 1    ; 10 stair block
    db 0    ; 11 coin
    db 0    ; 12 flag pole
