# Used by scripts/repro_bug.py. @GDB_PORT@ is substituted before gdb starts.
set pagination off
set confirm off
target remote 127.0.0.1:@GDB_PORT@

echo \n=== Memory layout: what sits right after the line buffer? ===\n
print sizeof(ctx.line)
print &ctx.line[63]
print &ctx.line[64]
print &ctx.commands

# Value changes to 0 only if something other than ctx.commands++ writes it.
watch ctx.commands if ctx.commands == 0
continue

echo \n=== Watchpoint hit: who just wrote ctx.commands? ===\n
bt 2
echo \n--- state after the faulting store ---\n
print/x ctx.commands
print (void *)&ctx.line[64] == (void *)&ctx.commands
echo \nInstructions just executed (the last one is the store):\n
x/3i $pc-8
echo \nSource around the stop:\n
list 74,80
kill
quit
