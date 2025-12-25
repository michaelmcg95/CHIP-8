    set i, sprite1
    load 2
    bcd v1
    set v5, 0x23

    set v1, 0
    set v2, 0
    font v5
    putsprite v1, v2, 5
wait:
    getkey vD
    jump wait

sprite1:
    byte 0xFF, 0x99
sprite2:
    byte 0xF0, 0x0F    
