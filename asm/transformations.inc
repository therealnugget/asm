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

SubPosPoint macro ymmPosition, ymmIntemediate1, xmmIntermediate1, xmmintermediate2, insertOffset
	insertps xmmIntermediate1, xmmintermediate2, insertOffset
	vbroadcastss ymmIntemediate1, xmmIntermediate1
	vsubps ymmPosition, ymmPosition, ymmIntemediate1
endm

AddPosPoint macro ymmPosition, ymmIntemediate1, xmmIntermediate1, xmmintermediate2, insertOffset
	insertps xmmIntermediate1, xmmintermediate2, insertOffset
	vbroadcastss ymmIntemediate1, xmmIntermediate1
	vaddps ymmPosition, ymmPosition, ymmIntemediate1
endm

RotateCube macro ymmPosition1, ymmPosition2, ymmPosition3, rotate_points_loc
	vmovups ymmword ptr [rbp - sizeof ymmword * 1], ymmPosition1;;;x
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymmPosition2;;;y
	vmovups ymmword ptr [rbp - sizeof ymmword * 3], ymmPosition3;;;z

	RotateVertices rbp, rotate_points_loc, 0
	RotateVertices rbp, rotate_points_loc, 1
	RotateVertices rbp, rotate_points_loc, 2
	RotateVertices rbp, rotate_points_loc, 3

	RotateVertices rbp, rotate_points_loc, 4
	RotateVertices rbp, rotate_points_loc, 5
	RotateVertices rbp, rotate_points_loc, 6
	RotateVertices rbp, rotate_points_loc, 7
	
	vmovups ymmPosition1, ymmword ptr [rotate_points_loc - sizeof ymmword * 1]
	vmovups ymmPosition2, ymmword ptr [rotate_points_loc - sizeof ymmword * 2]
	vmovups ymmPosition3, ymmword ptr [rotate_points_loc - sizeof ymmword * 3]
endm

;xmm0: scale (real4), rdx: ptr to Sphere struct data
ScaleSphere proc
	movss xmm1, real4 ptr (Sphere ptr [rdx]).radiusSqr
	mulss xmm0, xmm1
	movss real4 ptr (Sphere ptr [rdx]).radiusSqr, xmm0
	ret
ScaleSphere endp

;xmm0: vector to rotate, rdx: (dummyByte, dummyByte, useYAxis, reverseRotation), xmm2: rotation X, xmm3: rotation Y
;this function does not rotate a vector2; it rotates a vector3; it just differs to RotateVector, hence the name.
;if useYAxis is true, the vector will be rotated around the y axis. if useYAxis is false, the vector will be rotated around the worldUp.)
;if reverseRotation is true, the rotation will be reversed before it is applied to the vector.
;returns rotated vector in xmm0
RotateVector2 proc
	push rbp
	mov rbp, rsp
	sub rsp, 20h + sizeof xmmword
	ROTATE_VECTOR_2_ROTATED_VEC_LOC equ rbp - sizeof xmmword
	movups xmmword ptr [ROTATE_VECTOR_2_ROTATED_VEC_LOC], xmm0

	lea rcx, [ROTATE_VECTOR_2_ROTATED_VEC_LOC]
	call RotateVector

	movups xmm0, xmmword ptr [ROTATE_VECTOR_2_ROTATED_VEC_LOC]

	mov rsp, rbp
	pop rbp
	ret
RotateVector2 endp

;xmm0: vector to rotate, xmm1: axis vector, xmm2: angle
RotateVectorAroundAxis proc
	PushXmm xmm6

	movups xmm6, xmm0

	movaps xmm0, xmm1
	movss xmm1, xmm2
	call QuatAngleAxis

	movaps xmm1, xmm6
	call QuatMultVec
	
	PopXmm xmm6
	ret
RotateVectorAroundAxis endp

