; =============================================================================
; Module 11: Enemies and Shells (Goomba & Koopa Troopa)
; =============================================================================

; Name:      reset_enemies
; Purpose:   Restore enemies_table from initial_enemies and clear hero_died_flag.
; Inputs:    initial_enemies (DS = CS)
; Outputs:   enemies_table reset, hero_died_flag = 0
; Registers: none changed
reset_enemies:
    push ax
    push cx
    push si
    push di
    push es

    push ds
    pop es
    mov si, initial_enemies
    mov di, enemies_table
    mov cx, MAX_ENEMIES * ENEMY_REC_SIZE
    cld
    rep movsb

    mov byte [hero_died_flag], 0

    pop es
    pop di
    pop si
    pop cx
    pop ax
    ret


; Name:      add_score
; Purpose:   Add 16-bit points to 32-bit game_score using ADD/ADC and clamp
;            to MAX_SCORE (999,999 = 000F423Fh).
; Inputs:    stack: [bp+4] = points (word, unsigned)
; Outputs:   updates 32-bit game_score
; Registers: none changed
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


; Name:      award_stomp_points
; Purpose:   Award points from stomp_points_table based on hero_stomp_chain,
;            or +1 life at 11+ consecutive stomps, then increment chain.
; Inputs:    hero_stomp_chain, stomp_points_table, mario_lives
; Outputs:   updates game_score or mario_lives, increments hero_stomp_chain
; Registers: none changed
award_stomp_points:
    push ax
    push bx

    mov al, [hero_stomp_chain]
    xor ah, ah
    cmp ax, 10
    jae .extra_life

    mov bx, ax
    shl bx, 1                       ; word index
    push word [stomp_points_table + bx]
    call add_score
    jmp .inc_chain

.extra_life:
    cmp byte [mario_lives], MAX_LIVES
    jae .inc_chain
    inc byte [mario_lives]

.inc_chain:
    cmp byte [hero_stomp_chain], 255
    je .done
    inc byte [hero_stomp_chain]

.done:
    pop bx
    pop ax
    ret


; Name:      hurt_mario
; Purpose:   Apply enemy contact damage to Mario: ignored if invulnerable;
;            Super Mario shrinks to Small with 2 s invulnerability (feet fixed);
;            Small Mario dies (hero_died_flag = 1).
; Inputs:    hero_invuln_timer, hero_form, hero_y
; Outputs:   updates hero_form, mario_health, hero_y, hero_invuln_timer, hero_died_flag
; Registers: none changed
hurt_mario:
    cmp byte [hero_invuln_timer], 0
    jne .done

    cmp byte [hero_form], HERO_FORM_SUPER
    jne .kill_mario

    ; Shrink Super -> Small while keeping feet at the same Y
    mov byte [hero_form], HERO_FORM_SMALL
    mov byte [mario_health], 1
    add word [hero_y], HERO_SUPER_H - HERO_SMALL_H
    mov byte [hero_invuln_timer], INVULN_FRAMES
    jmp .done

.kill_mario:
    mov byte [mario_health], 0
    mov byte [hero_died_flag], 1

.done:
    ret


; Name:      update_enemies
; Purpose:   Update all active enemies in enemies_table: activation, removal,
;            flat Goomba timer, walking/shell movement, wall & edge turning,
;            gravity, and enemy-vs-enemy / shell-vs-enemy collisions.
; Inputs:    enemies_table, camera_x
; Outputs:   updates enemies_table and game_score (on shell kills)
; Registers: none changed
update_enemies:
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov si, enemies_table
    mov cx, MAX_ENEMIES

.enemy_loop:
    mov al, [si + ENEMY_STATE]
    cmp al, ESTATE_DEAD
    jne .check_pit
    jmp .next_enemy

.check_pit:
    ; Remove if fallen below visible map
    cmp word [si + ENEMY_Y], VIEW_HEIGHT
    jl .check_left_behind
    mov byte [si + ENEMY_STATE], ESTATE_DEAD
    jmp .next_enemy

