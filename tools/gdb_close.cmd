set pagination off
set confirm off
break *0x100071c5
commands
 silent
 echo \n=== CLOSE-ASSERT HIT ===\n
 info registers eax ebx ecx edx esi edi ebp esp
 x/8wx $ebx
 x/s *(void**)$ebx
 bt 25
 kill
 quit
end
run
