; =============================================================================
; Module 14: Game States, Screens and Menus
; =============================================================================

; Name:      ResetLevel
; Purpose:   Reset map, Mario, camera, enemies, mushrooms, and 300s clock
;            while preserving score, coins, and lives.
; Inputs:    none
; Outputs:   level state re-initialized
; Registers: none changed
ResetLevel:
    call reset_map
    call reset_view
    call reset_enemies
    call reset_mushrooms
    call clock_reset
    mov byte [hero_died_flag], 0
    mov byte [hero_pit_died], 0
    mov byte [hero_flag_touched], 0
    mov word [hero_flag_points], 0
    mov byte [hero_anim_timer], 0
    ret


; Name:      NewGame
; Purpose:   Start a brand-new game from scratch (score=0, coins=0, lives=3,
;            health=1) and reset the level.
; Inputs:    none
; Outputs:   all game stats and level reset
; Registers: none changed
NewGame:
    call reset_hud_stats
    call ResetLevel
    ret


; Name:      poll_menu_edges
; Purpose:   Compute rising-edge (just-pressed) flags for Up, Down, Enter,
;            Esc, and P from key_state.
; Inputs:    key_state, prev_key_*
; Outputs:   edge_up, edge_down, edge_enter, edge_esc, edge_p
; Registers: none changed
poll_menu_edges:
    push ax

    mov al, [key_state + KEY_UP]
    mov ah, [prev_key_up]
    mov [prev_key_up], al
    xor ah, 1
    and al, ah
    mov [edge_up], al

    mov al, [key_state + KEY_DOWN]
    mov ah, [prev_key_down]
    mov [prev_key_down], al
    xor ah, 1
    and al, ah
    mov [edge_down], al

    mov al, [key_state + KEY_ENTER]
    mov ah, [prev_key_enter]
    mov [prev_key_enter], al
    xor ah, 1
    and al, ah
    mov [edge_enter], al

    mov al, [key_state + KEY_ESCAPE]
    mov ah, [prev_key_esc]
    mov [prev_key_esc], al
    xor ah, 1
    and al, ah
    mov [edge_esc], al

    mov al, [key_state + KEY_PAUSE]
    mov ah, [prev_key_p]
    mov [prev_key_p], al
    xor ah, 1
    and al, ah
    mov [edge_p], al

    pop ax
    ret


; Name:      draw_bordered_box
; Purpose:   Draw a filled rectangle with a 2-pixel coloured border into ES.
; Inputs:    stack: [bp+14]=x, [bp+12]=y, [bp+10]=w, [bp+8]=h,
;                   [bp+6]=fill_colour, [bp+4]=border_colour
;            ES = destination segment
; Outputs:   none
; Registers: none changed
draw_bordered_box:
    push bp
    mov bp, sp
    push ax

    ; Outer border rectangle
    push word [bp+14]
    push word [bp+12]
    push word [bp+10]
    push word [bp+8]
    push word [bp+4]
    call fill_rect

    ; Inner fill rectangle (inset by 2 px on each side)
    mov ax, [bp+14]
    add ax, 2
    push ax
    mov ax, [bp+12]
    add ax, 2
    push ax
    mov ax, [bp+10]
    sub ax, 4
    push ax
    mov ax, [bp+8]
    sub ax, 4
    push ax
    push word [bp+6]
    call fill_rect

    pop ax
    pop bp
    ret 12


; Name:      draw_gameplay_scene
; Purpose:   Render the sky, scrolled level tiles, bottom border, mushrooms,
;            enemies, Mario (or dying pose if AL != 0), and HUD into frame_seg.
; Inputs:    AL = 1 if dying animation pose (no blinking), 0 for normal gameplay
; Outputs:   frame_seg updated
; Registers: none changed
draw_gameplay_scene:
    push ax
    push bx
    push dx
    push es

    mov bl, al                      ; BL = dying flag

    mov al, [tile_colours + TILE_SKY]
    call clear_buffer
    mov es, [frame_seg]
    call drawLevel_scrolled

    push word 0
    push word VIEW_HEIGHT
    push word SCREEN_WIDTH
    push word 8
    push word COLOR_BLACK
    call fill_rect

    call draw_mushrooms
    call draw_enemies
    call draw_hud

    test bl, bl
    jnz .draw_dying_hero

    ; Blink Mario on alternate frames while invulnerable
    test byte [hero_invuln_timer], 1
    jnz .done

    call get_hero_sprite            ; AX = sprite, DX = flags, BX = x adjust
    add bx, [hero_x]
    sub bx, [camera_x]
    push bx
    push word [hero_y]
    push ax
    push dx
    call drawsprite
    jmp .done

