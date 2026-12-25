# The calls out of the game, and its threads. The game's code is x32: 32-bit pointers, 64-bit registers, System V calls.
    .text

# ---------------------------------------------------------------- the program's functions, in the order of PC_hostTable
# They run on the console's stack, so that the game's stacks hold nothing but the game's own addresses: a save state keeps
# them as they are.
    .macro HOST name index
    .globl \name
    .type \name, @function
\name:
    movq (PC_hostTable + 8 * \index)(%rip), %rax
    jmp PC_call
    .size \name, . - \name
    .endm

    .set TURN_OVER, 12                  # PCShared::turnOver
    .set KEPT_LIMIT, 168                # where nsmb_enter has the bounds of the console's stack
    .set KEPT_BASE, 176
    .set LEAVE, 17                      # nsmb_leave in PC_hostTable

    .type PC_call, @function
PC_call:
    pushq %rbp
    movq %rsp, %rbp
    movq %rsp, PC_callStack(%rip)
    movq PC_hostStack(%rip), %rsp
    movq KEPT_LIMIT(%rsp), %r10
    movq %r10, %gs:0x10
    movq KEPT_BASE(%rsp), %r10
    movq %r10, %gs:0x08
    call *%rax
    movq %rbp, %rsp
    movq $PC_stacks, %gs:0x10
    movq $PC_scratch, %gs:0x08
    cmpl $0, (PC_shared + TURN_OVER)(%rip)
    jne 1f
    popq %rbp
    ret
1:  pushq %rax
    call PC_giveBack
    popq %rax
    popq %rbp
    ret
    .size PC_call, . - PC_call

# The console's turn. It comes back here through nsmb_enter.
    .type PC_giveBack, @function
PC_giveBack:
    pushq %rbx
    pushq %rbp
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, PC_gameStack(%rip)
    movq PC_hostStack(%rip), %rsp
    jmpq *(PC_hostTable + 8 * LEAVE)(%rip)
    .size PC_giveBack, . - PC_giveBack

    .bss
    .balign 8
    .globl PC_gameStack, PC_hostStack, PC_callStack
PC_gameStack: .quad 0                   # where the game goes on
PC_hostStack: .quad 0                   # where the console goes on
PC_callStack: .quad 0                   # the game's when it called the program last
    .text

    HOST PCH_read8 0
    HOST PCH_read16 1
    HOST PCH_read32 2
    HOST PCH_write8 3
    HOST PCH_write16 4
    HOST PCH_write32 5
    HOST PCH_copySome 6
    HOST PCH_fillSome 7
    HOST PCH_sendSome 8
    HOST PCH_halt 9
    HOST PCH_wait 10
    HOST PCH_loadModule 11
    HOST PCH_overlayInfo 12
    HOST PCH_reset 13
    HOST PCH_stop 14
    HOST PCH_log 15
    HOST PCH_event 16

# ---------------------------------------------------------------- threads
# OSContext: the status at 0, then r0-r12 from 4 on, sp at 0x38, lr at 0x3C, pcPlus4 at 0x40.
# The six registers that a function keeps are at 8 to 0x37.

    .globl OS_SaveContext
    .type OS_SaveContext, @function
OS_SaveContext:                         # false; true when OS_LoadContext goes on here
    movl PC_status(%rip), %eax
    movl %eax, (%edi)
    movq %rbx, 0x08(%edi)
    movq %rbp, 0x10(%edi)
    movq %r12, 0x18(%edi)
    movq %r13, 0x20(%edi)
    movq %r14, 0x28(%edi)
    movq %r15, 0x30(%edi)
    leaq 8(%rsp), %rax
    movl %eax, 0x38(%edi)
    movq (%rsp), %rax
    movl %eax, 0x40(%edi)
    xorl %eax, %eax
    ret
    .size OS_SaveContext, . - OS_SaveContext

    .globl OS_LoadContext
    .type OS_LoadContext, @function
OS_LoadContext:
    movl (%edi), %eax
    movl %eax, PC_status(%rip)
    movq 0x08(%edi), %rbx
    movq 0x10(%edi), %rbp
    movq 0x18(%edi), %r12
    movq 0x20(%edi), %r13
    movq 0x28(%edi), %r14
    movq 0x30(%edi), %r15
    movl 0x38(%edi), %eax
    movq %rax, %rsp
    movl 0x40(%edi), %ecx
    movl $1, %eax
    jmpq *%rcx
    .size OS_LoadContext, . - OS_LoadContext

# A thread's first turn: %edi is still its context, with the argument in r0, the function in r1 and what comes after in lr.
    .globl PC_startThread
    .type PC_startThread, @function
PC_startThread:
    movl 0x3C(%edi), %eax
    pushq %rax
    movl 0x08(%edi), %ecx
    movl 0x04(%edi), %edi
    jmpq *%rcx
    .size PC_startThread, . - PC_startThread

    .section .note.GNU-stack,"",@progbits
