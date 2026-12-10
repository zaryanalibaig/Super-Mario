; =============================================================================
; Module 12: Blocks, Coins and Power-ups
; =============================================================================

; Name:      reset_mushrooms
; Purpose:   Deactivate all mushroom slots in mushrooms_table.
; Inputs:    none (DS = CS)
; Outputs:   mushrooms_table zeroed
; Registers: none changed
reset_mushrooms:
    push ax
    push cx
    push di
    push es

    push ds
    pop es
    mov di, mushrooms_table
    xor ax, ax
    mov cx, MAX_MUSHROOMS * MUSH_REC_SIZE
    cld
    rep stosb

    mov byte [popup_coin_timer], 0

    pop es
    pop di
    pop cx
    pop ax
    ret


; Name:      collect_coin
; Purpose:   Award +200 points, increment coin_count, and grant +1 life
;            (clamped to MAX_LIVES) when coin_count reaches 100.
; Inputs:    coin_count, mario_lives, game_score
; Outputs:   updates game_score, coin_count, mario_lives
; Registers: none changed
collect_coin:
    push word 200
    call add_score

    inc word [coin_count]
    cmp word [coin_count], 100
    jb .done
    mov word [coin_count], 0
    cmp byte [mario_lives], MAX_LIVES
    jae .done
    inc byte [mario_lives]

.done:
    ret


; Name:      spawn_mushroom
; Purpose:   Spawn an active mushroom moving right at (world_x, world_y).
; Inputs:    stack: [bp+6] = world_x (word), [bp+4] = world_y (word)
; Outputs:   activates a slot in mushrooms_table
; Registers: none changed
spawn_mushroom:
    push bp
    mov bp, sp
    push ax
    push cx
    push si

    mov si, mushrooms_table
    mov cx, MAX_MUSHROOMS

.find_slot:
    cmp byte [si + MUSH_ACTIVE], 0
    je .fill_slot
    add si, MUSH_REC_SIZE
    dec cx
    jnz .find_slot

    ; Fallback: overwrite slot 0 if all slots are active
    mov si, mushrooms_table

.fill_slot:
    mov byte [si + MUSH_ACTIVE], 1
    mov byte [si + MUSH_DIR], DIR_RIGHT
    mov ax, [bp+6]
    mov [si + MUSH_X], ax
    mov byte [si + MUSH_X_FRAC], 0
    mov byte [si + MUSH_Y_FRAC], 0
    mov ax, [bp+4]
    mov [si + MUSH_Y], ax
    mov word [si + MUSH_VY], 0

    pop si
    pop cx
    pop ax
    pop bp
    ret 4


; Name:      handle_block_hit
; Purpose:   Process a head-hit block recorded by move_hero_y:
;            Brick (Super destroys -> sky +50; Small does nothing),
;            ? Coin (-> empty +200, coin +1), ? Mushroom (-> empty + spawn).
; Inputs:    hero_hit_block_flag, hero_hit_block_row, hero_hit_block_col,
;            hero_form, working_map
; Outputs:   updates working_map, game_score, coin_count, mushrooms_table
; Registers: none changed
handle_block_hit:
    push ax
    push bx
    push cx
    push dx

    cmp byte [hero_hit_block_flag], 0
    jne .has_hit
    jmp .done
.has_hit:
    mov byte [hero_hit_block_flag], 0

    mov ax, [hero_hit_block_row]
    cmp ax, LEVEL_HEIGHT
    jb .row_ok
    jmp .done
.row_ok:
    mov cx, [hero_hit_block_col]
    cmp cx, LEVEL_WIDTH
    jb .col_ok
    jmp .done
.col_ok:

    ; BX = row * LEVEL_WIDTH + col
    mov dx, LEVEL_WIDTH
    mul dx
    add ax, cx
    mov bx, ax

    mov al, [working_map + bx]
    cmp al, TILE_BRICK
    je .hit_brick
    cmp al, TILE_QUESTION_COIN
    je .hit_q_coin
    cmp al, TILE_QUESTION_MUSHROOM
    je .hit_q_mushroom
    jmp .done

.hit_brick:
    cmp byte [hero_form], HERO_FORM_SUPER
    jne .done
    mov byte [working_map + bx], TILE_SKY
    push word 50
    call add_score
    jmp .done

.hit_q_coin:
    mov byte [working_map + bx], TILE_EMPTY_BLOCK
    call collect_coin
    mov ax, [hero_hit_block_col]
    shl ax, 4
    mov [popup_coin_x], ax
    mov ax, [hero_hit_block_row]
    cmp ax, 0
    je .q_coin_row0
    dec ax
.q_coin_row0:
    shl ax, 4
    mov [popup_coin_y], ax
    mov byte [popup_coin_timer], 18
    jmp .done

.hit_q_mushroom:
    mov byte [working_map + bx], TILE_EMPTY_BLOCK
    mov ax, [hero_hit_block_col]
    shl ax, 4                       ; world_x = col * 16
    push ax
    mov ax, [hero_hit_block_row]
    cmp ax, 0
    je .spawn_row0
    dec ax                          ; spawn on top of the hit block
