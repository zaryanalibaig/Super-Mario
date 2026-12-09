; =============================================================================
; Module 10: Tile and Entity Collision Detection
; =============================================================================

; Name:      get_hero_height
; Purpose:   Return Mario's current hitbox/sprite height in pixels.
; Inputs:    hero_form
; Outputs:   AX = 16 (HERO_SMALL_H) or 32 (HERO_SUPER_H)
; Registers: AX changed; all others preserved
get_hero_height:
    mov ax, HERO_SMALL_H
    cmp byte [hero_form], HERO_FORM_SUPER
    jne .done
    mov ax, HERO_SUPER_H
.done:
    ret


; Name:      is_tile_solid
; Purpose:   Test whether the tile at world pixel (px, py) is solid.
; Inputs:    stack: [bp+6] = px (word), [bp+4] = py (word)
; Outputs:   AX = 1 if solid, 0 if non-solid
; Registers: AX changed; all others preserved
is_tile_solid:
    push bp
    mov bp, sp
    push bx

    push word [bp+6]
    push word [bp+4]
    call getTile                    ; AX = tile code (0..12, or 0 if OOB)

    cmp ax, 13
    jae .not_solid
    mov bx, ax
    mov al, [tile_solid + bx]
    xor ah, ah
    jmp .done

.not_solid:
    xor ax, ax

.done:
    pop bx
    pop bp
    ret 4


; Name:      move_hero_x
; Purpose:   Integrate horizontal motion (hero_x += hero_vx) and resolve
;            horizontal collisions against solid tiles.
; Inputs:    hero_x, hero_x_frac, hero_y, hero_vx, hero_form
; Outputs:   updates hero_x, hero_x_frac, hero_vx
; Registers: none changed
move_hero_x:
    push ax
    push bx
    push cx
    push dx
    push si

    call integrate_hero_x

    mov cx, [hero_vx]
    cmp cx, 0
    jne .has_vx                     ; not moving horizontally
    jmp .done
.has_vx:

    call get_hero_height
    mov si, ax                      ; SI = height (16 or 32)

    mov bx, [hero_y]                ; BX = y_top + 1
    inc bx
    mov dx, [hero_y]
    add dx, si
    dec dx                          ; DX = y_bottom - 1

    cmp cx, 0
    jl .moving_left

.moving_right:
    mov cx, [hero_x]
    add cx, HERO_HITBOX_OX + HERO_HITBOX_W - 1 ; CX = right hitbox edge

    push cx
    push bx
    call is_tile_solid
    test ax, ax
    jnz .hit_right

    push cx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_right

    cmp si, HERO_SUPER_H
    jne .done
    mov ax, [hero_y]
    add ax, 16
    push cx
    push ax
    call is_tile_solid
    test ax, ax
    jz .done

.hit_right:
    mov ax, cx
    shr ax, 4                       ; tile_col
    shl ax, 4
    sub ax, HERO_HITBOX_OX + HERO_HITBOX_W
    mov [hero_x], ax
    mov byte [hero_x_frac], 0
    mov word [hero_vx], 0
    jmp .done

.moving_left:
    mov cx, [hero_x]
    add cx, HERO_HITBOX_OX          ; CX = left hitbox edge

    push cx
    push bx
    call is_tile_solid
    test ax, ax
    jnz .hit_left

    push cx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_left

    cmp si, HERO_SUPER_H
    jne .done
    mov ax, [hero_y]
    add ax, 16
    push cx
    push ax
    call is_tile_solid
    test ax, ax
    jz .done

.hit_left:
    mov ax, cx
    shr ax, 4                       ; tile_col
    inc ax
    shl ax, 4
    sub ax, HERO_HITBOX_OX
    mov [hero_x], ax
    mov byte [hero_x_frac], 0
    mov word [hero_vx], 0