.draw_dying_hero:
    mov ax, [hero_x]
    sub ax, [camera_x]
    push ax
    push word [hero_y]
    push word spr_small_jump
    push word 0
    call drawsprite

.done:
    pop es
    pop dx
    pop bx
    pop ax
    ret


; Name:      run_state_machine
; Purpose:   Dispatch the current game_state via state_jump_table.
; Inputs:    game_state
; Outputs:   updates game state, frame buffer, and game_running
; Registers: none changed
run_state_machine:
    push bx

    call poll_menu_edges

    mov bl, [game_state]
    cmp bl, STATE_EXIT
    jbe .valid_state
    mov bl, STATE_TITLE
    mov [game_state], bl
.valid_state:
    xor bh, bh
    shl bx, 1
    call [state_jump_table + bx]

    pop bx
    ret

state_jump_table:
    dw state_title                  ; 0 = STATE_TITLE
    dw state_playing                ; 1 = STATE_PLAYING
    dw state_paused                 ; 2 = STATE_PAUSED
    dw state_dying                  ; 3 = STATE_DYING
    dw state_life_lost              ; 4 = STATE_LIFE_LOST
    dw state_win_seq                ; 5 = STATE_WIN_SEQ
    dw state_level_complete         ; 6 = STATE_LEVEL_COMPLETE
    dw state_game_over              ; 7 = STATE_GAME_OVER
    dw state_exit                   ; 8 = STATE_EXIT


; -----------------------------------------------------------------------------
; State 0: TITLE
; -----------------------------------------------------------------------------
state_title:
    push ax
    push cx
    push es

    ; Handle Up/Down highlight
    cmp byte [edge_up], 0
    je .check_down
    xor byte [title_selection], 1
.check_down:
    cmp byte [edge_down], 0
    je .check_esc
    xor byte [title_selection], 1
.check_esc:
    cmp byte [edge_esc], 0
    je .check_enter
    mov byte [game_state], STATE_EXIT
    jmp .done
.check_enter:
    cmp byte [edge_enter], 0
    je .render
    cmp byte [title_selection], 0
    je .start_game
    mov byte [game_state], STATE_EXIT
    jmp .done
.start_game:
    call NewGame
    mov byte [game_state], STATE_PLAYING
    jmp .done

.render:
    mov al, [tile_colours + TILE_SKY]
    call clear_buffer
    mov es, [frame_seg]

    ; Draw ground strip at bottom (rows 10-11 -> y = 160, 176)
    xor cx, cx
.ground_loop:
    push cx
    push word 160
    push word tile_ground_spr
    push word 0
    call drawsprite
    push cx
    push word 176
    push word tile_ground_spr
    push word 0
    call drawsprite
    add cx, 16
    cmp cx, SCREEN_WIDTH
    jb .ground_loop

    ; Decorative Mario and Goomba on ground
    push word 56
    push word 144
    push word spr_small_stand
    push word 0
    call drawsprite

    push word 248
    push word 144
    push word spr_walker_a
    push word 1
    call drawsprite

    ; Bottom black strip
    push word 0
    push word VIEW_HEIGHT
    push word SCREEN_WIDTH
    push word 8
    push word COLOR_BLACK
    call fill_rect

    ; Title banner box
    push word 40
    push word 20
    push word 240
    push word 44
    push word COLOR_RED
    push word 14                    ; yellow border
    call draw_bordered_box

    push word 76
    push word 32
    push word str_title_main
    push word 15
    call draw_text

    push word 139
    push word 46
    push word str_title_sub
    push word 14
    call draw_text

    ; Menu box
    push word 92
    push word 82
    push word 136
    push word 48
    push word COLOR_BLACK
    push word 15
    call draw_bordered_box

    ; Menu items with highlight cursor
    mov ax, 15
    cmp byte [title_selection], 0
    jne .start_color_ok
    push word 106
    push word 94
    push word '>'
    push word 14
    call draw_char
    mov ax, 14
.start_color_ok:
    push word 120
    push word 94
    push word str_menu_start
    push ax
    call draw_text

    mov ax, 15
    cmp byte [title_selection], 1
    jne .exit_color_ok
    push word 106
    push word 110
    push word '>'
    push word 14
    call draw_char
    mov ax, 14
