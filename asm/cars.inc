ifndef carsInc
.data
carsInc equ 1

model struct
	cubes dq 0
	spheres dq 0
	numCubes dd 0
	numSpheres dd 0
model ends

.code
;rcx: num cubes (qword), rdx: cube scales (real4 ptr where each element is three real4s), r8: num spheres (qword), r9: sphere scales (real4 ptr where each element is three real4s)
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
	setnz al
	test al, -1
	jz noNumError

	;inputted zero cubes and zero spheres as arguments.
	int 3

noNumError:

	push rbp
	mov rbp, rsp

	sub rsp, sizeof qword + 20h

	mov ecx, sizeof model
	call MemAlloc
	mov qword ptr [rbp - sizeof qword], rax
	
	mov ecx, dword ptr [rbp + 8 + 8]
	mov (model ptr [rax]).numCubes, ecx
	mov rcx, qword ptr [rbp + 8 + 24]
	mov (model ptr [rax]).numSpheres, ecx
	
	mov rax, qword ptr [rbp + 8 + 8]
	test rax, -1
	jz noCubesAlloc

	mov rcx, sizeof Cube
	mul rcx
	mov rcx, rax
	call MemAlloc
	
	mov rbx, rax
	mov rcx, rax
	mov r8, sizeof Cube
	mov rax, qword ptr [rbp + 8 + 8]
	mul r8
	mov r8, rax
	lea rdx, defaultCube
	call MemCopy

	mov rcx, qword ptr [rbp - sizeof qword]
	mov (model ptr [rcx]).cubes, rbx
noCubesAlloc:

	mov rax, qword ptr [rbp + 8 + 24]
	test rax, -1
	jz noSphereAlloc

	mov rcx, sizeof sphere
	mul rcx
	mov rcx, rax
	call MemAlloc
	mov rcx, qword ptr [rbp - sizeof qword]
	mov (model ptr [rcx]).spheres, rax
noSphereAlloc:

	mov rcx, qword ptr [rbp + 8 + 8]
	cubeInitHead:
		mov rbx, rcx
		
		mov rax, rcx
		mov rcx, sizeof xmmword
		mul rcx
		mov rdx, qword ptr [rbp + 8 + 16]
		movups xmm0, real4 ptr [rdx + rax - sizeof xmmword]
		
		mov rcx, qword ptr [rbp - sizeof qword]
		mov rax, rbx
		mov r8, sizeof Cube
		mul r8
		mov rdx, (model ptr [rcx]).cubes
		lea rdx, Cube ptr [rdx + rax - sizeof Cube]

		call ScaleCube

		mov rcx, rbx
	loop cubeInitHead
	
	mov rax, qword ptr [rbp - sizeof qword]

	mov rsp, rbp
	pop rbp
	ret
MakeModel endp

;rcx: model ptr
RenderModel proc
	push rbx
	push r12
	push rbp
	mov rbp, rsp
	sub rsp, 28h
	
	mov rbx, rcx
	mov ecx, (model ptr [rcx]).numCubes
	renderCubeHead:
		mov r12d, ecx

		mov rax, sizeof Cube
		mul rcx
		mov rdx, (model ptr [rbx]).cubes
		lea rax, Cube ptr [rdx + rax - sizeof Cube]
		mov qword ptr [rsp + 32], rax
		call RenderCube

		mov ecx, r12d
	loop renderCubeHead
	
	mov rsp, rbp
	pop rbp
	pop r12
	pop rbx
	ret
RenderModel endp

endif