.check_left_behind:
    ; Remove if more than 32 pixels left of screen (x + 32 < camera_x)
    mov ax, [si + ENEMY_X]
    add ax, 32
    cmp ax, [camera_x]
    jge .check_sleep
    mov byte [si + ENEMY_STATE], ESTATE_DEAD
    jmp .next_enemy

.check_sleep:
    mov al, [si + ENEMY_STATE]
    cmp al, ESTATE_SLEEP
    jne .check_flat
    ; Activate when within 1 tile (16 px) of the visible screen's right edge
    mov ax, [camera_x]
    add ax, SCREEN_WIDTH + TILE_WIDTH
    cmp [si + ENEMY_X], ax
    jle .activate_enemy
    jmp .next_enemy
.activate_enemy:
    mov byte [si + ENEMY_STATE], ESTATE_WALK
    mov al, ESTATE_WALK

.check_flat:
    cmp al, ESTATE_FLAT
    jne .tick_grace
    dec word [si + ENEMY_TIMER]
    jz .kill_flat
    jmp .next_enemy
.kill_flat:
    mov byte [si + ENEMY_STATE], ESTATE_DEAD
    jmp .next_enemy

.tick_grace:
    cmp byte [si + ENEMY_GRACE], 0
    je .check_horiz
    dec byte [si + ENEMY_GRACE]

.check_horiz:
    cmp al, ESTATE_SHELL_IDLE
    jne .start_horiz                ; stationary shells only fall if airborne
    jmp .apply_gravity
.start_horiz:

    ; --- Horizontal movement (8.8 fixed point) ---
    mov ax, [si + ENEMY_SPEED]
    cmp byte [si + ENEMY_DIR], DIR_LEFT
    jne .move_right
    jmp .move_left

.move_right:
    add [si + ENEMY_X_FRAC], al
    mov al, ah
    xor ah, ah
    adc [si + ENEMY_X], ax

    ; World right boundary check
    cmp word [si + ENEMY_X], WORLD_MAX_X
    jl .check_wall_right
    mov word [si + ENEMY_X], WORLD_MAX_X
    mov byte [si + ENEMY_X_FRAC], 0
    mov byte [si + ENEMY_DIR], DIR_LEFT
    jmp .apply_gravity

.check_wall_right:
    mov bx, [si + ENEMY_X]
    add bx, ENEMY_W - 1             ; BX = right edge
    mov dx, [si + ENEMY_Y]
    add dx, 2                       ; top test point
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_wall_right

    add dx, 11                      ; bottom test point (y + 13)
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .check_koopa_edge_right

.hit_wall_right:
    mov ax, bx
    shr ax, 4
    shl ax, 4
    sub ax, ENEMY_W
    mov [si + ENEMY_X], ax
    mov byte [si + ENEMY_X_FRAC], 0
    mov byte [si + ENEMY_DIR], DIR_LEFT
    jmp .apply_gravity

.check_koopa_edge_right:
    cmp byte [si + ENEMY_TYPE], ENEMY_KOOPA
    jne .done_right
    cmp byte [si + ENEMY_STATE], ESTATE_WALK
    jne .done_right
    ; Only turn at ledge if currently supported by ground below center
    mov ax, [si + ENEMY_X]
    add ax, ENEMY_W / 2
    mov dx, [si + ENEMY_Y]
    add dx, ENEMY_H
    push ax
    push dx
    call is_tile_solid
    test ax, ax
    jz .done_right
    push bx                         ; leading right edge
    push dx
    call is_tile_solid
    test ax, ax
    jnz .done_right
    mov byte [si + ENEMY_DIR], DIR_LEFT
.done_right:
    jmp .apply_gravity