.exit_color_ok:
    push word 120
    push word 110
    push word str_menu_exit
    push ax
    call draw_text

    ; Footer hint
    push word 58
    push word 192
    push word str_title_hint
    push word 15
    call draw_text

    call present_buffer

.done:
    pop es
    pop cx
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 1: PLAYING (Section 5.13 exact frame order)
; -----------------------------------------------------------------------------
state_playing:
    push ax

    ; 2. Read key-state table (Esc -> Title, P -> Paused, plus debug keys)
    cmp byte [edge_esc], 0
    je .check_pause
    mov byte [game_state], STATE_TITLE
    jmp .done
.check_pause:
    cmp byte [edge_p], 0
    je .check_debug_keys
    mov byte [game_state], STATE_PAUSED
    jmp .done

.check_debug_keys:
    cmp byte [key_state + KEY_R], 0
    je .check_time_key
    call ResetLevel
.check_time_key:
    cmp byte [key_state + KEY_T], 0
    je .check_coin_key
    mov word [time_left], 5
    mov word [clock_sub_ticks], 0
.check_coin_key:
    cmp byte [key_state + KEY_C], 0
    je .step_mario
    mov word [coin_count], 99

    ; 3. Update Mario: horizontal speed, gravity, jump, move one axis at a time
.step_mario:
    call sync_input_keys
    call update_player_physics
    call move_hero_x
    call move_hero_y

    ; 4. Update enemies, shells, and mushrooms
    call update_enemies
    call update_mushrooms

    ; 5. Resolve Mario against enemies, items, and blocks
    call handle_block_hit
    call collect_map_coins
    call resolve_hero_enemies
    call resolve_hero_mushrooms

    ; 6. Count the clock (once per second) and invulnerability timer
    cmp byte [hero_invuln_timer], 0
    je .after_invuln
    dec byte [hero_invuln_timer]
.after_invuln:
    call update_clock               ; AX = seconds left
    test ax, ax
    jnz .check_events
    mov byte [hero_died_flag], 1    ; time up -> Mario dies

    ; 7. Check death (damage, pit, time) and flag pole
.check_events:
    call check_world_events

    cmp byte [hero_pit_died], 0
    jne .enter_dying_pit
    cmp byte [hero_died_flag], 0
    jne .enter_dying_hop
    cmp byte [hero_flag_touched], 0
    jne .enter_win_seq

    ; 8. Update camera
    call update_camera

    ; 9. Render frame buffer and 10. Copy to video memory
    xor al, al
    call draw_gameplay_scene
    call present_buffer
    jmp .done

.enter_dying_pit:
    mov byte [death_is_pit], 1
    mov word [hero_vy], 0
    mov byte [hero_y_frac], 0
    mov word [state_timer], DYING_FRAMES
    mov byte [game_state], STATE_DYING
    jmp .done

.enter_dying_hop:
    mov byte [death_is_pit], 0
    mov word [hero_vy], DEATH_HOP_VY
    mov byte [hero_y_frac], 0
    mov word [state_timer], DYING_FRAMES
    mov byte [game_state], STATE_DYING
    jmp .done

.enter_win_seq:
    push word [hero_flag_points]
    call AddScore
    mov word [hero_x], 56 * 16 - 4  ; snap Mario onto the flagpole
    mov byte [hero_x_frac], 0
    mov word [hero_vx], 0
    mov word [hero_vy], 0
    mov word [hero_face], 0
    mov word [state_timer], WIN_SLIDE_FRAMES + WIN_WALK_FRAMES
    mov byte [game_state], STATE_WIN_SEQ

.done:
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 2: PAUSED
; -----------------------------------------------------------------------------
state_paused:
    push ax
    push es

    cmp byte [edge_p], 0
    je .check_esc
    mov byte [game_state], STATE_PLAYING
    jmp .done
.check_esc:
    cmp byte [edge_esc], 0
    je .render
    mov byte [game_state], STATE_TITLE
    jmp .done

.render:
    xor al, al
    call draw_gameplay_scene
    mov es, [frame_seg]

    push word 76
    push word 72
    push word 168
    push word 54
    push word COLOR_BLACK
    push word 14
    call draw_bordered_box

    push word 142
    push word 84
    push word str_paused_title
    push word 14
    call draw_text

    push word 106
    push word 100
    push word str_paused_resume
    push word 15
    call draw_text

    push word 106
    push word 112
    push word str_paused_title_key
    push word 7
    call draw_text

    call present_buffer

