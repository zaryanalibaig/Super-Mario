; =============================================================================
; Module 3: Level Map and Tile Drawing
; =============================================================================

; Name:      getTile
; Purpose:   Return the tile code at world pixel coordinates (px, py) from
;            working_map (returns TILE_SKY if out of bounds).
; Inputs:    stack: [bp+6] = px (word), [bp+4] = py (word)
; Outputs:   AX = tile code (0..12)
; Registers: AX changed; all others preserved
getTile:
push bp
mov bp,sp
push bx
push cx
push dx
; bp+6 gives px   
mov bx,[bp+6]
mov ax,LEVEL_WIDTH
mov cx,TILE_WIDTH
mul cx ; the value after mul is stored in ax
mov cx,ax ; saving value of ax caus ax is needed for returning the values
mov ax,TILE_SKY
cmp bx,cx ; if out of bound return the Sky tile
jae getTile_end

; bp+4 gives py  
mov bx,[bp+4]
mov ax,LEVEL_HEIGHT
mov cx, TILE_HEIGHT
mul cx
mov cx,ax ; done so that we can return value in ax
mov ax,TILE_SKY
cmp bx,cx
jae getTile_end

; bp+6 gives px   

mov bx,[bp+6]
shr bx,4
; bp+4 gives py  

mov ax,[bp+4]
shr ax,4
mov cx,60
mul cx
add ax,bx
mov bx,ax
mov al,[working_map+bx]
xor ah,ah
getTile_end:
pop dx
pop cx
pop bx
pop bp

ret 4

; Name:      Validate_map
; Purpose:   Verify that original_map is exactly LEVEL_SIZE (720) bytes;
;            exits to DOS with code 1 if the map size is invalid.
; Inputs:    original_map, original_map_end
; Outputs:   none
; Registers: none changed
Validate_map:
push ax
mov ax, original_map_end
sub ax, original_map

cmp ax, LEVEL_SIZE
jne map_error

; Map is valid
jmp map_valid

map_error:
    ; Handle incorrect map size
    mov ax, 0x4c01
    int 0x21
    ret
map_valid:
pop ax
ret
; Name: reset_map
; Functionality : restore the working copy of the level map from the original copy
; No Inputs only the global_variables are used 
; no ouput and all register are reserved

reset_map:
        push    es
        push    si
        push    di
        push    cx
        push    ds
        pop     es              ; ES = DS

        mov     si, original_map
        mov     di, working_map
        mov     cx, LEVEL_SIZE
        cld
        rep     movsb

        pop     cx
        pop     di
        pop     si
        pop     es
        ret



original_map:

; Row 0 - HUD
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; Row 1
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; Row 2 - Flag pole top
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0

; Row 3
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0

; Row 4
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0

; Row 5
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0

; Row 6 - Top stair step and pole
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,0,0,12,0,0,0

; Row 7 - Blocks, pipe 2, bricks, stairs
db 0,0,0,0,0,0,0,0,3,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,7,7,0,0,0,0,2,3,2,2,3,0,0,0,0,2,2,4,2,0,0,10,10,0,0,12,0,0,0

; Row 8 - Coins, pipe 1, pipe 2, stairs
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,7,11,11,0,0,11,11,11,0,0,0,8,9,9,0,11,11,0,0,0,0,0,11,0,0,0,0,0,0,0,0,0,10,10,10,11,11,12,0,0,0

; Row 9 - Pipe bodies, stairs, flag base
db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,9,0,0,0,0,0,0,0,0,0,0,8,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,10,10,10,0,0,1,0,0,0

; Row 10 - Ground and pits
db 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1

; Row 11 - Ground and pits
db 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1

original_map_end:

working_map: times LEVEL_SIZE db 0