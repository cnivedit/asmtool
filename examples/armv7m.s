movs r0, #1
adds r0, #2
subs r0, #1
cmp r0, #2
loop:
subs r0, #1
bne loop
ands r0, r1
eors r0, r1
lsls r0, r1
lsrs r0, r1
asrs r0, r1
adcs r0, r1
sbcs r0, r1
rors r0, r1
orrs r0, r1
bics r0, r1
mvns r0, r1
adds r0, r1, r2
subs r0, r1, r2
bne #2
bx lr
nop
