ifndef playerInc
.data
align 16
cameraOffset real4 0.0, -2.5, -1.5, 0.0
playerInc equ 1
speed real4 30.0
cameraFollowSpeed real4 130.0
rotationSpeed real4 900.0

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

PlayerEarlyUpdate proc
	mov ecx, KEYCODE_A
	call GetKey
	mov ebx, eax
	mov ecx, KEYCODE_D
	call GetKey
	sub ebx, eax

	call DeltaTime
	cvtsi2ss xmm1, ebx
	mulss xmm1, real4 ptr [rotationSpeed]
	mulss xmm1, xmm0
	mulss xmm1, xmm0
	vbroadcastss ymm1, xmm1
	movss real4 ptr [camRotationY], xmm1
	ret
PlayerEarlyUpdate endp

;args: void
;returns void
PlayerUpdate proc
	push rbx
	PushXmm xmm6

	mov ecx, KEYCODE_W
	call GetKey
	mov ebx, eax
	mov ecx, KEYCODE_S
	call GetKey
	sub eax, ebx
	cvtsi2ss xmm0, eax
	mulss xmm0, real4 ptr [speed]

	vbroadcastss ymm0, xmm0
	mulps xmm0, xmmword ptr [worldForward]
	mov rdx, qword ptr [mainCarModel]
	mov rdx, (model ptr [rdx]).rb
	call AddForce

	mov rcx, qword ptr [mainCarModel]
	call GetModelPosition
	subps xmm0, xmmword ptr [carBodyPosition]
	mulps xmm0, xmmword ptr [negOneVec]
	movups xmm1, xmm0
	;xorpd xmm0, xmm0
	;movss xmm2, real4 ptr [cameraFollowSpeed]
	;vbroadcastss ymm2, xmm2
	;call VecLerpByDT
	movss real4 ptr [cameraInputX], xmm0
	insertps xmm0, xmm0, INSERT_1_TO_0
	movss real4 ptr [cameraInputY], xmm0
	insertps xmm0, xmm0, INSERT_2_TO_0
	movss real4 ptr [cameraInputZ], xmm0

	PopXmm xmm6
	pop rbx
	ret
PlayerUpdate endp

endif