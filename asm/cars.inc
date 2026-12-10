ifndef carsInc
.data
carsInc equ 1

model struct
	cubes dq 0
	spheres dq 0
model ends

.code
;rcx: num cubes (qword), rdx: cube scales (real4 ptr where each element is two real4s), r8: num spheres (qword), r9: sphere scales (real4 ptr where each element is two real4s)
MakeModel proc
	;accounting for return addr
	mov qword ptr [rsp + 8], rcx
	mov qword ptr [rsp + 16], rdx
	mov qword ptr [rsp + 24], r8
	mov qword ptr [rsp + 32], r9

	push rbp
	mov rbp, rsp

	sub rsp, sizeof qword
	mov ecx, sizeof model
	call MemAlloc
	mov qword ptr [rbp - sizeof qword], rax
	
	mov rcx, qword ptr [rsp + 8]
	lea rcx, [sizeof Cube * rcx]
	call MemAlloc
	;TODO: put cubes in cubes part of model and same for spheres

	mov rcx, qword ptr [rsp + 8]
	cubeInitHead:
		mov rbx, rcx
		
		mov rcx, rbx
	loop cubeInitHead

	mov rsp, rbp
	pop rbp
	ret
MakeModel endp

endif