;rcx: the location of the vector to rotate, rdx: (dummyByte, dummyByte, dummyByte, dummyByte, dummyByte, dummyByte, useYAxis, reverseRotation), xmm2: rotation X, xmm3: rotation Y
;if useYAxis is true, the vector will be rotated around the y axis. if useYAxis is false, the vector will be rotated around the worldUp.)
;if reverseRotation is true, the rotation will be reversed before it is applied to the vector.
RotateVector proc
	PushXmm xmm6
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword
	push rcx

	xor rax, rax
	mov al, dl

	shr rdx, BITS_IN_BYTE
	dec rdx
	push rdx
	
	xor rax, 1
	shl rax, 1
	dec rax
	push rax

	movss xmm6, xmm3

	movups xmm0, xmmword ptr [XAxis]
	movss xmm1, xmm2
	cvtsi2ss xmm2, eax
	mulss xmm1, xmm2
	call QuatAngleAxis
	movups xmmword ptr [rbp - sizeof xmmword], xmm0
	
	pop rax
	pop rdx
	movq xmm1, rdx
	insertps xmm1, xmm1, INSERT_0_TO_2
	insertps xmm1, xmm1, INSERT_0_TO_3
	vpxor xmm2, xmm1, xmmword ptr [NanVec]

	movups xmm0, xmmword ptr [worldUp]
	pand xmm0, xmm1
	movups xmm3, xmmword ptr [YAxis]
	pand xmm3, xmm2
	addps xmm0, xmm3

	movss xmm1, xmm6
	cvtsi2ss xmm2, eax
	mulss xmm1, xmm2
	call QuatAngleAxis
	movups xmm1, xmmword ptr [rbp - sizeof xmmword]
	call QuatMult
	
	pop rcx
	
	movups xmm1, xmmword ptr [rcx]
	call QuatMultVec
	movups xmmword ptr [rcx], xmm0
	
	mov rsp, rbp
	pop rbp
	PopXmm xmm6
	ret
RotateVector endp

;rcx: the location of the vector to rotate, rdx: (dummyByte, dummyByte, useYAxis, reverseRotation)
;if useYAxis is true, the vector will be rotated around the y axis. if useYAxis is false, the vector will be rotated around the worldUp.)
;if reverseRotation is true, the rotation will be reversed before it is applied to the vector.
RotateVecByInput proc
	movss xmm2, real4 ptr [camRotationX]
	movss xmm3, real4 ptr [camRotationY]
	sub rsp, 20h
	call RotateVector
	add rsp, 20h
	ret
RotateVecByInput endp

;;moves a sphere to a new location
SetSpherePosition macro xmmNewPosition, GPRSphereData
	movss (Sphere ptr [GPRSphereData]).positionX, xmmNewPosition
	insertps xmmNewPosition, xmmNewPosition, INSERT_1_TO_0
	movss (Sphere ptr [GPRSphereData]).positionY, xmmNewPosition
	insertps xmmNewPosition, xmmNewPosition, INSERT_2_TO_0
	movss (Sphere ptr [GPRSphereData]).positionZ, xmmNewPosition
endm

AddScalarPosPoint macro xmmIntermediate, xmmPositionAdd, xmmPositionOrig
	movss xmmIntermediate, xmmPositionOrig
	addss xmmIntermediate, xmmPositionAdd
	movss xmmPositionOrig, xmmIntermediate
endm

;moves a sphere to a new location
AddSpherePosition macro xmmPosAddInt, GPRSphereData, xmmIntermediate
	AddScalarPosPoint xmmIntermediate, xmmPosAddInt, (Sphere ptr [GPRSphereData]).positionX
	insertps xmmPosAddInt, xmmPosAddInt, INSERT_1_TO_0
	AddScalarPosPoint xmmIntermediate, xmmPosAddInt, (Sphere ptr [GPRSphereData]).positionY
	insertps xmmPosAddInt, xmmPosAddInt, INSERT_2_TO_0
	AddScalarPosPoint xmmIntermediate, xmmPosAddInt, (Sphere ptr [GPRSphereData]).positionZ
endm

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part)
RotateCameraDown proc
	PushXmm xmm6
	sub rsp, 20h

	movups xmm6, xmm0
	call RotateGlobalVectors

	movups xmm0, xmm6
	xorpd xmm1, xmm1
	call RotateAllModelsAroundPoint

	add rsp, 20h
	PopXmm xmm6
	ret
RotateCameraDown endp

InsertRotationVectors macro xmmRotationPacked, xmmRotArg1, xmmRotArg2
	insertps xmmRotArg1, xmmRotationPacked, INSERT_0_TO_0
	insertps xmmRotArg2, xmmRotationPacked, INSERT_1_TO_0
