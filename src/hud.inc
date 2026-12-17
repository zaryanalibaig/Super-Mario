; =============================================================================
; Module 13: Score, Health, Lives and HUD
; =============================================================================

HUD_HEIGHT          equ 16          ; top 16 pixels (map row 0)
HUD_BG_COLOR        equ 0           ; black
HUD_BORDER_COLOR    equ 8           ; dark grey bottom divider
HUD_LABEL_COLOR     equ 14          ; yellow labels (SCORE, COINS, ...)
HUD_VALUE_COLOR     equ 15          ; bright white values
HUD_WARN_COLOR      equ 12          ; bright red when time < 100
HEART_FILL_COLOR    equ 4           ; red filled heart
HEART_SHINE_COLOR   equ 15          ; white highlight pixel
HEART_EMPTY_COLOR   equ 8           ; dark grey empty heart

; Name:      AddScore / add_score
; Purpose:   Add 16-bit points to 32-bit game_score using ADD/ADC and clamp
;            to MAX_SCORE (999,999 = 000F423Fh).
; Inputs:    stack: [bp+4] = points (word, unsigned)
; Outputs:   updates 32-bit game_score
; Registers: none changed
AddScore:
add_score:
    push bp
    mov bp, sp
    push ax
    push dx

    mov ax, [bp+4]
    add [game_score], ax
    adc word [game_score + 2], 0

    ; Clamp to 999,999 (000Fh : 423Fh)
    mov dx, [game_score + 2]
    cmp dx, 000Fh
    jb .done
    ja .clamp
    cmp word [game_score], 423Fh
    jbe .done
.clamp:
    mov word [game_score], 423Fh
    mov word [game_score + 2], 000Fh

.done:
    pop dx
    pop ax
    pop bp
    ret 2


; Name:      reset_hud_stats
; Purpose:   Reset score, coins, lives, and health for a brand-new game.
; Inputs:    none
; Outputs:   game_score = 0, coin_count = 0, mario_lives = STARTING_LIVES,
;            mario_health = STARTING_HEALTH
; Registers: none changed
reset_hud_stats:
    mov word [game_score], 0
    mov word [game_score + 2], 0
    mov word [coin_count], 0
    mov byte [mario_lives], STARTING_LIVES
    mov byte [mario_health], STARTING_HEALTH
    ret


; Name:      draw_char
; Purpose:   Draw one 5x7 bitmap character into ES (frame buffer) at (x, y).
; Inputs:    stack: [bp+10]=x, [bp+8]=y, [bp+6]=ascii char, [bp+4]=colour
;            ES = destination segment
; Outputs:   none
; Registers: none changed
draw_char:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov al, [bp+6]
    call .map_glyph                 ; SI = pointer to 7-byte glyph

    ; DI = y * 320 + x
    mov ax, [bp+8]
    mov di, ax
    shl ax, 8
    shl di, 6
    add di, ax
    add di, [bp+10]

    mov dl, [bp+4]                  ; DL = foreground colour
    mov cx, 7                       ; 7 rows

.row_loop:
    mov al, [si]                    ; 5-bit row mask (bits 4..0)
    inc si
    mov bl, 10h                     ; bit mask starting at bit 4
    push di

.col_loop:
    test al, bl
    jz .skip_px
    mov [es:di], dl
.skip_px:
    inc di
    shr bl, 1
    jnz .col_loop

    pop di
    add di, SCREEN_WIDTH
    dec cx
    jnz .row_loop

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 8

; Helper: map ASCII char in AL -> glyph address in SI
.map_glyph:
    cmp al, '0'
    jb .check_special
    cmp al, '9'
    jbe .digit
    cmp al, 'x'
    je .lower_x
    cmp al, 'a'
    jb .check_upper
    cmp al, 'z'
    ja .space
    sub al, 32                      ; convert a..z to A..Z
.check_upper:
    cmp al, 'A'
    jb .check_special
    cmp al, 'Z'
    jbe .upper
.check_special:
    cmp al, '-'
    je .dash
    cmp al, ':'
    je .colon
    cmp al, '!'
    je .bang
    cmp al, '>'
    je .gt
    cmp al, '='
    je .eq
    cmp al, '+'
    je .plus
    cmp al, '/'
    je .slash
.space:
    mov si, font_5x7 + (36 * 7)
    ret
.digit:
    sub al, '0'
    jmp .calc_offset
.upper:
    sub al, 'A' - 10
    jmp .calc_offset
.dash:
    mov al, 37
    jmp .calc_offset
.lower_x:
    mov al, 38
    jmp .calc_offset
.bang:
    mov al, 39
    jmp .calc_offset
