ifndef playerInc
include physics.inc
.data
playerInc equ 1
speed real4 1.9

linearVelocity real4 0.0
linearFriction real4 0.02
maxLinearSpeed real4 27.0

cameraFollowSpeed real4 50.0
cameraFollowRotSpeed real4 20.0
cameraDesiredRotY real4 0.0

angularVelocity real4 0.0
angularFriction real4 0.05

rotationSpeed real4 130.0
align 16
playerForward real4 0.0, 0.0, 0.0, 0.0
temp real4 0.7853981634

.code
;args: void
;returns player position relative to the camera in xmm0
ExactPlayerPos proc
	mov rcx, qword ptr [mainCarModel]
	sub rsp, 20h
	call GetModelPosition

	xor rdx, rdx
	movss xmm2, real4 ptr [camRotationX]
	movss xmm3, real4 ptr [camRotationY]
	call RotateVector2

	add rsp, 20h
	ret
ExactPlayerPos endp

;args: void
;returns player position relative to the camera in xmm0
GetPlayerPos proc
	mov rcx, qword ptr [mainCarModel]
	sub rsp, 20h
	call GetModelPosition
	add rsp, 20h
	ret
GetPlayerPos endp

PlayerStart proc
	movups xmm0, xmmword ptr [worldForward]
	movups xmmword ptr [playerForward], xmm0

	lea rcx, [playerForward]
	movss xmm3, real4 ptr [temp]
	xorpd xmm2, xmm2
	xor rdx, rdx
	call RotateVector
	ret
PlayerStart endp

PlayerEarlyUpdate proc
	sub rsp, 20h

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
	addss xmm1, real4 ptr [angularVelocity]
	movss real4 ptr [angularVelocity], xmm1
	
	movss xmm0, real4 ptr [angularVelocity]
	mulss xmm0, real4 ptr [negOne]
	mov rax, qword ptr [mainCarModel]
	movss real4 ptr (model ptr [rax]).rotationY, xmm0

	movss xmm1, real4 ptr [cameraDesiredRotY]
	subss xmm1, xmm0
	movss real4 ptr [cameraDesiredRotY], xmm1
	
	movss xmm0, real4 ptr [camRotationY]
	movss xmm1, real4 ptr [cameraDesiredRotY]
	movss xmm2, real4 ptr [cameraFollowRotSpeed]
	call VecLerpByDT
	
	movss real4 ptr [camRotationY], xmm0
	movss xmm1, real4 ptr [cameraDesiredRotY]
	subss xmm1, xmm0
	movss real4 ptr [cameraDesiredRotY], xmm1

	movss xmm0, real4 ptr [angularVelocity]
	vmulss xmm1, xmm0, real4 ptr [angularFriction]
	subss xmm0, xmm1
	movss real4 ptr [angularVelocity], xmm0
	
	call ExactPlayerPos
	subps xmm0, xmmword ptr [carBodyPosition]
	mulps xmm0, xmmword ptr [negOneVec]
	movups xmm1, xmm0
	xorpd xmm0, xmm0
	movss xmm2, real4 ptr [cameraFollowSpeed]
	vbroadcastss ymm2, xmm2
	call VecLerpByDT
	movss real4 ptr [cameraInputX], xmm0
	insertps xmm0, xmm0, INSERT_1_TO_0
	movss real4 ptr [cameraInputY], xmm0
	insertps xmm0, xmm0, INSERT_2_TO_0
	movss real4 ptr [cameraInputZ], xmm0

	movss xmm0, real4 ptr [cameraInputX]
	insertps xmm0, real4 ptr [cameraInputY], INSERT_0_TO_1
	insertps xmm0, real4 ptr [cameraInputZ], INSERT_0_TO_2
	subps xmm0, xmmword ptr [worldOrigin]
	movups xmmword ptr [worldOrigin], xmm0

	add rsp, 20h
	ret
PlayerEarlyUpdate endp

;args: void
;returns void
PlayerUpdate proc
	push rbx
	PushXmm xmm6

	movups xmm0, xmmword ptr [worldForward]
	xor rdx, rdx
	mov rax, qword ptr [mainCarModel]
	movss xmm3, real4 ptr (model ptr [rax]).cumRotationY
	subss xmm3, real4 ptr [camRotationY]
	movss real4 ptr (model ptr [rax]).cumRotationY, xmm3;TODO: change this
	xorpd xmm2, xmm2
	call RotateVector2

	Vec3NormalizeMacro xmm0, xmm1, xmm2
	movups xmm6, xmm0

	mov ecx, KEYCODE_W
	call GetKey
	mov ebx, eax
	mov ecx, KEYCODE_S
	call GetKey
	sub eax, ebx

	cvtsi2ss xmm0, eax
	mulss xmm0, real4 ptr [speed]

	addss xmm0, real4 ptr [linearVelocity]
	
	vmulss xmm1, xmm0, real4 ptr [linearFriction]
	subss xmm0, xmm1

	movss xmm1, real4 ptr [maxLinearSpeed]
	minss xmm0, xmm1
	mulss xmm1, real4 ptr [negOne]
	maxss xmm0, xmm1

	movss real4 ptr [linearVelocity], xmm0

	vbroadcastss ymm0, xmm0
	mulps xmm0, xmm6
	mov rdx, qword ptr [mainCarModel]
	mov rdx, qword ptr (model ptr [rdx]).rb
	SetVelocity rdx, xmm0

	PopXmm xmm6
	pop rbx
	ret
PlayerUpdate endp

endif