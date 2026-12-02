global outb
global inb

; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] return address
outb:
    mov al, [esp + 8]
    mov dx, [esp + 4]
    out dx, al
    ret

; inb - returns a byte from the given I/O port
; stack: [esp + 4] the address of the I/O port
;        [esp    ] the return address
inb:
    mov dx, [esp + 4]   ; move the address of the I/O port to dx
    in  al, dx          ; read a byte from the I/O port into al
    ret                 ; the read byte is returned in al
