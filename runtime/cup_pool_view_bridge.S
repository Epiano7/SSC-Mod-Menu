.text
// Two render-only reads of the world viewer. The original pointer remains
// the default and the substituted pointer is bounded by the same actor list.
.macro cup_pool_site name, world, result, resume
.globl \name
.def \name; .scl 2; .type 32; .endef
.seh_proc \name
\name:
 .seh_endprologue
 movq 0xc058(\world), \result
 pushfq
 pushq %rax
 movq ssc_cup_pool_view(%rip), %rax
 testq %rax, %rax
 je 1f
 cmpl $1, ssc_cup_pool_view+44(%rip)
 jne 1f
 cmpq \world, %rax
 jne 1f
 testq \result, \result
 je 1f
 cmpq ssc_cup_pool_view+8(%rip), \result
 jne 1f
 cmpl $3, 0x8a0(\result)
 jne 1f
 movl 0x7c(\result), %eax
 cmpl ssc_cup_pool_view+40(%rip), %eax
 jne 1f
 movq ssc_cup_pool_view+24(%rip), %rax
 cmpq 0xa690(\world), %rax
 jne 1f
 movq ssc_cup_pool_view+32(%rip), %rax
 cmpq 0xa698(\world), %rax
 jne 1f
 movq ssc_cup_pool_view+16(%rip), %rax
 cmpb $0, (%rax)
 jne 1f
 cmpb $1, 0x81(%rax)
 jne 1f
 movq %rax, \result
1:
 popq %rax
 popfq
 jmp *\resume(%rip)
.seh_endproc
.endm

cup_pool_site ssc_cup_pool_fill, %r9, %rcx, ssc_cup_pool_fill_resume
cup_pool_site ssc_cup_pool_text, %rsi, %r14, ssc_cup_pool_text_resume


// Preserve the renderer's native self-marker comparison. Rebase it only
// for the selected actor, inside the same world and the same actor vector.
.globl ssc_cup_map_dot
.def ssc_cup_map_dot; .scl 2; .type 32; .endef
.seh_proc ssc_cup_map_dot
ssc_cup_map_dot:
 .seh_endprologue
 movq (%rdi), %rdi
 pushq %rax
 pushq %rdx
 cmpq ssc_cup_pool_view+16(%rip), %rbx
 jne 2f
 testq %rdi, %rdi
 je 2f
 cmpq ssc_cup_pool_view+8(%rip), %rdi
 jne 2f
 cmpl $3, 0x8a0(%rdi)
 jne 2f
 movl 0x7c(%rdi), %eax
 cmpl ssc_cup_pool_view+40(%rip), %eax
 jne 2f
 movq ssc_cup_map_world_ptr(%rip), %rdx
 movq (%rdx), %rdx
 testq %rdx, %rdx
 je 2f
 cmpq ssc_cup_pool_view(%rip), %rdx
 jne 2f
 movq ssc_cup_pool_view+24(%rip), %rax
 cmpq 0xa690(%rdx), %rax
 jne 2f
 movq ssc_cup_pool_view+32(%rip), %rax
 cmpq 0xa698(%rdx), %rax
 jne 2f
 movq %rbx, %rdi
2:
 popq %rdx
 popq %rax
 cmpq %rdi, %rbx
 jmp *ssc_cup_map_dot_resume(%rip)
.seh_endproc


.globl ssc_cup_tint_gate
.def ssc_cup_tint_gate; .scl 2; .type 32; .endef
ssc_cup_tint_gate:
 movq (%rbx), %rax
 movb $0, ssc_cup_tint_drawing(%rip)
 testq %rax, %rax
 je 1f
 cmpq ssc_cup_tint_owner(%rip), %rax
 jne 1f
 cmpl $3, 0x8a0(%rax)
 jne 1f
 pushq %rdx
 movl 0x7c(%rax), %edx
 cmpl ssc_cup_tint_slot(%rip), %edx
 popq %rdx
 jne 1f
 movb $1, ssc_cup_tint_drawing(%rip)
 jmp *ssc_cup_tint_allowed(%rip)
1:
 cmpb %r13b, 0x864(%rax)
 jmp *ssc_cup_tint_normal(%rip)

.macro cup_tint_read name, resume
.globl \name
.def \name; .scl 2; .type 32; .endef
\name:
 pushfq
 cmpb $0, ssc_cup_tint_drawing(%rip)
 je 2f
 movss ssc_cup_tint_value(%rip), %xmm0
 jmp 3f
2:
 movss 0x3138(%rbx), %xmm0
3:
 popfq
 jmp *\resume(%rip)
.endm
cup_tint_read ssc_cup_tint_alpha, ssc_cup_tint_alpha_resume
cup_tint_read ssc_cup_tint_width, ssc_cup_tint_width_resume


