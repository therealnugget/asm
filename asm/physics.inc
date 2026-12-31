ifndef physicsInc
.data
physicsInc equ 1
global_friction_ss equ 0.07

;rigidbodies are calloced within models
RigidBody struct
	
	align 16
	velocity real4 0.0, 0.0, 0.0, 0.0
	force real4 0.0, 0.0, 0.0, 0.0
RigidBody ends
align 16
global_friction real4 global_friction_ss, global_friction_ss, global_friction_ss, global_friction_ss

.code
AddVelocity macro rbPtr, velocityAddXmmInt
	addps velocityAddXmmInt, xmmword ptr (RigidBody ptr [rbPtr]).velocity
	movups xmmword ptr (RigidBody ptr [rbPtr]).velocity, velocityAddXmmInt
endm

SetVelocity macro rbPtr, newVel
	movups xmmword ptr (RigidBody ptr [rbPtr]).velocity, newVel
endm

SetForce macro rbPtr, newForce
	movups xmmword ptr (RigidBody ptr [rbPtr]).force, newForce
endm

;xmm0: force to add, rdx: ptr to RigidBody
AddForce proc
	movups xmm1, xmmword ptr (RigidBody ptr [rdx]).force
	addps xmm0, xmm1
	movups xmmword ptr (RigidBody ptr [rdx]).force, xmm0
	ret
Addforce endp

PhysicsUpdate proc
	push rbx
	push r12
	push r13
	push r14
	push r15
	PushXmm xmm6
	push rbp
	mov rbp, rsp
	sub rsp, 20h + sizeof xmmword

	call DeltaTime
	vbroadcastss ymm0, xmm0
	movups xmmword ptr [rbp - 20h - sizeof xmmword], xmm0

	mov rbx, qword ptr [allModels]
	mov r12, qword ptr [numModels]

	applyPhysicsLoop:

		mov rax, qword ptr [rbx + r12 * sizeof qword - sizeof qword]
		mov r14, rax
		mov r13, (model ptr [r14]).rb
		test r13, -1
		jz noPhysics
		movups xmm0, xmmword ptr [rbp - 20h - sizeof xmmword]
		movups xmm1, (RigidBody ptr [r13]).force
		mulps xmm1, xmm0
		AddVelocity r13, xmm1
		xorpd xmm1, xmm1
		movups (RigidBody ptr [r13]).force, xmm1

		movups xmm6, (RigidBody ptr [r13]).velocity
		mulps xmm6, xmm0
		AddModelPosition r14, xmm6

		movups xmm0, (RigidBody ptr [r13]).velocity
		xorpd xmm3, xmm3
		cmpps xmm3, xmm0, GREATER_VEC_CMP
		pand xmm3, xmmword ptr [SIGN_BIT_MASK_F]
		movups xmm1, xmmword ptr [global_friction]
		mulps xmm1, xmm0
		movaps xmm2, xmm0
		pand xmm2, xmmword ptr [ABS_VALUE_MASK_F]
		minps xmm1, xmm2
		por xmm1, xmm3
		subps xmm0, xmm1

		movups (RigidBody ptr [r13]).velocity, xmm0
	noPhysics:

		dec r12
		test r12, -1
		jnz applyPhysicsLoop

	mov r12, qword ptr [numModels]
	addModelPosLoop:

		mov rcx, qword ptr [rbx + r12 * sizeof qword - sizeof qword]
		movd xmm6, rcx
		mov r14, qword ptr (model ptr [rcx]).cubes
		mov ecx, dword ptr (model ptr [rcx]).numCubes
		test rcx, -1
		jz noCubes

		addCubePosLoop:
			mov r13, rcx
			
			lea rdx, [r14 + rcx * sizeof qword - sizeof qword]
			mov r15, rdx
			movups xmm0, (Cube ptr [r15]).framePosAdd
			call AddFinalCubePosition
			xorpd xmm0, xmm0
			movups (Cube ptr [r15]).framePosAdd, xmm0
			
			mov rcx, r13
			loop addCubePosLoop

	noCubes:
		movd rdx, xmm6
		movups xmm0, xmmword ptr (model ptr [rdx]).addFramePosition
		call AddFinalModelPosition
		movd rdx, xmm6
		xorpd xmm0, xmm0
		movups xmmword ptr (model ptr [rdx]).addFramePosition, xmm0

		movd rcx, xmm6
		call GetModelPosition
		movups xmm1, xmm0
		movd r13, xmm6
		mov r8, r13
		movss xmm0, real4 ptr (model ptr [r13]).rotationX
		insertps xmm0, real4 ptr (model ptr [r13]).rotationY, INSERT_0_TO_1
		call RotateModelAroundPoint

		;movss xmm0, real4 ptr (model ptr [r13]).cumRotationX
		;addss xmm0, real4 ptr (model ptr [r13]).rotationX
		;movss real4 ptr (model ptr [r13]).cumRotationX, xmm0
		;
		;movss xmm0, real4 ptr (model ptr [r13]).cumRotationY
		;addss xmm0, real4 ptr (model ptr [r13]).rotationY
		;movss real4 ptr (model ptr [r13]).cumRotationY, xmm0

		xorpd xmm0, xmm0
		movss real4 ptr (model ptr [r13]).rotationX, xmm0
		movss real4 ptr (model ptr [r13]).rotationY, xmm0
		
		dec r12
		test r12, -1
		jnz addModelPosLoop

	mov rsp, rbp
	pop rbp
	PopXmm xmm6
	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	ret
PhysicsUpdate endp

endif