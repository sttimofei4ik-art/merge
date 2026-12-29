set pagination off
set confirm off
run
echo \n=== CRASH ===\n
bt 8
echo \n--- frame 0 regs ---\n
info registers eax ebx ecx edx esi edi eip
echo \n--- frame 2 ---\n
frame 2
info registers ebp
echo arg1:\n
x/s *(char**)($ebp+8)
echo arg2:\n
x/wx $ebp+12
echo [ebp-0x110] (parsed buffer):\n
x/wx $ebp-0x110
set $buf = *(char**)($ebp-0x110)
x/s $buf
echo [ebp-0x118] (len):\n
x/wx $ebp-0x118
echo [ebp-0xe8] (the result of 0x101e1240?):\n
x/wx $ebp-0x94
echo [ebp-0x90]:\n
x/wx $ebp-0x90
