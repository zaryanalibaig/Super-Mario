; =============================================================================
; Module 7: Hardware Keyboard Interrupt Handler (INT 09h)
; =============================================================================

; Name:      install_keyboard
; Purpose:   Clear key_state, save the original INT 09h vector, and install
;            keyboard_isr as the active INT 09h handler.
; Inputs:    none (DS = CS)
; Outputs:   old_int09_off and old_int09_seg saved
; Registers: none changed
install_keyboard:
    push ax
    push bx
    push cx
    push dx
    push di
    push es

    ; Clear 128-byte key_state table
    push ds
    pop es
    mov di, key_state
    xor ax, ax
    mov cx, 64
    cld
    rep stosw

    ; Save existing INT 09h vector (ES:BX)
    mov ax, 3509h
    int 21h
    mov [old_int09_off], bx
    mov [old_int09_seg], es

    ; Install our INT 09h handler (DS:DX)
    mov dx, keyboard_isr
    mov ax, 2509h
    int 21h

    pop es
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name:      restore_keyboard
; Purpose:   Restore the original INT 09h vector saved by install_keyboard.
;            Safe to call even if install_keyboard was not called yet.
; Inputs:    old_int09_off, old_int09_seg (DS = CS)
; Outputs:   old_int09_seg cleared to 0
; Registers: none changed
restore_keyboard:
    push ax
    push dx
    push ds

    cmp word [old_int09_seg], 0
    je .done

    mov dx, [old_int09_off]
    mov ax, [old_int09_seg]
    mov ds, ax
    mov ax, 2509h
    int 21h

    pop ds
    mov word [old_int09_seg], 0
    jmp .exit

.done:
    pop ds
.exit:
    pop dx
    pop ax
    ret


; Name:      keyboard_isr
; Purpose:   Hardware keyboard interrupt handler (INT 09h). Reads scan codes
;            from port 60h, ignores E0h prefix, updates key_state (0..127),
;            and sends EOI to the PIC.
; Inputs:    port 60h scan code
; Outputs:   updates key_state[scan_code] = 1 (pressed) or 0 (released)
; Registers: none changed
keyboard_isr:
    push ax
    push bx
    push ds

    mov ax, cs
    mov ds, ax

    in al, 60h                      ; read scan code from keyboard controller
    mov bl, al                      ; save scan code in BL

    ; Acknowledge receipt to keyboard controller (toggle bit 7 of port 61h)
    in al, 61h
    or al, 80h
    out 61h, al
    and al, 7Fh
    out 61h, al

    mov al, bl                      ; restore scan code
    cmp al, 0E0h                    ; extended key prefix (arrow keys, etc.)
    je .eoi                         ; ignore prefix byte; process next byte

    test al, 80h                    ; bit 7 set => key release
    jnz .released

    xor bh, bh
    mov byte [key_state + bx], 1
    jmp .eoi

.released:
    and bl, 7Fh                     ; mask bit 7 -> 0..127 index
    xor bh, bh
    mov byte [key_state + bx], 0

.eoi:
    mov al, 20h
    out 20h, al                     ; send End-Of-Interrupt to master PIC

    pop ds
    pop bx
    pop ax
    iret


; Name:      sync_input_keys
; Purpose:   Copy active gameplay keys from key_state into key_*_pressed flags.
; Inputs:    key_state
; Outputs:   key_left_pressed, key_right_pressed, key_jump_pressed,
;            key_run_pressed
; Registers: none changed
sync_input_keys:
    push ax

    mov al, [key_state + KEY_LEFT]
    mov [key_left_pressed], al

    mov al, [key_state + KEY_RIGHT]
    mov [key_right_pressed], al

    mov al, [key_state + KEY_SPACE]
    mov [key_jump_pressed], al

    mov al, [key_state + KEY_SHIFT]
    mov [key_run_pressed], al

    pop ax
    ret