// The renderer also receives a player slot for its per-pool numbers.
// Keep this selection consistent with the two native actor reads above.
.globl ssc_cup_pool_slot
.def ssc_cup_pool_slot; .scl 2; .type 32; .endef
ssc_cup_pool_slot:
 movl %edx, %esi
 pushfq
 pushq %rax
 pushq %rdx
 cmpl $1, ssc_cup_pool_view+44(%rip)
 jne 4f
 movq ssc_cup_map_world_ptr(%rip), %rdx
 movq (%rdx), %rdx
 testq %rdx, %rdx
 je 4f
 cmpq ssc_cup_pool_view(%rip), %rdx
 jne 4f
 movq ssc_cup_pool_view+24(%rip), %rax
 cmpq 0xa690(%rdx), %rax
 jne 4f
 movq ssc_cup_pool_view+32(%rip), %rax
 cmpq 0xa698(%rdx), %rax
 jne 4f
 movq 0xc058(%rdx), %rax
 testq %rax, %rax
 je 4f
 cmpq ssc_cup_pool_view+8(%rip), %rax
 jne 4f
 cmpl $3, 0x8a0(%rax)
 jne 4f
 cmpl %esi, 0x78(%rax)
 jne 4f
 movl 0x7c(%rax), %eax
 cmpl ssc_cup_pool_view+40(%rip), %eax
 jne 4f
 movl %eax, %esi
4:
 popq %rdx
 popq %rax
 popfq
 movl %esi, -0x74(%rbp)
 jmp *ssc_cup_pool_slot_resume(%rip)


// Select the stock friendly color for an already-visible label when the
// followed actor owns the chemical. Leave all world visibility tests alone.
.globl ssc_cup_chem_color
.def ssc_cup_chem_color; .scl 2; .type 32; .endef
ssc_cup_chem_color:
 testb %r14b, %r14b
 jne 7f
 pushq %rax
 pushq %rdx
 pushq %rcx
 movq 0x50(%rdi), %rax
 call .Lcup_friendly_projection
 popq %rcx
 popq %rdx
 popq %rax
 jc 7f
 testb %r14b, %r14b
 jmp *ssc_cup_chem_stock(%rip)
7:
 jmp *ssc_cup_chem_friendly(%rip)


.globl ssc_cup_tint_setting
.def ssc_cup_tint_setting; .scl 2; .type 32; .endef
ssc_cup_tint_setting:
 cmpb $0, ssc_cup_tint_drawing(%rip)
 jne 1f
 pushq %rax
 movq ssc_cup_tint_setting_address(%rip), %rax
 cmpb %r13b, (%rax)
 popq %rax
 jmp *ssc_cup_tint_setting_resume(%rip)
1:
 jmp *ssc_cup_tint_setting_allowed(%rip)

.globl ssc_cup_smooth_health
.def ssc_cup_smooth_health; .scl 2; .type 32; .endef
ssc_cup_smooth_health:
 pushfq
 cmpq ssc_cup_smooth_context(%rip), %r14
 jne 1f
 movss ssc_cup_smooth_hp_fill(%rip), %xmm7
 jmp 2f
1:
 movss (%rax), %xmm7
2:
 movss %xmm7, -0x7c(%rbp)
 popfq
 jmp *ssc_cup_smooth_health_resume(%rip)

.macro cup_smooth_shield name, resume
.globl \name
.def \name; .scl 2; .type 32; .endef
\name:
 pushfq
 cmpq ssc_cup_smooth_context(%rip), %r14
 jne 1f
 movss ssc_cup_smooth_shield(%rip), %xmm0
 jmp 2f
1:
 movss 0x13a8(%rdx), %xmm0
2:
 popfq
 jmp *\resume(%rip)
.endm
cup_smooth_shield ssc_cup_smooth_shield_gate, ssc_cup_smooth_shield_gate_resume
cup_smooth_shield ssc_cup_smooth_shield_fill, ssc_cup_smooth_shield_fill_resume


// Input is an already visible actor. Return carry only for the followed
// player or one of their allies with a still-matching native camera context.
.Lcup_friendly_projection:
 cmpq ssc_cup_pool_view+24(%rip), %rax
 jb 1f
 cmpq ssc_cup_pool_view+32(%rip), %rax
 jae 1f
 movl 0x78(%rax), %ecx
 cmpl $2048, %ecx
 jae 1f
 leaq ssc_cup_visible_team(%rip), %rdx
 cmpq (%rdx,%rcx,8), %rax
 jne 1f
 movq ssc_cup_map_world_ptr(%rip), %rdx
 movq (%rdx), %rdx
 testq %rdx, %rdx
 je 1f
 cmpq ssc_cup_pool_view(%rip), %rdx
 jne 1f
 movq ssc_cup_pool_view+24(%rip), %rax
 cmpq 0xa690(%rdx), %rax
 jne 1f
 movq ssc_cup_pool_view+32(%rip), %rax
 cmpq 0xa698(%rdx), %rax
 jne 1f
 movq 0xc058(%rdx), %rax
 testq %rax, %rax
 je 1f
 cmpq ssc_cup_pool_view+8(%rip), %rax
 jne 1f
 cmpl $3, 0x8a0(%rax)
 jne 1f
 movl 0x7c(%rax), %ecx
 cmpl ssc_cup_pool_view+40(%rip), %ecx
 jne 1f
 stc
 ret