.spawn_row0:
    shl ax, 4                       ; world_y = (row - 1) * 16
    push ax
    call spawn_mushroom

.done:
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      collect_map_coins
; Purpose:   Check Mario's hitbox against working_map tiles; collect any
;            TILE_COIN overlapped (+200, coin +1, tile -> TILE_SKY).
; Inputs:    hero_x, hero_y, hero_form, working_map
; Outputs:   updates working_map, game_score, coin_count, mario_lives
; Registers: none changed
collect_map_coins:
    push bp
    mov bp, sp
    sub sp, 8                       ; [bp-2]=col_start, [bp-4]=col_end, [bp-6]=row_start, [bp-8]=row_end
    push ax
    push bx
    push cx
    push dx
    push si

    call get_hero_height
    mov dx, ax                      ; DX = hero height

    ; Column range: (hero_x + OX) >> 4 .. (hero_x + OX + W - 1) >> 4
    mov ax, [hero_x]
    add ax, HERO_HITBOX_OX
    mov bx, ax
    add bx, HERO_HITBOX_W - 1
    shr ax, 4
    shr bx, 4
    cmp bx, LEVEL_WIDTH
    jb .cols_ok
    mov bx, LEVEL_WIDTH - 1
.cols_ok:
    mov [bp-2], ax
    mov [bp-4], bx

    ; Row range: hero_y >> 4 .. (hero_y + height - 1) >> 4
    mov ax, [hero_y]
    cmp ax, 0
    jge .row_top_ok
    xor ax, ax
.row_top_ok:
    shr ax, 4
    mov [bp-6], ax

    mov bx, [hero_y]
    add bx, dx
    dec bx
    cmp bx, 0
    jge .row_bot_nonneg
    jmp .done
.row_bot_nonneg:
    shr bx, 4
    cmp bx, LEVEL_HEIGHT
    jb .rows_ok
    mov bx, LEVEL_HEIGHT - 1
.rows_ok:
    mov [bp-8], bx

    mov si, [bp-6]                  ; SI = current row
.row_loop:
    cmp si, [bp-8]
    jle .row_body
    jmp .done
.row_body:
    mov cx, [bp-2]                  ; CX = current col
.col_loop:
    cmp cx, [bp-4]
    jg .next_row

    mov ax, si
    mov dx, LEVEL_WIDTH
    mul dx
    add ax, cx
    mov bx, ax

    cmp byte [working_map + bx], TILE_COIN
    jne .next_col
    mov byte [working_map + bx], TILE_SKY
    call collect_coin

.next_col:
    inc cx
    jmp .col_loop

.next_row:
    inc si
    jmp .row_loop

.done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    mov sp, bp
    pop bp
    ret


; Name:      update_mushrooms
; Purpose:   Move active mushrooms (1 px/frame), turn at walls, apply gravity,
;            and remove if fallen into a pit or left of the screen.
; Inputs:    mushrooms_table, camera_x
; Outputs:   updates mushrooms_table
; Registers: none changed
update_mushrooms:
    push ax
    push bx
    push cx
    push dx
    push si

    mov si, mushrooms_table
    mov cx, MAX_MUSHROOMS

.mush_loop:
    cmp byte [si + MUSH_ACTIVE], 0
    jne .is_active
    jmp .next_mush

.is_active:
    ; Remove if fallen below visible map
    cmp word [si + MUSH_Y], VIEW_HEIGHT
    jl .check_left_edge
    mov byte [si + MUSH_ACTIVE], 0
    jmp .next_mush

.check_left_edge:
    ; Remove if left the screen on the left (x + 16 <= camera_x)
    mov ax, [si + MUSH_X]
    add ax, 16
    cmp ax, [camera_x]
    jg .move_horiz
    mov byte [si + MUSH_ACTIVE], 0
    jmp .next_mush

.move_horiz:
    mov ax, MUSHROOM_SPEED
    cmp byte [si + MUSH_DIR], DIR_LEFT
    je .move_left

.move_right:
    add [si + MUSH_X_FRAC], al
    mov al, ah
    xor ah, ah
    adc [si + MUSH_X], ax

    cmp word [si + MUSH_X], WORLD_MAX_X
    jl .check_wall_right
    mov word [si + MUSH_X], WORLD_MAX_X
    mov byte [si + MUSH_X_FRAC], 0
    mov byte [si + MUSH_DIR], DIR_LEFT
    jmp .apply_gravity

.check_wall_right:
    mov bx, [si + MUSH_X]
    add bx, 15
    mov dx, [si + MUSH_Y]
    add dx, 2
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_wall_right

    add dx, 11                      ; y + 13
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .apply_gravity

.hit_wall_right:
    mov ax, bx
    shr ax, 4
    shl ax, 4
    sub ax, 16
    mov [si + MUSH_X], ax
    mov byte [si + MUSH_X_FRAC], 0
    mov byte [si + MUSH_DIR], DIR_LEFT
    jmp .apply_gravity

