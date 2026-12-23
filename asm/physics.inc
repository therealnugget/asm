ifndef physicsInc
.data
physicsInc equ 1

.code
PhysicsUpdate proc
	push rbx
	push r12
	push r13
	push r14
	push r15
	PushXmm xmm6
	sub rsp, 20h

	mov rbx, qword ptr [allModels]
	mov rcx, qword ptr [numModels]

	applyPhysicsLoop:
		mov r12, rcx



		mov rcx, r12
		loop applyPhysicsLoop

	mov rcx, qword ptr [numModels]
	addModelPosLoop:
		mov r12, rcx

		mov rcx, qword ptr [rbx + rcx * sizeof qword - sizeof qword]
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
		
		mov rcx, r12
		loop addModelPosLoop

	add rsp, 20h
	PopXmm xmm6
	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	ret
PhysicsUpdate endp

endif