.move_left:
    sub [si + ENEMY_X_FRAC], al
    mov al, ah
    xor ah, ah
    sbb [si + ENEMY_X], ax

    ; World left boundary check
    cmp word [si + ENEMY_X], 0
    jg .check_wall_left
    mov word [si + ENEMY_X], 0
    mov byte [si + ENEMY_X_FRAC], 0
    mov byte [si + ENEMY_DIR], DIR_RIGHT
    jmp .apply_gravity

.check_wall_left:
    mov bx, [si + ENEMY_X]          ; BX = left edge
    mov dx, [si + ENEMY_Y]
    add dx, 2
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_wall_left

    add dx, 11                      ; y + 13
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .check_koopa_edge_left

.hit_wall_left:
    mov ax, bx
    shr ax, 4
    inc ax
    shl ax, 4
    mov [si + ENEMY_X], ax
    mov byte [si + ENEMY_X_FRAC], 0
    mov byte [si + ENEMY_DIR], DIR_RIGHT
    jmp .apply_gravity

.check_koopa_edge_left:
    cmp byte [si + ENEMY_TYPE], ENEMY_KOOPA
    jne .apply_gravity
    cmp byte [si + ENEMY_STATE], ESTATE_WALK
    jne .apply_gravity
    mov ax, [si + ENEMY_X]
    add ax, ENEMY_W / 2
    mov dx, [si + ENEMY_Y]
    add dx, ENEMY_H
    push ax
    push dx
    call is_tile_solid
    test ax, ax
    jz .apply_gravity
    push bx                         ; leading left edge
    push dx
    call is_tile_solid
    test ax, ax
    jnz .apply_gravity
    mov byte [si + ENEMY_DIR], DIR_RIGHT

    ; --- Vertical movement (gravity + floor collision) ---
.apply_gravity:
    mov ax, [si + ENEMY_VY]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPEED
    jle .store_vy
    mov ax, MAX_FALL_SPEED
.store_vy:
    mov [si + ENEMY_VY], ax

    add [si + ENEMY_Y_FRAC], al
    mov al, ah
    cbw
    adc [si + ENEMY_Y], ax

    cmp word [si + ENEMY_VY], 0
    jl .next_enemy

    mov dx, [si + ENEMY_Y]
    add dx, ENEMY_H                 ; pixel row below feet
    mov bx, [si + ENEMY_X]
    add bx, 2
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jnz .hit_floor

    add bx, 11                      ; x + 13
    push bx
    push dx
    call is_tile_solid
    test ax, ax
    jz .next_enemy

.hit_floor:
    mov ax, dx
    shr ax, 4
    shl ax, 4
    sub ax, ENEMY_H
    mov [si + ENEMY_Y], ax
    mov byte [si + ENEMY_Y_FRAC], 0
    mov word [si + ENEMY_VY], 0

.next_enemy:
    add si, ENEMY_REC_SIZE
    dec cx
    jz .pair_collisions
    jmp .enemy_loop

    ; --- Enemy-vs-Enemy and Shell-vs-Enemy collisions ---
.pair_collisions:
    mov si, enemies_table
    mov cx, MAX_ENEMIES - 1

.outer_pair:
    mov al, [si + ENEMY_STATE]
    cmp al, ESTATE_DEAD
    je .skip_outer
    cmp al, ESTATE_FLAT
    jne .outer_alive
.skip_outer:
    jmp .next_outer

.outer_alive:
    mov di, si
    add di, ENEMY_REC_SIZE
    mov bx, cx                      ; inner loop count

.inner_pair:
    mov ah, [di + ENEMY_STATE]
    cmp ah, ESTATE_DEAD
    je .skip_inner
    cmp ah, ESTATE_FLAT
    jne .inner_alive
.skip_inner:
    jmp .next_inner

