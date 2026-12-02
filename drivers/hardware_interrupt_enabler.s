global enable_hardware_interrupts
enable_hardware_interrupts:
    sti
    ret

global disable_hardware_interrupts
disable_hardware_interrupts:
    cli
    ret

; sti only takes effect after the NEXT instruction, so no interrupt can slip
; in between "sti" and "hlt": a pending key press wakes the hlt instead.
global wait_for_interrupt
wait_for_interrupt:
    sti
    hlt
    cli
    ret