endm

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part)
RotateGlobalVectors proc
	PushXmm xmm6
	sub rsp, 20h

	movups xmm6, xmm0
	lea rcx, LightDirection
	xor rdx, rdx
	mov dl, 1
	shl rdx, BITS_IN_BYTE
	InsertRotationVectors xmm6, xmm2, xmm3
	call RotateVector

	;this works because the x-value of the worldUp vector is always zero and the z value of the world is considered in front of the camera when it is negative, therefore the rotation transformation doesn't need to be reversed.
	lea rcx, worldUp
	xor rdx, rdx
	InsertRotationVectors xmm6, xmm2, xmm3
	call RotateVector

	lea rcx, worldForward
	xor rdx, rdx
	insertps xmm2, xmm6, INSERT_0_TO_0
	insertps xmm3, xmm6, INSERT_1_TO_0
	call RotateVector

	add rsp, 20h
	PopXmm xmm6
	ret
RotateGlobalVectors endp

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part), xmm1: point (dummy, z, y, x)
RotateAllModelsAroundPoint proc
	PushXmm xmm6
	PushXmm xmm7
	push r12
	sub rsp, 20h

	movups xmm6, xmm0
	movups xmm7, xmm1

	mov rcx, qword ptr [numModels]
	rotateModelLoop:
		mov r12, rcx
		
		movups xmm0, xmm6
		movups xmm1, xmm7
		mov r8, qword ptr [allModels]
		mov r8, qword ptr [r8 + rcx * sizeof qword - sizeof qword]
		call RotateModelAroundPoint

		mov rcx, r12
		loop rotateModelLoop

	add rsp, 20h
	pop r12
	PopXmm xmm7
	PopXmm xmm6
	ret
RotateAllModelsAroundPoint endp

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part), xmm1: point (dummy, z, y, x), r8: ptr to model struct data
RotateModelAroundPoint proc
	PushXmm xmm6
	PushXmm xmm7
	push rbx
	push r12
	sub rsp, 20h

	mov rbx, r8
	movups xmm6, xmm0
	movups xmm7, xmm1
	mov ecx, (model ptr [rbx]).numCubes
	test ecx, -1
	jz sphereRotation
	rotateCubeLoop:
		mov r12, rcx

		movups xmm0, xmm6
		movups xmm1, xmm7
		mov rax, rcx
		mov rdx, sizeof Cube
		mul rdx
		mov r8, qword ptr (model ptr [rbx]).cubes
		lea r8, [r8 + rax - sizeof Cube]
		call RotateCubeAroundPoint
		
		mov rcx, r12
		loop rotateCubeLoop

sphereRotation:

	mov ecx, (model ptr [rbx]).numSpheres
	test ecx, -1
	jz endFunc
	rotateSphereLoop:
		mov r12, rcx

		movups xmm0, xmm6
		movups xmm1, xmm7
		mov rax, rcx
		mov rdx, sizeof Sphere
		mul rdx
		mov r8, qword ptr (model ptr [rbx]).spheres
		lea r8, [r8 + rax - sizeof Sphere]
		call RotateSphereAroundPoint

		mov rcx, r12
		loop rotateSphereLoop

endFunc:
	add rsp, 20h
	pop r12
	pop rbx
	PopXmm xmm7
	PopXmm xmm6
	ret
RotateModelAroundPoint endp

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part), xmm1: point (dummy, z, y, x), r8: ptr to Sphere struct data
RotateSphereAroundPoint proc
	PushXmm xmm6
	push rbx
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword

	mov rbx, r8
	movups xmm6, xmm1
	movss xmm2, (Sphere ptr [rbx]).positionX
	insertps xmm2, (Sphere ptr [rbx]).positionY, INSERT_0_TO_1
	insertps xmm2, (Sphere ptr [rbx]).positionZ, INSERT_0_TO_2
	subps xmm2, xmm6
	movups xmmword ptr [rbp - sizeof xmmword], xmm2
	lea rcx, [rbp - sizeof xmmword]
	xor rdx, rdx
	insertps xmm3, xmm0, INSERT_1_TO_0
	movss xmm2, xmm0
	call RotateVector

	movups xmm2, xmmword ptr [rbp - sizeof xmmword]
	addps xmm2, xmm6
	
	movss (Sphere ptr [rbx]).positionX, xmm2
	insertps xmm2, xmm2, INSERT_1_TO_0
	movss (Sphere ptr [rbx]).positionY, xmm2
	insertps xmm2, xmm2, INSERT_2_TO_0
	movss (Sphere ptr [rbx]).positionZ, xmm2

	mov rsp, rbp
	pop rbp
	pop rbx
	PopXmm xmm6
	ret