.done:
    pop es
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 3: DYING
; -----------------------------------------------------------------------------
state_dying:
    push ax

    ; Animate Mario falling (with gravity, no tile collision)
    mov ax, [hero_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPEED
    jle .store_vy
    mov ax, MAX_FALL_SPEED
.store_vy:
    mov [hero_vy], ax
    call integrate_hero_y

    mov al, 1                       ; draw jumping pose without blink
    call draw_gameplay_scene
    call present_buffer

    dec word [state_timer]
    jnz .done

    ; Animation finished -> Lives - 1
    cmp byte [mario_lives], 0
    je .no_lives
    dec byte [mario_lives]
    jz .no_lives

    mov word [state_timer], LIFE_LOST_FRAMES
    mov byte [game_state], STATE_LIFE_LOST
    jmp .done

.no_lives:
    mov byte [game_state], STATE_GAME_OVER

.done:
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 4: LIFE LOST
; -----------------------------------------------------------------------------
state_life_lost:
    push ax
    push es

    mov al, COLOR_BLACK
    call clear_buffer
    mov es, [frame_seg]

    push word 52
    push word 44
    push word 216
    push word 104
    push word COLOR_BLACK
    push word 15
    call draw_bordered_box

    push word 133
    push word 64
    push word str_world_1_1
    push word 15
    call draw_text

    push word 124
    push word 88
    push word spr_small_stand
    push word 0
    call drawsprite

    push word 150
    push word 92
    push word 'x'
    push word 15
    call draw_char

    mov al, [mario_lives]
    xor ah, ah
    push word 0
    push ax
    push word 166
    push word 92
    push word 1
    push word 15
    call draw_number_32

    push word 130
    push word 122
    push word str_lives_left
    push word 14
    call draw_text

    call present_buffer

    dec word [state_timer]
    jnz .done

    call ResetLevel
    mov byte [game_state], STATE_PLAYING

.done:
    pop es
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 5: WIN SEQUENCE (slide down pole -> walk to castle)
; -----------------------------------------------------------------------------
state_win_seq:
    push ax
    push bx
    push dx

    cmp word [state_timer], WIN_WALK_FRAMES
    jbe .walk_phase

    ; Phase 1: slide down pole toward ground (y = 144 for small, 128 for super)
    call get_hero_height
    mov dx, 160
    sub dx, ax                      ; DX = ground top Y
    cmp [hero_y], dx
    jge .draw_win
    add word [hero_y], 3
    cmp [hero_y], dx
    jle .draw_win
    mov [hero_y], dx
    jmp .draw_win

.walk_phase:
    ; Phase 2: walk right toward castle
    mov word [hero_vx], 0100h
    add word [hero_x], 1
    cmp word [hero_x], WORLD_MAX_X
    jle .draw_win
    mov word [hero_x], WORLD_MAX_X

.draw_win:
    xor al, al
    call draw_gameplay_scene
    call present_buffer

    dec word [state_timer]
    jnz .done

    ; Save pre-bonus score, then add time bonus = time_left * 50
    mov ax, [game_score]
    mov [win_pre_score], ax
    mov ax, [game_score + 2]
    mov [win_pre_score + 2], ax

    mov ax, [time_left]
    mov bx, 50
    mul bx
    mov [win_time_bonus], ax
    push ax
    call AddScore

    mov byte [game_state], STATE_LEVEL_COMPLETE

.done:
    pop dx
    pop bx
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 6: LEVEL COMPLETE
; -----------------------------------------------------------------------------
state_level_complete:
    push ax
    push es

    cmp byte [edge_enter], 0
    je .render
    mov byte [game_state], STATE_TITLE
    jmp .done

.render:
    mov al, COLOR_BLACK
    call clear_buffer
    mov es, [frame_seg]

    push word 28
    push word 20
    push word 264
    push word 160
    push word COLOR_BLACK
    push word 14
    call draw_bordered_box

    push word 115
    push word 34
    push word str_level_complete
    push word 14
    call draw_text

    ; SCORE (pre-bonus)
    push word 60
    push word 60
    push word str_lbl_score
    push word 15
    call draw_text
    push word [win_pre_score + 2]
    push word [win_pre_score]
    push word 168
    push word 60
    push word 6
    push word 15
    call draw_number_32

    ; COINS
    push word 60
    push word 76
    push word str_lbl_coins
    push word 15
    call draw_text
    push word 168
    push word 76
    push word 'x'
    push word 14
    call draw_char
    push word 0
    push word [coin_count]
    push word 180
    push word 76
    push word 2
    push word 15
    call draw_number_32

    ; TIME LEFT x 50
    push word 60
    push word 92
    push word str_lbl_time_left
    push word 15
    call draw_text
    push word 0
    push word [time_left]
    push word 168
    push word 92
    push word 3
    push word 15
    call draw_number_32
    push word 192
    push word 92
    push word str_x50
    push word 14
    call draw_text

    ; TIME BONUS
    push word 60
    push word 108
    push word str_lbl_bonus
    push word 15
    call draw_text
    push word 168
    push word 108
    push word '+'
    push word 14
    call draw_char
    push word 0
    push word [win_time_bonus]
    push word 180
    push word 108
    push word 1
    push word 15
    call draw_number_32

    ; FINAL SCORE
    push word 60
    push word 126
    push word str_lbl_final
    push word 14
    call draw_text
    push word [game_score + 2]
    push word [game_score]
    push word 168
    push word 126
    push word 6
    push word 14
    call draw_number_32

    ; Prompt
    push word 88
    push word 154
    push word str_press_enter
    push word 10
    call draw_text

    call present_buffer

.done:
    pop es
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 7: GAME OVER
; -----------------------------------------------------------------------------
state_game_over:
    push ax
    push es

    cmp byte [edge_enter], 0
    je .render
    mov byte [game_state], STATE_TITLE
    jmp .done

.render:
    mov al, COLOR_BLACK
    call clear_buffer
    mov es, [frame_seg]

    push word 36
    push word 32
    push word 248
    push word 136
    push word COLOR_BLACK
    push word COLOR_RED
    call draw_bordered_box

    push word 133
    push word 54
    push word str_game_over
    push word 12
    call draw_text

    push word 76
    push word 84
    push word str_lbl_final
    push word 15
    call draw_text

    push word [game_score + 2]
    push word [game_score]
    push word 166
    push word 84
    push word 6
    push word 14
    call draw_number_32

    push word 76
    push word 102
    push word str_lbl_coins
    push word 15
    call draw_text
    push word 0
    push word [coin_count]
    push word 124
    push word 102
    push word 2
    push word 15
    call draw_number_32

    push word 166
    push word 102
    push word str_lbl_time
    push word 15
    call draw_text
    push word 0
    push word [time_left]
    push word 202
    push word 102
    push word 3
    push word 15
    call draw_number_32

    push word 82
    push word 136
    push word str_press_enter_title
    push word 10
    call draw_text

    call present_buffer

.done:
    pop es
    pop ax
    ret


; -----------------------------------------------------------------------------
; State 8: EXIT
; -----------------------------------------------------------------------------
state_exit:
    mov byte [game_running], 0
    ret


; -----------------------------------------------------------------------------
; Screen Strings
; -----------------------------------------------------------------------------
str_title_main:         db 'SUPER MARIO', 0
str_title_sub:          db 'ENGINE', 0
str_menu_start:         db 'START GAME', 0
str_menu_exit:          db 'EXIT', 0
str_title_hint:         db 'ARROWS/SPACE/SHIFT  ENTER:GO  ESC:QUIT', 0

str_paused_title:       db 'PAUSED', 0
str_paused_resume:      db 'PRESS P TO RESUME', 0
str_paused_title_key:   db 'PRESS ESC FOR TITLE', 0

str_world_1_1:          db 'WORLD 1-1', 0
str_lives_left:         db 'LIVES LEFT', 0

str_level_complete:     db 'LEVEL COMPLETE!', 0
str_lbl_score:          db 'SCORE', 0
str_lbl_coins:          db 'COINS', 0
str_lbl_time_left:      db 'TIME LEFT', 0
str_x50:                db 'x 50', 0
str_lbl_bonus:          db 'TIME BONUS', 0
str_lbl_final:          db 'FINAL SCORE', 0
str_press_enter:        db 'PRESS ENTER TO CONTINUE', 0

str_game_over:          db 'GAME OVER', 0
str_lbl_time:           db 'TIME', 0
str_press_enter_title:  db 'PRESS ENTER FOR THE TITLE', 0
