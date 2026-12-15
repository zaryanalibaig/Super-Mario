update_camera:
    push ax

    mov ax, [hero_x]
    sub ax, [camera_x]
    cmp ax, CAMERA_FOLLOW_X
    jle .walls

    mov ax, [hero_x]
    sub ax, CAMERA_FOLLOW_X
    cmp ax, MAX_CAMERA_X
    jle .below_limit
    mov ax, MAX_CAMERA_X
.below_limit:
    cmp ax, [camera_x]
    jle .walls                      ; camera never scrolls backward
    mov [camera_x], ax

.walls:
    mov ax, [camera_x]
    cmp [hero_x], ax
    jge .right_wall
    mov [hero_x], ax                ; clamp to left screen edge
    mov byte [hero_x_frac], 0
    mov word [hero_vx], 0
.right_wall:
    cmp word [hero_x], WORLD_MAX_X
    jle .done
    mov word [hero_x], WORLD_MAX_X
    mov byte [hero_x_frac], 0
    mov word [hero_vx], 0
.done:
    pop ax
    ret


; Name:      reset_view
; Purpose:   reset camera and all hero position, velocity, and state fields
;            to level-start defaults (Small Mario, HP = 1).
; Inputs:    none
; Outputs:   none
; Registers: none changed
reset_view:
    mov word [camera_x], 0
    mov word [hero_x], HERO_START_X
    mov byte [hero_x_frac], 0
    mov word [hero_y], HERO_START_Y
    mov byte [hero_y_frac], 0
    mov word [hero_vx], 0
    mov word [hero_vy], 0
    mov word [hero_face], 0
    mov word [hero_prev_y_feet], HERO_START_Y + HERO_SMALL_H
    mov byte [hero_on_ground], 1
    mov byte [hero_form], HERO_FORM_SMALL
    mov byte [mario_health], STARTING_HEALTH
    mov byte [hero_invuln_timer], 0
    mov byte [hero_stomp_chain], 0
    mov byte [hero_jump_lock], 0
    ret


; Locals: [bp-2] = first map column, [bp-4] = horizontal pixel offset
drawLevel_scrolled:
    push bp
    mov bp, sp
    sub sp, 4
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov ax, [camera_x]
    mov bx, ax
    shr ax, 4
    and bx, 15
    mov [bp-2], ax
    mov [bp-4], bx

    xor si, si
.row_loop:
    xor di, di
.col_loop:
    mov ax, [bp-2]
    add ax, di
    shl ax, 4
    push ax
    mov ax, si
    shl ax, 4
    push ax
    call getTile                    ; AX = tile code (0..12)
    mov cx, ax                      ; CX = tile code

    ; Compute unclipped screen X = di * 16 - [bp-4]
    mov ax, di
    shl ax, 4
    sub ax, [bp-4]                  ; AX = screen_x (signed)

    ; Compute screen Y = si * 16
    mov dx, si
    shl dx, 4                       ; DX = screen_y

    ; Check if this tile has a sprite in tile_sprites
    mov bx, cx
    shl bx, 1
    mov bx, [tile_sprites + bx]
    test bx, bx
    jz .draw_solid_sky

    ; For transparent-edge tiles (coins, pipes, flagpole), fill sky behind first
    cmp cx, TILE_COIN
    je .fill_sky_behind
    cmp cx, TILE_FLAG_POLE
    je .fill_sky_behind
    cmp cx, TILE_PIPE_TOP_LEFT
    jb .draw_tile_sprite
    cmp cx, TILE_PIPE_BODY_RIGHT
    ja .draw_tile_sprite

.fill_sky_behind:
    push ax
    push dx
    push bx
    call .draw_sky_cell
    pop bx
    pop dx
    pop ax

.draw_tile_sprite:
    ; Fast path: an opaque tile that lies fully on the screen is copied with
    ; REP MOVSW (about 25 times faster than drawsprite's per-pixel loop).
    ; Tiles with transparent pixels (coin, pipes, flag pole) and tiles cut off
    ; at the screen edge still go through drawsprite.
    cmp ax, 0
    jl .tile_slow
    cmp ax, SCREEN_WIDTH - 16
    jg .tile_slow
    cmp cx, TILE_COIN
    je .tile_slow
    cmp cx, TILE_FLAG_POLE
    je .tile_slow
    cmp cx, TILE_PIPE_TOP_LEFT
    jb .tile_fast
    cmp cx, TILE_PIPE_BODY_RIGHT
    jbe .tile_slow
.tile_fast:
    call blit_tile16                ; AX = x, DX = y, BX = tile data
    jmp .next_col
.tile_slow:
    push ax                         ; screen x (signed, clipped by drawsprite)
    push dx                         ; screen y
    push bx                         ; sprite address
    push word 0                     ; flags = 0 (16x16, unmirrored)
    call drawsprite
    jmp .next_col

.draw_solid_sky:
    ; Sky tiles are not drawn at all: the frame buffer is cleared to the sky
    ; colour (tile_colours[TILE_SKY]) at the start of every frame.

.next_col:
    inc di
    cmp di, VISIBLE_COLUMNS + 1
    jae .next_row
    jmp .col_loop
.next_row:
    inc si
    cmp si, LEVEL_HEIGHT
    jae .finished
    jmp .row_loop

.finished:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    mov sp, bp
    pop bp
    ret

; Helper: safely draws clipped 16x16 sky rectangle at (AX = screen_x, DX = screen_y)
.draw_sky_cell:
    push ax
    push bx
    mov bx, 16                      ; default width = 16
    cmp ax, 0
    jge .check_right
    add bx, ax                      ; trim left edge (AX is negative)
    jle .sky_done
    xor ax, ax
    jmp .emit_rect
.check_right:
    cmp ax, SCREEN_WIDTH
    jge .sky_done
    push cx
    mov cx, ax
    add cx, bx
    cmp cx, SCREEN_WIDTH
    jle .width_ok
    mov bx, SCREEN_WIDTH
    sub bx, ax                      ; trim right edge
.width_ok:
    pop cx
.emit_rect:
    push ax                         ; clipped x
    push dx                         ; y
    push bx                         ; clipped width
    push word 16                    ; height
    mov al, [tile_colours]          ; sky colour (0x0B)
    xor ah, ah
    push ax
    call fill_rect
.sky_done:
    pop bx
    pop ax
    ret


; Name:      blit_tile16
; Purpose:   copy an opaque 16 x 16 tile into the frame buffer with one REP MOVSW
;            per row. No clipping and no transparency: the tile must lie fully
;            on the screen and must not contain colour 0.
; Inputs:    AX = screen x (0..SCREEN_WIDTH-16), DX = screen y, BX = tile data
;            ES = destination segment
; Outputs:   none
; Registers: none changed
blit_tile16:
    push ax
    push cx
    push si
    push di

    mov di, dx
    shl di, 8                       ; y * 256
    mov cx, dx
    shl cx, 6                       ; y * 64
    add di, cx
    add di, ax                      ; DI = y * 320 + x
    mov si, bx                      ; SI = tile data (DS:SI)
    mov cx, 16                      ; 16 rows
    cld
.row:
    push cx
    mov cx, 8                       ; 16 pixels = 8 words
    rep movsw
    pop cx
    add di, SCREEN_WIDTH - 16       ; start of the next row
    loop .row

    pop di
    pop si
    pop cx
    pop ax
    ret