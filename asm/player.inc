ifndef playerInc
.data
playerInc equ 1

.code
;args: void
;returns player position in xmm0
PlayerPos proc
	mov rcx, qword ptr [mainCarModel]
	sub rsp, 20h
	call GetModelPosition
	add rsp, 20h
	ret
PlayerPos endp

;TODO: make function.
;args: void
;returns player forward in xmm0
PlayerForward proc
	
	ret
PlayerForward endp

;args: void
;returns void
PlayerUpdate proc
	PushXmm xmm6

	call DeltaTime
	mulss xmm0, real4 ptr [negOne]
	movss xmm6, xmm0

	mov ecx, KEYCODE_UP
	call GetKey
	cvtsi2ss xmm1, eax
	movss xmm0, xmm6
	mulss xmm0, xmm1

	vbroadcastss ymm0, xmm0
	mulps xmm0, xmmword ptr [worldForward]
	mov rax, qword ptr [mainCarModel]
	AddModelPosition rax, xmm0

	PopXmm xmm6
	ret
PlayerUpdate endp
endif