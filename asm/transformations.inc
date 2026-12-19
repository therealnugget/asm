ifndef transformationsInc
.data
transformationsInc equ 1

.code
ResetPosOrigin macro ymmPosition, ymmIntemediate1, xmmIntermediate1, intGPR, centreOffset
	movss xmmIntermediate1, real4 ptr [intGPR + sizeof real4 * centreOffset]
	vbroadcastss ymmIntemediate1, xmmIntermediate1
	vsubps ymmPosition, ymmPosition, ymmIntemediate1
endm

AddPosOrigin macro ymmPosition, ymmIntemediate1, xmmIntermediate1, intGPR, centreOffset
	movss xmmIntermediate1, real4 ptr [intGPR + sizeof real4 * centreOffset]
	vbroadcastss ymmIntemediate1, xmmIntermediate1
	vaddps ymmPosition, ymmPosition, ymmIntemediate1
endm

RotateCube macro ymmPosition1, ymmPosition2, ymmPosition3
	vmovups ymmword ptr [rbp - sizeof ymmword * 1], ymmPosition1;;;x
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymmPosition2;;;y
	vmovups ymmword ptr [rbp - sizeof ymmword * 3], ymmPosition3;;;z

	RotateVertices rbp, rotated_points_loc_scale_cube, 0
	RotateVertices rbp, rotated_points_loc_scale_cube, 1
	RotateVertices rbp, rotated_points_loc_scale_cube, 2
	RotateVertices rbp, rotated_points_loc_scale_cube, 3

	RotateVertices rbp, rotated_points_loc_scale_cube, 4
	RotateVertices rbp, rotated_points_loc_scale_cube, 5
	RotateVertices rbp, rotated_points_loc_scale_cube, 6
	RotateVertices rbp, rotated_points_loc_scale_cube, 7
	
	vmovups ymmPosition1, ymmword ptr [rotated_points_loc_scale_cube - sizeof ymmword * 1]
	vmovups ymmPosition2, ymmword ptr [rotated_points_loc_scale_cube - sizeof ymmword * 2]
	vmovups ymmPosition3, ymmword ptr [rotated_points_loc_scale_cube - sizeof ymmword * 3]
endm

;xmm0: scale (real4), rdx: ptr to Sphere struct data
ScaleSphere proc
	movss xmm1, real4 ptr (Sphere ptr [rdx]).radiusSqr
	mulss xmm0, xmm1
	movss real4 ptr (Sphere ptr [rdx]).radiusSqr, xmm0
	ret
ScaleSphere endp

;xmm0: scale (x, y, z, dummy) (dummy is highest part), rdx: ptr to Cube struct data
ScaleCube proc
	push rbx
	push r12
	PushXmm xmm6
	PushXmm xmm7
	PushXmm xmm8
	push rbp
	mov rbp, rsp
	sub rsp, sizeof ymmword * 10 + sizeof xmmword

	movups xmm8, xmm0
	mov r12, rdx

	vmovups ymm4, ymmword ptr (Cube ptr [r12]).xVert
	vmovups ymm5, ymmword ptr (Cube ptr [r12]).yVert
	vmovups ymm2, ymmword ptr (Cube ptr [r12]).zVert
	
	lea rax, (Cube ptr [r12]).centre
	ResetPosOrigin ymm4, ymm3, xmm3, rax, 0
	ResetPosOrigin ymm5, ymm3, xmm3, rax, 1
	ResetPosOrigin ymm2, ymm3, xmm3, rax, 2

	rotated_points_loc_scale_cube equ rbp - sizeof ymmword * 3
	movss xmm6, real4 ptr (Cube ptr [r12]).rotationX
	mulss xmm6, real4 ptr [negOne]
	movss xmm7, real4 ptr (Cube ptr [r12]).rotationY
	mulss xmm7, real4 ptr [negOne]
	RotateCube ymm4, ymm5, ymm2

	insertps xmm3, xmm8, INSERT_0_TO_0
	vbroadcastss ymm3, xmm3
	vmulps ymm4, ymm4, ymm3

	insertps xmm3, xmm8, INSERT_1_TO_0
	vbroadcastss ymm3, xmm3
	vmulps ymm5, ymm5, ymm3

	insertps xmm3, xmm8, INSERT_2_TO_0
	vbroadcastss ymm3, xmm3
	vmulps ymm2, ymm2, ymm3

	movss xmm6, real4 ptr (Cube ptr [r12]).rotationX
	movss xmm7, real4 ptr (Cube ptr [r12]).rotationY
	RotateCube ymm4, ymm5, ymm2
	
	lea rax, (Cube ptr [r12]).centre
	AddPosOrigin ymm4, ymm3, xmm3, rax, 0
	AddPosOrigin ymm5, ymm3, xmm3, rax, 1
	AddPosOrigin ymm2, ymm3, xmm3, rax, 2

	vmovups ymmword ptr (Cube ptr [r12]).xVert, ymm4
	vmovups ymmword ptr (Cube ptr [r12]).yVert, ymm5
	vmovups ymmword ptr (Cube ptr [r12]).zVert, ymm2

	mov rsp, rbp
	pop rbp
	PopXmm xmm8
	PopXmm xmm7
	PopXmm xmm6
	pop r12
	pop rbx
	ret
ScaleCube endp

;;moves a cube to a new location
;;xmm0: position (x, y, z, dummy) (dummy is highest part), rdx: ptr to Cube struct data
SetCubePosition proc
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword
	movups xmmword ptr [rbp - sizeof xmmword], xmm6

	lea rax, (Cube ptr [rdx]).centre
	vmovups ymm3, (Cube ptr [rdx]).xVert
	vmovups ymm4, (Cube ptr [rdx]).yVert
	vmovups ymm5, (Cube ptr [rdx]).zVert

	ResetPosOrigin ymm3, ymm6, xmm6, rax, 0
	ResetPosOrigin ymm4, ymm6, xmm6, rax, 1
	ResetPosOrigin ymm5, ymm6, xmm6, rax, 2

	movups xmmword ptr [rax], xmm0

	insertps xmm1, xmm0, INSERT_1_TO_0
	insertps xmm2, xmm0, INSERT_2_TO_0
	vbroadcastss ymm0, xmm0
	vbroadcastss ymm1, xmm1
	vbroadcastss ymm2, xmm2
	vaddps ymm3, ymm3, ymm0
	vaddps ymm4, ymm4, ymm1
	vaddps ymm5, ymm5, ymm2

	vmovups (Cube ptr [rdx]).xVert, ymm3
	vmovups (Cube ptr [rdx]).yVert, ymm4
	vmovups (Cube ptr [rdx]).zVert, ymm5

	movups xmm6, xmmword ptr [rbp - sizeof xmmword]
	mov rsp, rbp
	pop rbp
	ret
SetCubePosition endp

;;moves a sphere to a new location
SetSpherePosition macro xmmNewPosition, GPRSphereData
	movss (Sphere ptr [GPRSphereData]).positionX, xmmNewPosition
	insertps xmmNewPosition, xmmNewPosition, INSERT_1_TO_0
	movss (Sphere ptr [GPRSphereData]).positionY, xmmNewPosition
	insertps xmmNewPosition, xmmNewPosition, INSERT_2_TO_0
	movss (Sphere ptr [GPRSphereData]).positionZ, xmmNewPosition
endm

endif