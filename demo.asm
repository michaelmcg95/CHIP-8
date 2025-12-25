    set v0, 0
    set v1, 0
    set i, sprite1
    set vA, A
begin:
    clrscr
    skipnk vA
    jump draw
    jump begin
draw:

    putsprite v0, v1, 2
wait:
    getkey vD
    jump wait

sprite1:
    byte 0xFF, 0x99
sprite2:
    byte 0xF0, 0x0F    