RotateSphereAroundPoint endp

;xmm0: rotation (dummy, dummy, y, x) (dummy is highest part), xmm1: point (dummy, z, y, x), r8: ptr to Cube struct data
RotateCubeAroundPoint proc
	PushXmm xmm6
	PushXmm xmm7
	PushXmm xmm8
	push rbx
	push rbp
	mov rbp, rsp
	sub rsp, sizeof ymmword * 10 + sizeof xmmword + 20h

	mov rbx, r8
	movaps xmm6, xmm0
	movaps xmm7, xmm1
	
	movups xmm0, xmmword ptr (Cube ptr [rbx]).centre
	subps xmm0, xmm7
	insertps xmm2, xmm6, INSERT_0_TO_0
	insertps xmm3, xmm6, INSERT_1_TO_0
	xor rdx, rdx
	call RotateVector2
	addps xmm0, xmm7
	movups xmmword ptr (Cube ptr [rbx]).centre, xmm0
	
	movaps xmm0, xmm6
	movaps xmm1, xmm7

	vmovups ymm5, ymmword ptr (Cube ptr [rbx]).xVert
	vmovups ymm2, ymmword ptr (Cube ptr [rbx]).yVert
	vmovups ymm3, ymmword ptr (Cube ptr [rbx]).zVert

	movaps xmm8, xmm1
	SubPosPoint ymm5, ymm4, xmm4, xmm8, INSERT_0_TO_0
	SubPosPoint ymm2, ymm4, xmm4, xmm8, INSERT_1_TO_0
	SubPosPoint ymm3, ymm4, xmm4, xmm8, INSERT_2_TO_0

	rotated_points_loc_rotate_cube_pt equ rbp - sizeof ymmword * 3
	insertps xmm7, xmm0, INSERT_1_TO_0
	movss xmm6, xmm0
	RotateCube ymm5, ymm2, ymm3, rotated_points_loc_rotate_cube_pt

	movaps xmm1, xmm8
	AddPosPoint ymm5, ymm4, xmm4, xmm8, INSERT_0_TO_0
	AddPosPoint ymm2, ymm4, xmm4, xmm8, INSERT_1_TO_0
	AddPosPoint ymm3, ymm4, xmm4, xmm8, INSERT_2_TO_0

	vmovups (Cube ptr [rbx]).xVert, ymm5
	vmovups (Cube ptr [rbx]).yVert, ymm2
	vmovups (Cube ptr [rbx]).zVert, ymm3

	mov rsp, rbp
	pop rbp
	pop rbx
	PopXmm xmm8
	PopXmm xmm7
	PopXmm xmm6
	ret
RotateCubeAroundPoint endp

;xmm0: scale (dummy, z, y, x) (dummy is highest part), rdx: ptr to Cube struct data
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
	RotateCube ymm4, ymm5, ymm2, rotated_points_loc_scale_cube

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
	RotateCube ymm4, ymm5, ymm2, rotated_points_loc_scale_cube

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

;position is intermediate as well
SetCubePosition macro cubePtr, xmmPositionInt
	subps xmmPositionInt, xmmword ptr (Cube ptr [cubePtr]).centre
	movups xmmword ptr (Cube ptr [cubePtr]).framePosAdd, xmmPositionInt
endm

;position is intermediate as well
AddCubePosition macro cubePtr, xmmPositionInt
	addps xmmPositionInt, xmmword ptr (Cube ptr [cubePtr]).framePosAdd
	movups xmmword ptr (Cube ptr [cubePtr]).framePosAdd, xmmPositionInt
endm

;xmm0: point to ROTATE, xmm1: point to ROTATE AROUND, xmm2: rotation X, xmm3: rotation Y
;returns rotated vector in xmm0
RotateVecAroundPoint proc
	PushXmm xmm6
	push rbp
	mov rbp, rsp
	sub rsp, 20h + sizeof xmmword

	movups xmm6, xmm1
	subps xmm0, xmm6
	movups xmmword ptr [rbp - sizeof xmmword], xmm0

	lea rcx, [rbp - sizeof xmmword]
	xor rdx, rdx
	call RotateVector
	
	movups xmm0, xmmword ptr [rbp - sizeof xmmword]
	addps xmm0, xmm6

	mov rsp, rbp
	pop rbp
	PopXmm xmm6
	ret