.colon:
    mov al, 40
    jmp .calc_offset
.gt:
    mov al, 41
    jmp .calc_offset
.eq:
    mov al, 42
    jmp .calc_offset
.plus:
    mov al, 43
    jmp .calc_offset
.slash:
    mov al, 44
.calc_offset:
    xor ah, ah
    mov bx, 7
    push dx
    mul bx
    pop dx
    mov si, font_5x7
    add si, ax
    ret


; Name:      draw_text
; Purpose:   Draw a null-terminated ASCII string at (x, y) with 6 px spacing.
; Inputs:    stack: [bp+10]=x, [bp+8]=y, [bp+6]=string ptr, [bp+4]=colour
;            ES = destination segment
; Outputs:   none
; Registers: none changed
draw_text:
    push bp
    mov bp, sp
    push ax
    push bx
    push si

    mov bx, [bp+10]                 ; current X
    mov si, [bp+6]                  ; string pointer

.char_loop:
    mov al, [si]
    test al, al
    jz .done
    xor ah, ah
    push bx
    push word [bp+8]
    push ax
    push word [bp+4]
    call draw_char
    add bx, 6
    inc si
    jmp .char_loop

.done:
    pop si
    pop bx
    pop ax
    pop bp
    ret 8


; Name:      draw_number_32
; Purpose:   Convert a 32-bit unsigned integer (DX:AX) to decimal digits by
;            repeated division by 10, pushing remainders onto the stack and
;            popping them in reverse order to draw at (x, y).
; Inputs:    stack: [bp+14]=val_hi, [bp+12]=val_lo, [bp+10]=x, [bp+8]=y,
;                   [bp+6]=min_digits (zero-padded if > 0), [bp+4]=colour
;            ES = destination segment
; Outputs:   none
; Registers: none changed
draw_number_32:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov ax, [bp+12]                 ; low word
    mov dx, [bp+14]                 ; high word
    xor si, si                      ; SI = digit count pushed onto stack
    mov cx, 10

.div_loop:
    ; 32-bit DX:AX / 10 -> DX:AX quotient, BX = remainder (0..9)
    push ax                         ; save low word
    mov ax, dx
    xor dx, dx
    div cx                          ; AX = hi_q, DX = hi_rem
    mov di, ax                      ; DI = hi_q
    pop ax                          ; restore low word (DX = hi_rem)
    div cx                          ; AX = lo_q, DX = final remainder
    mov bx, dx                      ; BX = remainder (0..9)
    mov dx, di                      ; DX:AX = 32-bit quotient

    add bl, '0'
    xor bh, bh
    push bx                         ; push ASCII digit on stack
    inc si

    ; Continue while DX:AX != 0 or SI < min_digits
    mov bx, ax
    or bx, dx
    jnz .div_loop
    cmp si, [bp+6]
    jb .div_loop

    ; Pop digits in reverse order and draw left-to-right
    mov bx, [bp+10]                 ; current X
.pop_loop:
    pop ax                          ; AL = ASCII digit
    push bx
    push word [bp+8]
    push ax
    push word [bp+4]
    call draw_char
    add bx, 6
    dec si
    jnz .pop_loop

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 12


; Name:      draw_heart
; Purpose:   Draw a 7x6 heart icon at (x, y) into ES (filled or empty).
; Inputs:    stack: [bp+8]=x, [bp+6]=y, [bp+4]=filled (1=filled, 0=empty)
;            ES = destination segment
; Outputs:   none
; Registers: none changed
draw_heart:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov ax, [bp+6]
    mov di, ax
    shl ax, 8
    shl di, 6
    add di, ax
    add di, [bp+8]

    mov dl, HEART_EMPTY_COLOR
    cmp word [bp+4], 0
    je .color_set
    mov dl, HEART_FILL_COLOR
.color_set:

    mov si, heart_mask
    mov cx, 6

.row_loop:
    mov al, [si]
    inc si
    mov bl, 40h                     ; bit 6 down to bit 0 (7 pixels wide)
    push di

.col_loop:
    test al, bl
    jz .skip_px
    mov [es:di], dl
.skip_px:
    inc di
    shr bl, 1
    jnz .col_loop

    pop di
    add di, SCREEN_WIDTH
    dec cx
    jnz .row_loop

    ; Add shine pixel on filled hearts at (x + 1, y + 1)
    cmp word [bp+4], 0
    je .done
    mov ax, [bp+6]
    inc ax
    mov di, ax
    shl ax, 8
    shl di, 6
    add di, ax
    add di, [bp+8]
    inc di
    mov byte [es:di], HEART_SHINE_COLOR

.done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 6


