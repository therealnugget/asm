ifndef carsInc
.data
carsInc equ 1

model struct
	align 16
	addFramePosition real4 0.0, 0.0, 0.0, 0.0
	;the rotations are contemporary
	rotationX real4 0.0
	rotationY real4 0.0

	cumRotationX real4 0.0
	cumRotationY real4 0.0

	cubes dq 0
	spheres dq 0
	numCubes dd 0
	numSpheres dd 0

	;if model doesn't have a rigidbody, rb is left as 0.
	rb dq 0
model ends

AllocModelObject macro objectType, numObjAddress, defaultObjType, defaultObjHeadLbl
	mov rax, qword ptr [numObjAddress]
	mov r12, rax
	mov rcx, sizeof objectType
	mul rcx
	mov rcx, rax
	call MemAlloc
	
	mov rbx, rax

	mov rcx, qword ptr [numObjAddress]
defaultObjHeadLbl:
		mov r12, rcx
	
		mov rax, sizeof defaultObjType
		mul rcx
		lea rcx, [rbx + rax - sizeof defaultObjType]
		mov r8, sizeof objectType
		lea rdx, defaultObjType
		call MemCopy

		mov rcx, r12
	loop defaultObjHeadLbl

	mov rcx, qword ptr [rbp - sizeof qword]
endm

.code
;rcx: num cubes (qword), rdx: cube scales (xmmword ptr), r8: num spheres (qword), r9: sphere scales (real4 ptr where each element is one real4), stack param #1: cube positions (xmmword ptr), stack param #2: sphere positions (xmmword ptr), stack param #3: bCreateRigidBody (bool)
;returns ptr to model in rax.
MakeModel proc
	;accounting for return addr
	mov qword ptr [rsp + 8], rcx
	mov qword ptr [rsp + 16], rdx
	mov qword ptr [rsp + 24], r8
	mov qword ptr [rsp + 32], r9

	xor al, al
	test rcx, -1
	setnz al
	test r8, -1
	setnz cl
	or al, cl
	test al, -1
	jnz noNumError

	;inputted zero cubes and zero spheres as arguments.
	int 3

noNumError:
	
	push rbp
	push r12
	push r13
	push rbx
	mov rbp, rsp

	sub rsp, sizeof qword + 20h

	mov rcx, qword ptr [numModels]
	inc rcx
	mov qword ptr [numModels], rcx

	cmp rcx, qword ptr [modelsCapacity]
	jle noResize

	mov rcx, qword ptr [modelsCapacity]
	test rcx, -1
	setz al
	add cl, al
	shl rcx, 1
	mov qword ptr [modelsCapacity], rcx

	lea rcx, [rcx * sizeof qword]
	call MemAlloc

	mov rcx, rax
	mov rbx, rcx
	mov rdx, qword ptr [allModels]
	test rdx, -1
	jz noPastAllModels
	mov r8, qword ptr [modelsCapacity]
	lea r8, [r8 * sizeof qword]
	call MemCopy
	
	mov rcx, qword ptr [allModels]
	call MemFree
noPastAllModels:
	mov qword ptr [allModels], rbx
	
noResize:

	mov ecx, sizeof model
	call MemCalloc
	mov qword ptr [rbp - sizeof qword], rax
	
	MAKE_MODEL_SHADOW_STCK_START equ 32
	mov rcx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 8]
	mov dword ptr (model ptr [rax]).numCubes, ecx
	mov rcx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 24]
	mov dword ptr (model ptr [rax]).numSpheres, ecx
	
	mov r12, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 8]
	test r12, -1
	jz noCubesAlloc

	AllocModelObject Cube, rbp + MAKE_MODEL_SHADOW_STCK_START + 8, defaultCube, defaultCubeLabel

	mov (model ptr [rcx]).cubes, rbx

noCubesAlloc:

	mov r12, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 24]
	test r12, -1
	jz noSphereAlloc

	AllocModelObject Sphere, rbp + MAKE_MODEL_SHADOW_STCK_START + 24, defaultSphere, defaultSphereLabel

	mov (model ptr [rcx]).spheres, rbx

