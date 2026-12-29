set pagination off
set confirm off
set breakpoint pending on
break _wassert
run
echo \n=== _wassert HIT ===\n
info registers eip esp ebp eax ebx ecx edx esi edi
x/64wx $esp
echo \n--- sharedlibs ---\n
info sharedlibrary
