// asm_entry calls two functions the parser can find only by following the
// calls.  Hand-written assembly often labels a function without marking it
// as one.  Such a label becomes a symbol of type STT_NOTYPE, and Symtab makes
// no Function from it.

	.text

	.globl  asm_entry
	.type   asm_entry, @function
asm_entry:
	pushq   %rbp
	call    labelled_helper
	movl    %eax, %ebp
	call    1f
	addl    %ebp, %eax
	popq    %rbp
	ret
	.size   asm_entry, .-asm_entry

// A plain label: a symbol, but not a function symbol.
labelled_helper:
	movl    $7, %eax
	ret

// No symbol at all.
1:
	movl    $9, %eax
	ret

	.section .note.GNU-stack,"",@progbits