; Name:      draw_hud
; Purpose:   Draw the top 16-pixel game HUD into the off-screen frame buffer:
;            SCORE (6 digits), COINS (xNN), WORLD (1-1), TIME (3 digits),
;            LIVES (xN), and HEALTH (2 heart icons).
; Inputs:    game_score, coin_count, time_left, mario_lives, mario_health, frame_seg
; Outputs:   none
; Registers: none changed
draw_hud:
    push ax
    push bx
    push es

    mov es, [frame_seg]

    ; 1. Solid black HUD bar + 1 px bottom divider at y = 15
    push word 0
    push word 0
    push word SCREEN_WIDTH
    push word HUD_HEIGHT - 1
    push word HUD_BG_COLOR
    call fill_rect

    push word 0
    push word HUD_HEIGHT - 1
    push word SCREEN_WIDTH
    push word 1
    push word HUD_BORDER_COLOR
    call fill_rect

    ; 2. Top label row (y = 1)
    push word 8
    push word 1
    push word hud_lbl_score
    push word HUD_LABEL_COLOR
    call draw_text

    push word 64
    push word 1
    push word hud_lbl_coins
    push word HUD_LABEL_COLOR
    call draw_text

    push word 116
    push word 1
    push word hud_lbl_world
    push word HUD_LABEL_COLOR
    call draw_text

    push word 168
    push word 1
    push word hud_lbl_time
    push word HUD_LABEL_COLOR
    call draw_text

    push word 214
    push word 1
    push word hud_lbl_lives
    push word HUD_LABEL_COLOR
    call draw_text

    push word 264
    push word 1
    push word hud_lbl_health
    push word HUD_LABEL_COLOR
    call draw_text

    ; 3. Values row (y = 8)
    ; SCORE: 6 zero-padded digits
    push word [game_score + 2]
    push word [game_score]
    push word 8
    push word 8
    push word 6
    push word HUD_VALUE_COLOR
    call draw_number_32

    ; COINS: "x" + 2 zero-padded digits
    push word 68
    push word 8
    push word 'x'
    push word HUD_LABEL_COLOR
    call draw_char

    push word 0
    push word [coin_count]
    push word 74
    push word 8
    push word 2
    push word HUD_VALUE_COLOR
    call draw_number_32

    ; WORLD: "1-1"
    push word 122
    push word 8
    push word hud_val_world
    push word HUD_VALUE_COLOR
    call draw_text

    ; TIME: 3 zero-padded digits (red when < 100)
    mov bx, HUD_VALUE_COLOR
    cmp word [time_left], 100
    jae .time_color_ok
    mov bx, HUD_WARN_COLOR
.time_color_ok:
    push word 0
    push word [time_left]
    push word 171
    push word 8
    push word 3
    push bx
    call draw_number_32

    ; LIVES: "x" + lives (clamped 0..99)
    push word 220
    push word 8
    push word 'x'
    push word HUD_LABEL_COLOR
    call draw_char

    mov al, [mario_lives]
    cmp al, MAX_LIVES
    jbe .lives_ok
    mov al, MAX_LIVES
.lives_ok:
    xor ah, ah
    push word 0
    push ax
    push word 226
    push word 8
    push word 1
    push word HUD_VALUE_COLOR
    call draw_number_32

    ; HEALTH: two hearts (filled when mario_health >= 1 / >= 2)
    xor ax, ax
    cmp byte [mario_health], 1
    jb .heart1_draw
    mov ax, 1
.heart1_draw:
    push word 272
    push word 8
    push ax
    call draw_heart

    xor ax, ax
    cmp byte [mario_health], 2
    jb .heart2_draw
    mov ax, 1
.heart2_draw:
    push word 283
    push word 8
    push ax
    call draw_heart

    pop es
    pop bx
    pop ax
    ret


; -----------------------------------------------------------------------------
; HUD Strings, Heart Mask, and 5x7 Bitmap Font Data
; -----------------------------------------------------------------------------
hud_lbl_score:  db 'SCORE', 0
hud_lbl_coins:  db 'COINS', 0
hud_lbl_world:  db 'WORLD', 0
hud_lbl_time:   db 'TIME', 0
hud_lbl_lives:  db 'LIVES', 0
hud_lbl_health: db 'HEALTH', 0
hud_val_world:  db '1-1', 0

heart_mask:
    db 0110110b
    db 1111111b
    db 1111111b
    db 0111110b
    db 0011100b
    db 0001000b

