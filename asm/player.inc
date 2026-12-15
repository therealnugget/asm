ifndef playerInc
.data
playerInc equ 1

.code
;args: void
;returns player position in xmm0
PlayerPos proc
	mov rax, qword ptr [mainCarModel]
	mov rax, (model ptr [rax]).cubes
	movups xmm0, (Cube ptr [rax]).centre
	ret
PlayerPos endp
endif