RotateVecAroundPoint endp

;rcx: ptr to model struct data
;returns model forward in xmm0
GetModelForward proc
	sub rsp, 20h

	movups xmm0, xmmword ptr [worldForward]
	movss xmm2, real4 ptr (model ptr [rcx]).cumRotationX
	movss xmm3, real4 ptr (model ptr [rcx]).cumRotationY
	xor rdx, rdx
	call RotateVector2

	add rsp, 20h
	ret
GetModelForward endp

;rcx: ptr to model struct data
;returns model position in xmm0
GetModelPosition proc
	mov rax, qword ptr (model ptr [rcx]).cubes
	movups xmm0, xmmword ptr (Cube ptr [rax]).centre
	addps xmm0, xmmword ptr (model ptr [rcx]).addFramePosition
	ret
GetModelPosition endp

;xmmPositionAdd: INTERMEDIATE position add (dummy, z, y, x) (dummy is highest part), modelPtr: ptr to model struct data
AddModelPosition macro modelPtr, xmmPositionAdd
	addps xmmPositionAdd, (model ptr [modelPtr]).addFramePosition
	movups (model ptr [modelPtr]).addFramePosition, xmmPositionAdd
endm

;xmm0: position add (dummy, z, y, x) (dummy is highest part), rdx: ptr to model struct data
AddFinalModelPosition proc
	push r14
	push r13
	push r12
	PushXmm xmm6
	push rbx
	sub rsp, 20h

	movups xmm6, xmm0
	mov rbx, rdx
	mov r13, qword ptr (model ptr [rbx]).cubes
	mov r14, qword ptr (model ptr [rbx]).spheres

	mov ecx, (model ptr [rbx]).numCubes
	test ecx, -1
	jz noCubes
	AddCubePositionLoop:
		mov r12, rcx

		mov rax, rcx
		mov rcx, sizeof Cube
		mul rcx
		lea rdx, [r13 + rax - sizeof Cube]
		movups xmm0, xmm6
		call AddFinalCubePosition

		mov rcx, r12
		loop AddCubePositionLoop

noCubes:
	mov ecx, (model ptr [rbx]).numSpheres
	test ecx, -1
	jz endFunc
	AddSpherePositionLoop:
		mov r12, rcx
		
		mov rax, rcx
		mov rcx, sizeof Sphere
		mul rcx
		lea rax, [r14 + rax - sizeof Sphere]
		movaps xmm1, xmm6
		AddSpherePosition xmm1, rax, xmm0

		mov rcx, r12
		loop AddSpherePositionLoop

endFunc:
	add rsp, 20h
	pop rbx
	PopXmm xmm6
	pop r12
	pop r13
	pop r14
	ret
AddFinalModelPosition endp

;;adds to a cube's vertices and centre
;;xmm0: position add (dummy, z, y, x) (dummy is highest part), rdx: ptr to Cube struct data
AddFinalCubePosition proc
	movups xmm1, (Cube ptr [rdx]).centre
	addps xmm1, xmm0
	movups (Cube ptr [rdx]).centre, xmm1

	vmovups ymm1, ymmword ptr (Cube ptr [rdx]).xVert
	movss xmm4, xmm0
	vbroadcastss ymm4, xmm4
	vaddps ymm1, ymm1, ymm4
	vmovups ymmword ptr (Cube ptr [rdx]).xVert, ymm1

	vmovups ymm1, ymmword ptr (Cube ptr [rdx]).yVert
	insertps xmm4, xmm0, INSERT_1_TO_0
	vbroadcastss ymm4, xmm4
	vaddps ymm1, ymm1, ymm4
	vmovups ymmword ptr (Cube ptr [rdx]).yVert, ymm1

	vmovups ymm1, ymmword ptr (Cube ptr [rdx]).zVert
	insertps xmm4, xmm0, INSERT_2_TO_0
	vbroadcastss ymm4, xmm4
	vaddps ymm1, ymm1, ymm4
	vmovups ymmword ptr (Cube ptr [rdx]).zVert, ymm1
	
	ret
AddFinalCubePosition endp

;;moves a cube's vertices and centre to a new location
;;xmm0: position (dummy, z, y, x) (dummy is highest part), rdx: ptr to Cube struct data
SetFinalCubePosition proc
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
SetFinalCubePosition endp

endif