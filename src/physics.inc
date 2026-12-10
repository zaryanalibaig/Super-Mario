; =============================================================================
; Module 9: Player Movement and Physics (8.8 Fixed-Point)
; =============================================================================

; Name:      update_player_physics
; Purpose:   Update Mario's horizontal and vertical velocities according to the
;            current key state flags: walk/run acceleration, braking, friction,
;            ground-only jump, variable jump cut-off, and gravity.
; Inputs:    global key_*_pressed flags, hero_vx, hero_vy, hero_on_ground,
;            hero_jump_lock
; Outputs:   updates hero_vx, hero_vy, hero_face, hero_on_ground, hero_jump_lock
; Registers: none changed
update_player_physics:
    push ax
    push bx
    push cx

    ; --- 1. Determine horizontal speed limit (walk vs run) ---
    mov cx, MAX_WALK_SPEED
    cmp byte [key_run_pressed], 0
    je .check_horiz_input
    mov cx, MAX_RUN_SPEED

.check_horiz_input:
    mov al, [key_left_pressed]
    mov bl, [key_right_pressed]
    cmp al, bl
    je .apply_friction              ; neither held, or both held -> slow down

    cmp bl, 0
    jne .move_right

.move_left:
    mov word [hero_face], 1         ; face left (mirror sprite)
    mov ax, [hero_vx]
    cmp ax, 0
    je .start_left
    jl .accel_left
    sub ax, BRAKE_ACCEL             ; braking from rightward motion
    jmp .clamp_left
.start_left:
    mov ax, -0100h                  ; instant 1.0 px/frame initial step
    jmp .clamp_left
.accel_left:
    sub ax, WALK_ACCEL
.clamp_left:
    neg cx                          ; CX = -max_speed
    cmp ax, cx
    jge .store_vx
    mov ax, cx
    jmp .store_vx

.move_right:
    mov word [hero_face], 0         ; face right
    mov ax, [hero_vx]
    cmp ax, 0
    je .start_right
    jg .accel_right
    add ax, BRAKE_ACCEL             ; braking from leftward motion
    jmp .clamp_right
.start_right:
    mov ax, 0100h                   ; instant 1.0 px/frame initial step
    jmp .clamp_right
.accel_right:
    add ax, WALK_ACCEL
.clamp_right:
    cmp ax, cx
    jle .store_vx
    mov ax, cx
    jmp .store_vx

.apply_friction:
    mov ax, [hero_vx]
    cmp ax, 0
    je .jump_logic
    jl .friction_left
    sub ax, FRICTION
    cmp ax, 0
    jge .store_vx
    xor ax, ax
    jmp .store_vx
.friction_left:
    add ax, FRICTION
    cmp ax, 0
    jle .store_vx
    xor ax, ax

.store_vx:
    mov [hero_vx], ax

    ; --- 2. Jump and variable jump height ---
.jump_logic:
    cmp byte [key_jump_pressed], 0
    jne .jump_held

    ; Jump released: unlock jump and apply variable jump cut-off if rising fast
    mov byte [hero_jump_lock], 0
    mov ax, [hero_vy]
    cmp ax, JUMP_CUTOFF_SPEED
    jge .apply_gravity
    mov word [hero_vy], JUMP_CUTOFF_SPEED
    jmp .apply_gravity

.jump_held:
    cmp byte [hero_jump_lock], 0
    jne .apply_gravity
    cmp byte [hero_on_ground], 1
    jne .apply_gravity

    mov word [hero_vy], JUMP_START_SPEED
    mov byte [hero_on_ground], 0
    mov byte [hero_jump_lock], 1

    ; --- 3. Apply gravity and clamp fall speed ---
.apply_gravity:
    mov ax, [hero_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPEED
    jle .store_vy
    mov ax, MAX_FALL_SPEED
.store_vy:
    mov [hero_vy], ax

    pop cx
    pop bx
    pop ax
    ret


; Name:      integrate_hero_x
; Purpose:   Add 8.8 fixed-point hero_vx to 16.8 position (hero_x : hero_x_frac).
; Inputs:    hero_vx, hero_x, hero_x_frac
; Outputs:   updates hero_x and hero_x_frac
; Registers: none changed
integrate_hero_x:
    push ax

    mov ax, [hero_vx]
    add [hero_x_frac], al
    mov al, ah
    cbw
    adc [hero_x], ax

    pop ax
    ret


; Name:      integrate_hero_y
; Purpose:   Add 8.8 fixed-point hero_vy to 16.8 position (hero_y : hero_y_frac).
; Inputs:    hero_vy, hero_y, hero_y_frac
; Outputs:   updates hero_y and hero_y_frac
; Registers: none changed
integrate_hero_y:
    push ax

    mov ax, [hero_vy]
    add [hero_y_frac], al
    mov al, ah
    cbw
    adc [hero_y], ax

    pop ax
    ret