.inner_alive:
    push word [si + ENEMY_X]
    push word [si + ENEMY_Y]
    push word ENEMY_W
    push word ENEMY_H
    push word [di + ENEMY_X]
    push word [di + ENEMY_Y]
    push word ENEMY_W
    push word ENEMY_H
    call check_aabb
    test ax, ax
    jz .skip_inner

    mov al, [si + ENEMY_STATE]
    mov ah, [di + ENEMY_STATE]

    cmp al, ESTATE_SHELL_SLIDE
    je .si_is_shell
    cmp ah, ESTATE_SHELL_SLIDE
    je .di_is_shell

    ; Two non-sliding enemies touching: turn around if walking
    cmp al, ESTATE_WALK
    jne .next_inner
    cmp ah, ESTATE_WALK
    jne .next_inner

    mov dx, [si + ENEMY_X]
    cmp dx, [di + ENEMY_X]
    jg .si_on_right
    mov byte [si + ENEMY_DIR], DIR_LEFT
    mov byte [di + ENEMY_DIR], DIR_RIGHT
    jmp .next_inner
.si_on_right:
    mov byte [si + ENEMY_DIR], DIR_RIGHT
    mov byte [di + ENEMY_DIR], DIR_LEFT
    jmp .next_inner

.si_is_shell:
    cmp ah, ESTATE_SHELL_SLIDE
    je .both_shells
    mov byte [di + ENEMY_STATE], ESTATE_DEAD
    push word 500
    call add_score
    jmp .next_inner

.di_is_shell:
    mov byte [si + ENEMY_STATE], ESTATE_DEAD
    push word 500
    call add_score
    jmp .next_outer                 ; si is now dead, advance outer

.both_shells:
    xor byte [si + ENEMY_DIR], 1
    xor byte [di + ENEMY_DIR], 1

.next_inner:
    add di, ENEMY_REC_SIZE
    dec bx
    jz .next_outer
    jmp .inner_pair

.next_outer:
    add si, ENEMY_REC_SIZE
    dec cx
    jz .pairs_done
    jmp .outer_pair
.pairs_done:

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      resolve_hero_enemies
; Purpose:   Test Mario against all active enemies/shells: stomp, kick
;            stationary shell (+400), stop sliding shell, or hurt Mario.
; Inputs:    enemies_table, hero_x, hero_y, hero_vy, hero_form, key_jump_pressed
; Outputs:   updates enemies_table, hero_vy, hero_stomp_chain, game_score,
;            hero_form, hero_invuln_timer, hero_died_flag
; Registers: none changed
resolve_hero_enemies:
    push ax
    push bx
    push cx
    push dx
    push si

    call get_hero_height
    mov dx, ax                      ; DX = Mario hitbox height (16 or 32)
    mov bx, [hero_x]
    add bx, HERO_HITBOX_OX          ; BX = Mario hitbox left X

    mov si, enemies_table
    mov cx, MAX_ENEMIES

.loop:
    mov al, [si + ENEMY_STATE]
    cmp al, ESTATE_DEAD
    je .skip_hero_enemy
    cmp al, ESTATE_FLAT
    je .skip_hero_enemy
    cmp al, ESTATE_SLEEP
    je .skip_hero_enemy
    cmp byte [si + ENEMY_GRACE], 0
    je .check_hero_aabb
.skip_hero_enemy:
    jmp .next

.check_hero_aabb:
    push bx
    push word [hero_y]
    push word HERO_HITBOX_W
    push dx
    push word [si + ENEMY_X]
    push word [si + ENEMY_Y]
    push word ENEMY_W
    push word ENEMY_H
    call check_aabb
    test ax, ax
    jz .skip_hero_enemy

    cmp byte [si + ENEMY_STATE], ESTATE_SHELL_IDLE
    je .kick_shell

    ; Walking enemy or sliding shell: test stomp vs side/bottom contact
    push word [si + ENEMY_Y]
    call check_stomp
    test ax, ax
    jnz .handle_stomp
    jmp .side_hit
.handle_stomp:

    ; --- Stomp! ---
    call award_stomp_points
    mov byte [hero_on_ground], 0
    mov word [hero_vy], STOMP_BOUNCE_SPEED
    cmp byte [key_jump_pressed], 0
    je .stomp_enemy_state
    mov word [hero_vy], JUMP_START_SPEED