.done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      move_hero_y
; Purpose:   Save previous feet Y, integrate vertical motion (hero_y += hero_vy),
;            resolve floor and ceiling collisions, and record head-hit blocks.
; Inputs:    hero_x, hero_y, hero_y_frac, hero_vy, hero_form
; Outputs:   updates hero_y, hero_y_frac, hero_vy, hero_on_ground,
;            hero_stomp_chain, hero_prev_y_feet, hero_hit_block_*
; Registers: none changed
move_hero_y:
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    call get_hero_height
    mov si, ax                      ; SI = height (16 or 32)

    mov ax, [hero_y]
    add ax, si
    mov [hero_prev_y_feet], ax      ; save previous bottom Y for stomp test

    mov byte [hero_hit_block_flag], 0

    call integrate_hero_y

    mov bx, [hero_x]
    add bx, HERO_HITBOX_OX          ; BX = left_x
    mov cx, bx
    add cx, HERO_HITBOX_W - 1       ; CX = right_x

    cmp word [hero_vy], 0
    jl .moving_up

.moving_down:
    mov byte [hero_on_ground], 0
    mov dx, [hero_y]
    add dx, si                      ; DX = pixel row immediately below feet

    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_floor

    push cx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_floor
    jmp .done

.hit_floor:
    mov ax, dx
    shr ax, 4                       ; tile_row
    shl ax, 4
    sub ax, si                      ; snap top Y above floor tile
    mov [hero_y], ax
    mov byte [hero_y_frac], 0
    mov word [hero_vy], 0
    mov byte [hero_on_ground], 1
    mov byte [hero_stomp_chain], 0
    jmp .done

.moving_up:
    mov byte [hero_on_ground], 0
    mov dx, [hero_y]                ; DX = top edge of head

    push bx
    push dx
    call is_tile_solid
    mov di, ax                      ; remember if left_x hit

    push cx
    push dx
    call is_tile_solid              ; AX = 1 if right_x hit

    or ax, di
    jz .done                        ; neither corner hit ceiling

    ; Snap Mario just below the ceiling tile row
    mov ax, dx
    shr ax, 4                       ; tile_row
    push ax                         ; save tile_row on stack
    inc ax
    shl ax, 4
    mov [hero_y], ax
    mov byte [hero_y_frac], 0
    mov word [hero_vy], 0

    ; Determine triggered block: prefer horizontal center of Mario's head
    pop ax                          ; AX = tile_row
    mov [hero_hit_block_row], ax
    mov ax, [hero_x]
    add ax, TILE_WIDTH / 2          ; horizontal center of sprite/hitbox
    push ax
    push dx
    call is_tile_solid
    test ax, ax
    jnz .use_center_col

    ; Center was over sky; pick whichever side hit
    test di, di
    jnz .use_left_col
    mov ax, cx
    jmp .record_block
.use_left_col:
    mov ax, bx
    jmp .record_block
.use_center_col:
    mov ax, [hero_x]
    add ax, TILE_WIDTH / 2
.record_block:
    shr ax, 4                       ; tile_col
    mov [hero_hit_block_col], ax
    mov byte [hero_hit_block_flag], 1

.done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      check_world_events
; Purpose:   Detect pit death (hero_y >= VIEW_HEIGHT) and flagpole overlap,
;            computing flagpole height score into hero_flag_points.
; Inputs:    hero_x, hero_y, hero_form
; Outputs:   hero_pit_died, hero_flag_touched, hero_flag_points
; Registers: none changed
check_world_events:
    push ax
    push bx
    push cx
    push dx
    push si

    mov byte [hero_pit_died], 0
    mov byte [hero_flag_touched], 0

    ; 1. Pit death check (signed compare: y >= 192)
    cmp word [hero_y], VIEW_HEIGHT
    jl .check_flagpole
    mov byte [hero_pit_died], 1
    jmp .done