noSphereAlloc:

	mov rax, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 56]
	test rax, -1
	mov r12, rcx
	jz noRigidBody
	mov ecx, sizeof rigidBody
	call MemCalloc
	;this isn't a typo, rax will either contain 0 or the allocated rigidbody ptr by this point.
noRigidBody:
	mov qword ptr (model ptr [r12]).rb, rax

	mov rcx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 8]
	test rcx, -1
	jz noCubeInit
	cubeInitHead:
		mov rbx, rcx
		
		mov rax, rbx
		mov rcx, sizeof xmmword
		mul rcx
		mov rdx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 16]
		mov r12, rax
		movups xmm0, real4 ptr [rdx + rax - sizeof xmmword]
		
		mov rcx, qword ptr [rbp - sizeof qword]
		mov rax, rbx
		mov r8, sizeof Cube
		mul r8
		mov rdx, (model ptr [rcx]).cubes
		lea rdx, Cube ptr [rdx + rax - sizeof Cube]
		mov r13, rdx

		call ScaleCube
		
		mov rdx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 40]
		movups xmm0, xmmword ptr [rdx + r12 - sizeof xmmword]
		mov rdx, r13
		call SetFinalCubePosition

		mov rcx, rbx
	loop cubeInitHead
noCubeInit:

	mov rcx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 24]
	test rcx, -1
	jz noSphereInit
	sphereInitHead:
		mov rbx, rcx
		
		mov rax, rbx
		mov r12, rax
		mov rdx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 32]
		movss xmm0, real4 ptr [rdx + rax * sizeof real4 - sizeof real4]
		
		mov rcx, qword ptr [rbp - sizeof qword]
		mov rax, rbx
		mov r8, sizeof Sphere
		mul r8
		mov rdx, (model ptr [rcx]).spheres
		lea rdx, Sphere ptr [rdx + rax - sizeof Sphere]
		mov r13, rdx

		call ScaleSphere

		mov rax, r12
		mov rcx, sizeof xmmword
		mul rcx
		mov rdx, qword ptr [rbp + MAKE_MODEL_SHADOW_STCK_START + 48]
		movups xmm0, xmmword ptr [rdx + rax - sizeof xmmword]
		mov rdx, r13
		SetSpherePosition xmm0, rdx

		mov rcx, rbx
	loop sphereInitHead
noSphereInit:
	
	mov rbx, qword ptr [rbp - sizeof qword]

	mov rcx, qword ptr [allModels]
	mov rdx, qword ptr [numModels]
	lea rcx, [rcx + rdx * sizeof qword - sizeof qword]
	lea rdx, qword ptr [rbp - sizeof qword]
	mov r8, sizeof qword
	call MemCopy

	mov rax, rbx
	
	mov rsp, rbp
	pop rbx
	pop r13
	pop r12
	pop rbp
	ret
MakeModel endp

RenderModelObject macro renderHeadLabel, objectType, objectAddress, RenderFunc
	renderHeadLabel:
		mov r12, rcx

		mov rax, sizeof objectType
		mul r12
		mov r8, objectAddress
		lea rcx, objectType ptr [r8 + rax - sizeof objectType]
		mov qword ptr [rsp + 32], rcx
		call RenderFunc

		mov rcx, r12
	loop renderHeadLabel
endm

;rcx: model ptr
RenderModel proc
	push rbx
	push r12
	push rbp
	mov rbp, rsp
	sub rsp, 28h
	
	mov rbx, rcx
	mov ecx, (model ptr [rbx]).numCubes
	test ecx, -1
	jz noCubeRender

	RenderModelObject renderCubeHead, Cube, (model ptr [rbx]).cubes, RenderCube

noCubeRender:

	mov ecx, (model ptr [rbx]).numSpheres
	test ecx, -1
	jz noSphereRender

	RenderModelObject renderSphereHead, Sphere, (model ptr [rbx]).spheres, RenderSphere

noSphereRender:
	
	mov rsp, rbp
	pop rbp
	pop r12
	pop rbx
	ret
RenderModel endp

endif