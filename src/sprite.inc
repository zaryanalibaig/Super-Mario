; Name:      drawsprite
; Purpose:   draw a 16-wide sprite (16 or 32 rows) with clipping on all four
;            screen edges. Colour 0 is transparent and is never drawn.
; Inputs:    stack (pushed in this order):
;              [bp+10] x, signed screen position of the left edge
;              [bp+8]  y, signed screen position of the top edge
;              [bp+6]  address of the sprite data
;              [bp+4]  flags: bit 0 = 1 mirrored (facing left)
;                             bit 1 = 1 sprite is 32 rows tall (Super hero)
;                             bit 2 = 1 half-transparent (every second pixel
;                                     in a checkerboard is skipped)
;            ES = segment to draw into (video memory or the frame buffer)
; Outputs:   none
; Registers: none changed (flags are not preserved)
; Locals:    [bp-2] = row index, [bp-4] = number of rows
; Notes:     local labels start with '.' so they cannot clash with other
;            procedures. The callee removes its 8 bytes of parameters (ret 8).
drawsprite:
    push bp
    mov bp, sp
    sub sp, 4                       ; room for the two locals
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov si, [bp+6]                  ; SI = start of the sprite data
    mov dx, [bp+8]                  ; DX = screen y of the current row
    mov word [bp-2], 0              ; row index = 0
    mov word [bp-4], 16             ; default height
    test word [bp+4], 2
    jz .row_loop
    mov word [bp-4], 32             ; tall sprite (Super hero)

.row_loop:
    cmp dx, 0                       ; row above the screen?
    jl .skip_row
    cmp dx, VIEW_HEIGHT             ; row below the visible area?
    jge .skip_row
    mov bx, dx                      ; BX = y * 320 = y*256 + y*64
    shl bx, 8
    mov ax, dx
    shl ax, 6
    add bx, ax

    xor cx, cx                      ; CX = column 0..15

.pixel_loop:
    mov di, cx                      ; DI = source column
    test word [bp+4], 1
    jz .read
    mov di, 15                      ; mirrored: read the row right to left
    sub di, cx
.read:
    add di, si                      ; DI = address of this pixel in the data
    mov al, [di]                    ; AL = colour
    cmp al, 0
    je .next_pixel                  ; transparent

    mov di, [bp+10]                 ; DI = screen x of this pixel
    add di, cx
    cmp di, 0
    jl .next_pixel                  ; left of the screen
    cmp di, SCREEN_WIDTH
    jge .next_pixel                 ; right of the screen

    test word [bp+4], 4             ; half-transparent mode?
    jz .plot
    mov ah, dl                      ; parity of (screen y + column + x):
    add ah, cl                      ; odd pixels are skipped, so the
    add ah, [bp+10]                 ; background shows through in a checkerboard
    test ah, 1
    jnz .next_pixel
.plot:
    add di, bx                      ; offset = y*320 + x
    mov [es:di], al                 ; plot the pixel

.next_pixel:
    inc cx
    cmp cx, 16
    jb .pixel_loop

.skip_row:
    add si, 16                      ; next row of sprite data (also when clipped)
    inc dx                          ; next screen row
    inc word [bp-2]
    mov ax, [bp-2]
    cmp ax, [bp-4]
    jb .row_loop

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    mov sp, bp                      ; discard the locals
    pop bp
    ret 8


; Name:      get_hero_sprite
; Purpose:   choose the hero sprite for the current pose and form:
;            standing when still, running when moving on the ground
;            (alternating with standing as a walking animation), jumping
;            while in the air; Small or Super according to hero_form
; Inputs:    hero_form, hero_face, hero_on_ground, hero_vx, timer_ticks
; Outputs:   AX = address of the sprite data
;            DX = drawsprite flags (bit 0 = facing left, bit 1 = Super)
;            BX = x adjustment to ADD to the screen x before drawing. The
; Registers: AX, BX and DX changed
get_hero_sprite:
    xor dx, dx
    cmp word [hero_face], 0
    je .face_done
    mov dx, 1                       ; facing left: mirror the sprite
.face_done:
    cmp byte [hero_form], HERO_FORM_SUPER
    jne .small
    or dx, 2                        ; 32-row sprite

    cmp byte [hero_on_ground], 0
    je .super_jump
    mov ax, spr_super_stand
    cmp word [hero_vx], 0
    je .done                        ; not moving: standing
    test byte [timer_ticks], 4
    jz .done                        ; every other tick: standing frame
    mov ax, spr_super_run
    jmp .done
.super_jump:
    mov ax, spr_super_jump
    jmp .done

.small:
    cmp byte [hero_on_ground], 0
    je .small_jump
    mov ax, spr_small_stand
    cmp word [hero_vx], 0
    je .done
    test byte [timer_ticks], 4
    jz .done
    mov ax, spr_small_run
    jmp .done
.small_jump:
    mov ax, spr_small_jump
.done:
    xor bx, bx
    test dx, 2
    jnz .adjust_done                ; Super hero frames are already centred
    mov bx, 2
    test dx, 1
    jz .adjust_done
    mov bx, -2                      ; mirrored: art sits right of centre
.adjust_done:
    ret

hero_stand1:
    db 0, 0, 0, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0
    db 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0
    db 0, 0, 6, 6, 6, 42, 42, 6, 42, 0, 0, 0, 0, 0, 0, 0
    db 0, 6, 42, 6, 42, 42, 42, 6, 42, 42, 42, 0, 0, 0, 0, 0
    db 0, 6, 42, 6, 6, 42, 42, 42, 6, 42, 42, 42, 0, 0, 0, 0
    db 0, 6, 6, 42, 42, 42, 42, 6, 6, 6, 6, 0, 0, 0, 0, 0
    db 0, 0, 0, 42, 42, 42, 42, 42, 42, 42, 0, 0, 0, 0, 0, 0
    db 0, 0, 6, 6, 4, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0
    db 0, 6, 6, 6, 4, 6, 6, 4, 6, 6, 6, 0, 0, 0, 0, 0
    db 6, 6, 6, 6, 4, 4, 4, 4, 6, 6, 6, 6, 0, 0, 0, 0
    db 42, 42, 6, 4, 42, 4, 4, 42, 4, 6, 42, 42, 0, 0, 0, 0
    db 42, 42, 42, 4, 4, 4, 4, 4, 4, 42, 42, 42, 0, 0, 0, 0
    db 42, 42, 4, 4, 4, 4, 4, 4, 4, 4, 42, 42, 0, 0, 0, 0
    db 0, 0, 4, 4, 4, 0, 0, 4, 4, 4, 0, 0, 0, 0, 0, 0
    db 0, 6, 6, 6, 0, 0, 0, 0, 6, 6, 6, 0, 0, 0, 0, 0
    db 6, 6, 6, 6, 0, 0, 0, 0, 6, 6, 6, 6, 0, 0, 0, 0
hero_stand1_end :