.stomp_enemy_state:
    cmp byte [si + ENEMY_TYPE], ENEMY_GOOMBA
    jne .stomp_koopa

    ; Goomba becomes flattened for ~1 s
    mov byte [si + ENEMY_STATE], ESTATE_FLAT
    mov word [si + ENEMY_TIMER], FLAT_GOOMBA_FRAMES
    mov word [si + ENEMY_SPEED], 0
    jmp .next

.stomp_koopa:
    ; Walking Koopa or sliding shell becomes stationary shell
    mov byte [si + ENEMY_STATE], ESTATE_SHELL_IDLE
    mov word [si + ENEMY_SPEED], 0
    mov byte [si + ENEMY_GRACE], SHELL_GRACE_FRAMES
    jmp .next

.kick_shell:
    ; Kick stationary shell away from Mario (+400 points, 8-frame grace)
    mov ax, [hero_x]
    cmp ax, [si + ENEMY_X]
    jl .kick_right
    mov byte [si + ENEMY_DIR], DIR_LEFT
    jmp .finish_kick
.kick_right:
    mov byte [si + ENEMY_DIR], DIR_RIGHT
.finish_kick:
    mov byte [si + ENEMY_STATE], ESTATE_SHELL_SLIDE
    mov word [si + ENEMY_SPEED], SHELL_SLIDE_SPEED
    mov byte [si + ENEMY_GRACE], SHELL_GRACE_FRAMES
    push word 400
    call add_score

    ; Bounce Mario if he stomped the stationary shell
    push word [si + ENEMY_Y]
    call check_stomp
    test ax, ax
    jz .next
    mov byte [hero_on_ground], 0
    mov word [hero_vy], STOMP_BOUNCE_SPEED
    cmp byte [key_jump_pressed], 0
    je .next
    mov word [hero_vy], JUMP_START_SPEED
    jmp .next

.side_hit:
    call hurt_mario

.next:
    add si, ENEMY_REC_SIZE
    dec cx
    jz .done
    jmp .loop

.done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      draw_enemies
; Purpose:   Draw all visible enemies in enemies_table into the off-screen
;            frame buffer using drawsprite.
; Inputs:    enemies_table, camera_x, frame_seg
; Outputs:   none
; Registers: none changed
draw_enemies:
    push ax
    push bx
    push cx
    push si
    push es

    mov es, [frame_seg]
    mov si, enemies_table
    mov cx, MAX_ENEMIES

.draw_loop:
    mov al, [si + ENEMY_STATE]
    cmp al, ESTATE_DEAD
    je .next_draw

    mov bx, [si + ENEMY_X]
    sub bx, [camera_x]              ; BX = screen_x
    cmp bx, -16
    jle .next_draw
    cmp bx, SCREEN_WIDTH
    jge .next_draw

    ; Select sprite address (from sprdata.inc)
    cmp byte [si + ENEMY_TYPE], ENEMY_KOOPA
    je .select_koopa

    mov ax, spr_walker_a
    cmp byte [si + ENEMY_STATE], ESTATE_FLAT
    jne .do_draw
    mov ax, spr_walker_flat
    jmp .do_draw

.select_koopa:
    mov ax, spr_turtle
    cmp byte [si + ENEMY_STATE], ESTATE_SHELL_IDLE
    je .use_shell
    cmp byte [si + ENEMY_STATE], ESTATE_SHELL_SLIDE
    jne .do_draw
.use_shell:
    mov ax, spr_shell

.do_draw:
    push bx                         ; screen_x
    push word [si + ENEMY_Y]        ; screen_y
    push ax                         ; sprite address
    mov al, [si + ENEMY_DIR]
    xor ah, ah
    push ax                         ; flags (bit 0 = mirror)
    call drawsprite

.next_draw:
    add si, ENEMY_REC_SIZE
    dec cx
    jnz .draw_loop

    pop es
    pop si
    pop cx
    pop bx
    pop ax
    ret
