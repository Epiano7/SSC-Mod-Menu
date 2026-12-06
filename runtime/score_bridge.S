// Exact-build scoreboard name call sites keep the identity-bearing row in RDI.
// Forward all 14 native arguments and pass that row as argument 15. Windows x64
// unwind information covers the extra frame; nonvolatile registers are untouched.
.text
.macro cup_score_bridge name, styled
.globl \name
.def \name; .scl 2; .type 32; .endef
.seh_proc \name
\name:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %rdi, 0x70(%rsp)
    movl $\styled, 0x78(%rsp)
    call ssc_score_draw
    addq $0x88, %rsp
    ret
.seh_endproc

.endm
cup_score_bridge ssc_score_bridge, 0
cup_score_bridge ssc_score_styled_bridge, 1

// Verified chat sender in R13 and actor-attached name owner in R15.
.text
.globl ssc_chat_name_bridge
.def ssc_chat_name_bridge; .scl 2; .type 32; .endef
.seh_proc ssc_chat_name_bridge
ssc_chat_name_bridge:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %r13, 0x70(%rsp)
    call ssc_chat_name_draw
    addq $0x88, %rsp
    ret
.seh_endproc

.text
.globl ssc_actor_name_bridge
.def ssc_actor_name_bridge; .scl 2; .type 32; .endef
.seh_proc ssc_actor_name_bridge
ssc_actor_name_bridge:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %r15, 0x70(%rsp)
    call ssc_actor_name_draw
    addq $0x88, %rsp
    ret
.seh_endproc

// Modifier chooser name: verified actor owner in RBX.
.text
.globl ssc_modifier_name_bridge
.def ssc_modifier_name_bridge; .scl 2; .type 32; .endef
.seh_proc ssc_modifier_name_bridge
ssc_modifier_name_bridge:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %rbx, 0x70(%rsp)
    call ssc_actor_name_draw
    addq $0x88, %rsp
    ret
.seh_endproc

// Showdown participant owner is RDI, preserved by the native formatter.
.text
.globl ssc_showdown_name_bridge
.def ssc_showdown_name_bridge; .scl 2; .type 32; .endef
.seh_proc ssc_showdown_name_bridge
ssc_showdown_name_bridge:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %rdi, 0x70(%rsp)
    call ssc_showdown_name_draw
    addq $0x88, %rsp
    ret
.seh_endproc

// Vehicle render owner is RSI; C++ validates its occupant pointer.
.text
.globl ssc_vehicle_name_bridge
.def ssc_vehicle_name_bridge; .scl 2; .type 32; .endef
.seh_proc ssc_vehicle_name_bridge
ssc_vehicle_name_bridge:
    subq $0x88, %rsp
    .seh_stackalloc 0x88
    .seh_endprologue
    movq 0xb0(%rsp), %rax
    movq %rax, 0x20(%rsp)
    movq 0xb8(%rsp), %rax
    movq %rax, 0x28(%rsp)
    movq 0xc0(%rsp), %rax
    movq %rax, 0x30(%rsp)
    movq 0xc8(%rsp), %rax
    movq %rax, 0x38(%rsp)
    movq 0xd0(%rsp), %rax
    movq %rax, 0x40(%rsp)
    movq 0xd8(%rsp), %rax
    movq %rax, 0x48(%rsp)
    movq 0xe0(%rsp), %rax
    movq %rax, 0x50(%rsp)
    movq 0xe8(%rsp), %rax
    movq %rax, 0x58(%rsp)
    movq 0xf0(%rsp), %rax
    movq %rax, 0x60(%rsp)
    movq 0xf8(%rsp), %rax
    movq %rax, 0x68(%rsp)
    movq %rsi, 0x70(%rsp)
    call ssc_vehicle_name_draw
    addq $0x88, %rsp
    ret
.seh_endproc