.check_flagpole:
    call get_hero_height
    mov si, ax                      ; SI = height

    mov bx, [hero_x]
    add bx, HERO_HITBOX_OX          ; BX = left_x
    mov cx, bx
    add cx, HERO_HITBOX_W - 1       ; CX = right_x
    mov dx, [hero_y]                ; DX = y_top

    ; Check top corners
    push bx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    je .flag_hit

    push cx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    je .flag_hit

    ; Check bottom corners
    mov dx, [hero_y]
    add dx, si
    dec dx                          ; DX = y_bottom
    push bx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    je .flag_hit

    push cx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    je .flag_hit

    ; Check middle if Super Mario
    cmp si, HERO_SUPER_H
    jne .done
    mov dx, [hero_y]
    add dx, 16
    push bx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    je .flag_hit

    push cx
    push dx
    call getTile
    cmp ax, TILE_FLAG_POLE
    jne .done

.flag_hit:
    mov byte [hero_flag_touched], 1
    mov ax, [hero_y]
    add ax, si
    dec ax
    shr ax, 4                       ; AX = map row of Mario's feet

    cmp ax, 3
    jle .pts_top
    cmp ax, 4
    je .pts_4
    cmp ax, 5
    je .pts_5
    cmp ax, 7
    jle .pts_6_7
    mov word [hero_flag_points], FLAG_SCORE_BOT
    jmp .done
.pts_top:
    mov word [hero_flag_points], FLAG_SCORE_TOP
    jmp .done
.pts_4:
    mov word [hero_flag_points], FLAG_SCORE_4
    jmp .done
.pts_5:
    mov word [hero_flag_points], FLAG_SCORE_5
    jmp .done
.pts_6_7:
    mov word [hero_flag_points], FLAG_SCORE_6_7

.done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      check_aabb
; Purpose:   Test whether two axis-aligned rectangles overlap.
; Inputs:    stack: [bp+18]=x1, [bp+16]=y1, [bp+14]=w1, [bp+12]=h1,
;                   [bp+10]=x2, [bp+8]=y2,  [bp+6]=w2,  [bp+4]=h2
; Outputs:   AX = 1 if overlapping, 0 if separate
; Registers: AX changed; all others preserved
check_aabb:
    push bp
    mov bp, sp

    ; x1 + w1 <= x2 -> no overlap
    mov ax, [bp+18]
    add ax, [bp+14]
    cmp ax, [bp+10]
    jle .no_overlap

    ; x2 + w2 <= x1 -> no overlap
    mov ax, [bp+10]
    add ax, [bp+6]
    cmp ax, [bp+18]
    jle .no_overlap

    ; y1 + h1 <= y2 -> no overlap
    mov ax, [bp+16]
    add ax, [bp+12]
    cmp ax, [bp+8]
    jle .no_overlap

    ; y2 + h2 <= y1 -> no overlap
    mov ax, [bp+8]
    add ax, [bp+4]
    cmp ax, [bp+16]
    jle .no_overlap

    mov ax, 1
    jmp .done

.no_overlap:
    xor ax, ax

.done:
    pop bp
    ret 16


; Name:      check_stomp
; Purpose:   Given an overlapping enemy at enemy_y, decide whether Mario stomps
;            it (moving down and previous feet <= enemy_y + 8) or is hurt.
; Inputs:    stack: [bp+4] = enemy_y (word)
;            globals: hero_vy, hero_prev_y_feet
; Outputs:   AX = 1 if stomp, 0 if side/bottom contact
; Registers: AX changed; all others preserved
check_stomp:
    push bp
    mov bp, sp

    cmp word [hero_vy], 0
    jle .not_stomp                  ; must be moving downward

    mov ax, [bp+4]
    add ax, 8                       ; upper half of 16 px enemy
    cmp [hero_prev_y_feet], ax
    jg .not_stomp

    mov ax, 1
    jmp .done

.not_stomp:
    xor ax, ax

.done:
    pop bp
    ret 2
