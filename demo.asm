    set v0, 0xFF
    shr v0
    set v0, 0xFF
    shl v0

    set v0, 1


    set v0, 0
    set v1, 0
    set i, sprite1
    set v9, 1
    se v9, v0
    set i, sprite2
    putsprite v0, v1, 2
loop:
    getkey v5
    jump loop

sprite1:
    byte 0xFF, 0x99
sprite2:
    byte 0xF0, 0x0F    