; 5x7 font (bits 4..0 per row): 0-9, A-Z, space (36), '-' (37), 'x' (38), '!' (39), ':' (40)
font_5x7:
    ; 0..9
    db 01110b, 10001b, 10011b, 10101b, 11001b, 10001b, 01110b ; 0
    db 00100b, 01100b, 00100b, 00100b, 00100b, 00100b, 01110b ; 1
    db 01110b, 10001b, 00001b, 00110b, 01000b, 10000b, 11111b ; 2
    db 01110b, 10001b, 00001b, 00110b, 00001b, 10001b, 01110b ; 3
    db 00010b, 00110b, 01010b, 10010b, 11111b, 00010b, 00010b ; 4
    db 11111b, 10000b, 11110b, 00001b, 00001b, 10001b, 01110b ; 5
    db 00110b, 01000b, 10000b, 11110b, 10001b, 10001b, 01110b ; 6
    db 11111b, 00001b, 00010b, 00100b, 01000b, 01000b, 01000b ; 7
    db 01110b, 10001b, 10001b, 01110b, 10001b, 10001b, 01110b ; 8
    db 01110b, 10001b, 10001b, 01111b, 00001b, 00010b, 01100b ; 9
    ; A..Z
    db 01110b, 10001b, 10001b, 11111b, 10001b, 10001b, 10001b ; A
    db 11110b, 10001b, 10001b, 11110b, 10001b, 10001b, 11110b ; B
    db 01110b, 10001b, 10000b, 10000b, 10000b, 10001b, 01110b ; C
    db 11110b, 10001b, 10001b, 10001b, 10001b, 10001b, 11110b ; D
    db 11111b, 10000b, 10000b, 11110b, 10000b, 10000b, 11111b ; E
    db 11111b, 10000b, 10000b, 11110b, 10000b, 10000b, 10000b ; F
    db 01110b, 10001b, 10000b, 10111b, 10001b, 10001b, 01110b ; G
    db 10001b, 10001b, 10001b, 11111b, 10001b, 10001b, 10001b ; H
    db 01110b, 00100b, 00100b, 00100b, 00100b, 00100b, 01110b ; I
    db 00111b, 00010b, 00010b, 00010b, 10010b, 10010b, 01100b ; J
    db 10001b, 10010b, 10100b, 11000b, 10100b, 10010b, 10001b ; K
    db 10000b, 10000b, 10000b, 10000b, 10000b, 10000b, 11111b ; L
    db 10001b, 11011b, 10101b, 10101b, 10001b, 10001b, 10001b ; M
    db 10001b, 11001b, 10101b, 10011b, 10001b, 10001b, 10001b ; N
    db 01110b, 10001b, 10001b, 10001b, 10001b, 10001b, 01110b ; O
    db 11110b, 10001b, 10001b, 11110b, 10000b, 10000b, 10000b ; P
    db 01110b, 10001b, 10001b, 10001b, 10101b, 10010b, 01101b ; Q
    db 11110b, 10001b, 10001b, 11110b, 10100b, 10010b, 10001b ; R
    db 01111b, 10000b, 10000b, 01110b, 00001b, 00001b, 11110b ; S
    db 11111b, 00100b, 00100b, 00100b, 00100b, 00100b, 00100b ; T
    db 10001b, 10001b, 10001b, 10001b, 10001b, 10001b, 01110b ; U
    db 10001b, 10001b, 10001b, 10001b, 10001b, 01010b, 00100b ; V
    db 10001b, 10001b, 10001b, 10101b, 10101b, 11011b, 10001b ; W
    db 10001b, 10001b, 01010b, 00100b, 01010b, 10001b, 10001b ; X
    db 10001b, 10001b, 01010b, 00100b, 00100b, 00100b, 00100b ; Y
    db 11111b, 00001b, 00010b, 00100b, 01000b, 10000b, 11111b ; Z
    ; Specials: 36=' ', 37='-', 38='x', 39='!', 40=':'
    db 00000b, 00000b, 00000b, 00000b, 00000b, 00000b, 00000b ; ' '
    db 00000b, 00000b, 00000b, 11111b, 00000b, 00000b, 00000b ; '-'
    db 00000b, 00000b, 10001b, 01010b, 00100b, 01010b, 10001b ; 'x'
    db 00100b, 00100b, 00100b, 00100b, 00100b, 00000b, 00100b ; '!'
    db 00000b, 00100b, 00100b, 00000b, 00100b, 00100b, 00000b ; ':'
    db 10000b, 01000b, 00100b, 00010b, 00100b, 01000b, 10000b ; '>'
    db 00000b, 00000b, 11111b, 00000b, 11111b, 00000b, 00000b ; '='
    db 00000b, 00100b, 00100b, 11111b, 00100b, 00100b, 00000b ; '+'
    db 00001b, 00010b, 00100b, 00100b, 01000b, 10000b, 00000b ; '/'