1:
 clc
 ret

.globl ssc_cup_map_team_color
.def ssc_cup_map_team_color; .scl 2; .type 32; .endef
ssc_cup_map_team_color:
 pushfq
 pushq %rax
 pushq %rdx
 pushq %rcx
 movq %rbx, %rax
 call .Lcup_friendly_projection
 popq %rcx
 popq %rdx
 jnc 1f
 movq ssc_cup_ally_rgb(%rip), %rax
 movss 0(%rax), %xmm8
 movss 4(%rax), %xmm9
 movss 8(%rax), %xmm10
 popq %rax
 popfq
 jmp *ssc_cup_map_team_draw(%rip)
1:
 movq ssc_cup_enemy_rgb(%rip), %rax
 movss (%rax), %xmm8
 popq %rax
 popfq
 jmp *ssc_cup_map_team_resume(%rip)


.globl ssc_cup_world_hp_color
.def ssc_cup_world_hp_color; .scl 2; .type 32; .endef
ssc_cup_world_hp_color:
 pushfq
 pushq %rax
 pushq %rdx
 pushq %rcx
 movq %rdi, %rax
 call .Lcup_friendly_projection
 popq %rcx
 popq %rdx
 popq %rax
 jnc 1f
 popfq
 jmp *ssc_cup_world_hp_draw(%rip)
1:
 popfq
 testb %bl, %bl
 jne 2f
 jmp *ssc_cup_world_hp_resume(%rip)
2:
 jmp *ssc_cup_world_hp_draw(%rip)

// These sites select RGBA for native effects that the game already creates.
// The rest of the event, including its owner, remains in the native path.
.macro cup_check_effect_owner
 pushfq
 pushq %rax
 pushq %rdx
 pushq %rcx
 cmpq ssc_cup_pool_view(%rip), %r15
 jne 8f
 movq %rbx, %rax
 call .Lcup_friendly_projection
 jmp 9f
8:
 clc
9:
 popq %rcx
 popq %rdx
.endm

.globl ssc_cup_radiate_color
.def ssc_cup_radiate_color; .scl 2; .type 32; .endef
ssc_cup_radiate_color:
 cup_check_effect_owner
 jnc 1f
 movq ssc_cup_radiate_friendly_red(%rip), %rax
 movss (%rax), %xmm6
 movaps %xmm13, %xmm12
1:
 popq %rax
 popfq
 movq 0x2cd8(%rbx), %rax
 jmp *ssc_cup_radiate_color_resume(%rip)

.globl ssc_cup_poison_trail_color
.def ssc_cup_poison_trail_color; .scl 2; .type 32; .endef
ssc_cup_poison_trail_color:
 cup_check_effect_owner
 movq ssc_cup_poison_enemy_color(%rip), %rax
 jnc 1f
 movq ssc_cup_poison_friendly_color(%rip), %rax
1:
 movaps (%rax), %xmm6
 popq %rax
 popfq
 jmp *ssc_cup_poison_color_resume(%rip)


// This checks the current local spectator before changing any HUD draw.
.Lcup_spectator_hud:
 testq %rcx, %rcx
 je 1f
 cmpq ssc_cup_hud_viewer(%rip), %rcx
 jne 1f
 movq ssc_cup_map_world_ptr(%rip), %rax
 movq (%rax), %rax
 cmpq ssc_cup_hud_world(%rip), %rax
 jne 1f
 cmpl $3, 0x8a0(%rcx)
 jne 1f
 stc
 ret
1:
 clc
 ret

.globl ssc_cup_late_draft_cards
.def ssc_cup_late_draft_cards; .scl 2; .type 32; .endef
ssc_cup_late_draft_cards:
 movq (%rcx), %rcx
 pushq %rax
 call .Lcup_spectator_hud
 popq %rax
 jc 1f
 testq %rcx, %rcx
 jmp *ssc_cup_late_draft_resume(%rip)
1:
 jmp *ssc_cup_late_draft_empty(%rip)

.globl ssc_cup_spectating_banner
.def ssc_cup_spectating_banner; .scl 2; .type 32; .endef
ssc_cup_spectating_banner:
 pushfq
 cmpb $0, ssc_cup_hide_banner(%rip)
 je 1f
 pushq %rax
 pushq %rcx
 movq %r15, %rcx
 call .Lcup_spectator_hud
 popq %rcx
 popq %rax
 jc 2f
1:
 popfq
 movq -0x68(%rbp), %rdx
 movq -0x70(%rbp), %rcx
 jmp *ssc_cup_banner_resume(%rip)
2:
 popfq
 jmp *ssc_cup_banner_skip(%rip)

.globl ssc_cup_hearts_tail
.def ssc_cup_hearts_tail; .scl 2; .type 32; .endef
ssc_cup_hearts_tail:
 pushfq
 cmpq ssc_cup_hearts_context(%rip), %rsi
 je 1f
 popfq
 leaq 0x2da0(%rsi), %rbx
 jmp *ssc_cup_hearts_resume(%rip)
1:
 popfq
 jmp *ssc_cup_hearts_cleanup(%rip)
