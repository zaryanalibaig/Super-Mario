; timer.inc - Module 8: timer interrupt and game clock
;
; The system timer (INT 08h) is hooked and its rate is raised from 18.2 Hz to
; 30 Hz, so the game runs at the same speed on every PC (the physics constants
; of Appendix A.5 are tuned for 30 frames per second).
;
; Every tick the handler adds 1 to timer_ticks. The game loop waits for that
; counter to change (wait_for_tick). The one-second clock (level time) is
; derived from the ticks (update_clock).
;
; Chaining: the original BIOS handler keeps the DOS time of day. It must run
; exactly 18.2065 times a second, so our handler passes the interrupt on to it
; whenever 65536 timer counts have gone by (a running total, bios_acc, tells us
; when). Otherwise it sends the end-of-interrupt itself. DOS time therefore
; stays correct while the game runs.


TICKS_PER_SECOND    equ 30                          ; game frames per second
TIMER_BASE_FREQ     equ 1193182                     ; timer chip input clock (Hz)
TIMER_DIVISOR       equ TIMER_BASE_FREQ / TICKS_PER_SECOND  ; 39772 -> 30.0 Hz
CLOCK_START_TIME    equ 300                         ; seconds at the start of a life


; Name:      timer_isr
; Purpose:   timer interrupt handler (INT 08h, 30 Hz). Counts the tick and
;            chains to the original BIOS handler at its normal 18.2 Hz rate.
; Inputs:    none (called by the hardware)
; Outputs:   [timer_ticks] increased by 1
; Registers: none changed (AX and DS saved); ends with IRET, or jumps to the
;            original handler which ends with IRET
timer_isr:
    push ax
    push ds
    push cs
    pop ds                          ; DS = CS: our variables live in the code segment

    inc word [timer_ticks]          ; one more game tick

    mov ax, [bios_acc]
    add ax, TIMER_DIVISOR           ; running total of timer counts
    mov [bios_acc], ax
    jc .chain                       ; carry: 65536 counts passed, BIOS is due

    mov al, 20h
    out 20h, al                     ; end-of-interrupt to the interrupt controller
    pop ds
    pop ax
    iret

.chain:
    pop ds
    pop ax
    jmp far [cs:old_int08]          ; original handler sends the EOI and executes IRET


; Name:      install_timer
; Purpose:   save the old INT 08h vector, install timer_isr and set the timer
;            chip to TICKS_PER_SECOND. Does nothing if already installed.
; Inputs:    none (DS = CS)
; Outputs:   [old_int08] = original vector, [timer_installed] = 1
; Registers: none changed
install_timer:
    cmp word [timer_installed], 0
    jne .done                       ; already installed: never save our own vector

    push ax
    push bx
    push dx
    push es

    mov ax, 3508h                   ; DOS: get interrupt vector 08h
    int 21h                         ; ES:BX = original handler
    mov [old_int08], bx             ; offset
    mov [old_int08 + 2], es         ; segment
    mov word [bios_acc], 0

    mov dx, timer_isr
    mov ax, 2508h                   ; DOS: set interrupt vector 08h to DS:DX
    int 21h

    cli                             ; the two bytes of the divisor must not be split
    mov al, 36h                     ; channel 0, low then high byte, mode 3, binary
    out 43h, al
    mov ax, TIMER_DIVISOR
    out 40h, al                     ; low byte
    mov al, ah
    out 40h, al                     ; high byte
    sti

    mov word [timer_installed], 1

    pop es
    pop dx
    pop bx
    pop ax
.done:
    ret


; Name:      restore_timer
; Purpose:   put the original INT 08h vector back and set the timer chip to
;            its normal 18.2 Hz (divisor 0 means 65536). Safe to call when the
;            timer was never installed. Call it on EVERY exit path.
; Inputs:    none
; Outputs:   [timer_installed] = 0
; Registers: none changed
restore_timer:
    cmp word [timer_installed], 0
    je .done

    push ax
    push dx
    push ds

    cli
    lds dx, [old_int08]             ; DS:DX = original handler (DS changes here)
    mov ax, 2508h
    int 21h                         ; DOS: set interrupt vector 08h
    pop ds                          ; our DS again

    mov al, 36h
    out 43h, al
    xor al, al
    out 40h, al                     ; divisor 0 = 65536 = 18.2 Hz
    out 40h, al
    sti

    mov word [timer_installed], 0
    pop dx
    pop ax
.done:
    ret


; Name:      wait_for_tick
; Purpose:   wait until a new timer tick has arrived since the previous frame,
;            so the game loop runs at most once per tick (30 frames per second,
;            whatever the PC speed). It compares with the tick of the LAST
;            frame, so if drawing took longer than one tick the next frame
;            starts at once instead of waiting for yet another tick.
; Inputs:    none
; Outputs:   [frame_last_tick] = the tick this frame belongs to
; Registers: none changed
wait_for_tick:
    push ax
.wait:
    mov ax, [timer_ticks]
    cmp ax, [frame_last_tick]
    je .wait                        ; no new tick yet (the interrupt changes it)
    mov [frame_last_tick], ax
    pop ax
    ret


; Name:      clock_reset
; Purpose:   start a new level clock: 300 seconds, counting from now
;            (new life and new game)
; Inputs:    none
; Outputs:   [time_left] = CLOCK_START_TIME
; Registers: none changed
clock_reset:
    push ax
    mov word [time_left], CLOCK_START_TIME
    mov word [clock_sub_ticks], 0
    mov ax, [timer_ticks]
    mov [clock_last_tick], ax
    pop ax
    ret


; Name:      clock_resync
; Purpose:   forget the ticks that passed since the last update_clock. Call it
;            every frame while the clock must stay frozen (paused, dying, flag
;            touched) so that time does not jump when the game resumes.
; Inputs:    none
; Outputs:   none
; Registers: none changed
clock_resync:
    push ax
    mov ax, [timer_ticks]
    mov [clock_last_tick], ax
    pop ax
    ret


; Name:      update_clock
; Purpose:   count the ticks since the last call and take one second off the
;            level time for every TICKS_PER_SECOND ticks (never below 0)
; Inputs:    [timer_ticks], [clock_last_tick]
; Outputs:   AX = seconds left (0 means Mario must die, Section 5.10)
; Registers: AX is the result; all others unchanged
update_clock:
    push bx
    mov ax, [timer_ticks]
    mov bx, ax
    sub ax, [clock_last_tick]       ; ticks since last time (wrap-around is fine)
    mov [clock_last_tick], bx
    add [clock_sub_ticks], ax

.next_second:
    cmp word [clock_sub_ticks], TICKS_PER_SECOND
    jb .done
    sub word [clock_sub_ticks], TICKS_PER_SECOND
    cmp word [time_left], 0
    je .next_second                 ; already 0: stay at 0
    dec word [time_left]
    jmp .next_second

.done:
    mov ax, [time_left]
    pop bx
    ret
fps_frames      dw 0
fps_last_tick   dw 0
fps_shown       dw 0