.move_left:
    sub [si + MUSH_X_FRAC], al
    mov al, ah
    xor ah, ah
    sbb [si + MUSH_X], ax

    cmp word [si + MUSH_X], 0
    jg .check_wall_left
    mov word [si + MUSH_X], 0
    mov byte [si + MUSH_X_FRAC], 0
    mov byte [si + MUSH_DIR], DIR_RIGHT
    jmp .apply_gravity

.check_wall_left:
    mov bx, [si + MUSH_X]
    mov dx, [si + MUSH_Y]
    add dx, 2
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_wall_left

    add dx, 11
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .apply_gravity

.hit_wall_left:
    mov ax, bx
    shr ax, 4
    inc ax
    shl ax, 4
    mov [si + MUSH_X], ax
    mov byte [si + MUSH_X_FRAC], 0
    mov byte [si + MUSH_DIR], DIR_RIGHT

.apply_gravity:
    mov ax, [si + MUSH_VY]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPEED
    jle .store_vy
    mov ax, MAX_FALL_SPEED
.store_vy:
    mov [si + MUSH_VY], ax

    add [si + MUSH_Y_FRAC], al
    mov al, ah
    cbw
    adc [si + MUSH_Y], ax

    cmp word [si + MUSH_VY], 0
    jl .next_mush

    mov dx, [si + MUSH_Y]
    add dx, 16
    mov bx, [si + MUSH_X]
    add bx, 2
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_floor

    add bx, 11
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .next_mush

.hit_floor:
    mov ax, dx
    shr ax, 4
    shl ax, 4
    sub ax, 16
    mov [si + MUSH_Y], ax
    mov byte [si + MUSH_Y_FRAC], 0
    mov word [si + MUSH_VY], 0

.next_mush:
    add si, MUSH_REC_SIZE
    dec cx
    jz .update_popup
    jmp .mush_loop

.update_popup:
    cmp byte [popup_coin_timer], 0
    je .done
    dec byte [popup_coin_timer]
    dec word [popup_coin_y]

.done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      resolve_hero_mushrooms
; Purpose:   Collect active mushrooms on overlap with Mario (+1000 points;
;            Small -> Super with feet fixed and HP = 2).
; Inputs:    mushrooms_table, hero_x, hero_y, hero_form, mario_health
; Outputs:   updates mushrooms_table, game_score, hero_form, mario_health, hero_y
; Registers: none changed
resolve_hero_mushrooms:
    push ax
    push bx
    push cx
    push dx
    push si

    call get_hero_height
    mov dx, ax
    mov bx, [hero_x]
    add bx, HERO_HITBOX_OX

    mov si, mushrooms_table
    mov cx, MAX_MUSHROOMS

.loop:
    cmp byte [si + MUSH_ACTIVE], 0
    je .next

    push bx
    push word [hero_y]
    push word HERO_HITBOX_W
    push dx
    push word [si + MUSH_X]
    push word [si + MUSH_Y]
    push word 16
    push word 16
    call check_aabb
    test ax, ax
    jz .next

    ; Collected!
    mov byte [si + MUSH_ACTIVE], 0
    push word 1000
    call add_score

    cmp byte [hero_form], HERO_FORM_SMALL
    jne .next
    mov byte [hero_form], HERO_FORM_SUPER
    mov byte [mario_health], 2
    sub word [hero_y], HERO_SUPER_H - HERO_SMALL_H
    mov dx, HERO_SUPER_H            ; update height for any remaining loop check

.next:
    add si, MUSH_REC_SIZE
    dec cx
    jnz .loop

    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      draw_mushrooms
; Purpose:   Draw all visible active mushrooms into the frame buffer.
; Inputs:    mushrooms_table, camera_x, frame_seg
; Outputs:   none
; Registers: none changed
draw_mushrooms:
    push ax
    push bx
    push cx
    push si
    push es

    mov es, [frame_seg]
    mov si, mushrooms_table
    mov cx, MAX_MUSHROOMS

.draw_loop:
    cmp byte [si + MUSH_ACTIVE], 0
    je .next_draw

    mov bx, [si + MUSH_X]
    sub bx, [camera_x]
    cmp bx, -16
    jle .next_draw
    cmp bx, SCREEN_WIDTH
    jge .next_draw

    push bx                         ; screen_x
    push word [si + MUSH_Y]         ; screen_y
    push word spr_mushroom          ; sprite address
    push word 0                     ; flags = 0
    call drawsprite

.next_draw:
    add si, MUSH_REC_SIZE
    dec cx
    jnz .draw_loop

    ; Draw ?-block pop-up coin if active
    cmp byte [popup_coin_timer], 0
    je .draw_done
    mov bx, [popup_coin_x]
    sub bx, [camera_x]
    cmp bx, -16
    jle .draw_done
    cmp bx, SCREEN_WIDTH
    jge .draw_done
    push bx
    push word [popup_coin_y]
    push word spr_coin
    push word 0
    call drawsprite

.draw_done:
    pop es
    pop si
    pop cx
    pop bx
    pop ax
    ret
