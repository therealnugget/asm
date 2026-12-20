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

;args: void
;returns player forward in xmm0
PlayerForward proc

	ret
PlayerForward endp

;args: void
;returns void
PlayerUpdate proc

	ret
PlayerUpdate endp
endif