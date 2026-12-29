set pagination off
set confirm off
run
echo \n=== CRASH ===\n
bt 20
info registers eax ebx ecx edx esi edi eip esp ebp
x/32wx $esp
x/16i $eip-32
info sharedlibrary
