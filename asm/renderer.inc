ifndef renderer
renderer equ 1
draw_vertices equ 0
draw_lines equ 0
draw_faces equ 1
.data
;minimum float value AS an integer
FLT_MIN_I equ -26172378
FLT_MAX_I equ 2139095039
;minimum doubleword value AS a quadword
I32_MIN_Q equ 2147483648
;minimum doubleword value AS a doubleword
I32_MIN equ -2147483648
;minimum quadword value
I64_MIN equ -9223372036854775808
;a mask containing the minimum doubleword value AS a quadword and the minimum quadword value as a quadword
BOTH_I_MIN_MASK equ -9223372034707292160
;disregards z and w
SHUFFLE_CROSS_X_Y equ 1
DESTROY_HIGH_WORD equ 0ffffh
ADD_HIGH_WORD equ 0ffff0000h
SIGN_BIT_WORD equ 8000h
CUBE_INDEX_BUFFER_NUM_TRI equ 6 * 2
FACE_INDEX_BUFFER_NUM_TRI equ 2
SPHERE_COORD_EXTRAPOLATE_RES equ 4
NUM_NON_VOLATILE_XMM equ 10

FOREGROUND_NEUTRAL equ 0h
FOREGROUND_BLUE equ 1h
FOREGROUND_GREEN equ 2h
FOREGROUND_RED equ 4h
FOREGROUND_INTENSITY equ 8h
BACKGROUND_BLUE equ 10h
BACKGROUND_GREEN equ 20h
BACKGROUND_RED equ 40h
BACKGROUND_INTENSITY equ 80h
COMMON_LVB_LEADING_BYTE equ 100h
COMMON_LVB_TRAILING_BYTE equ 200h
COMMON_LVB_GRID_HORIZONTAL equ 400h
COMMON_LVB_GRID_LVERTICAL equ 800h
COMMON_LVB_GRID_RVERTICAL equ 1000h
COMMON_LVB_REVERSE_VIDEO equ 4000h
COMMON_LVB_UNDERSCORE equ 8000h

HALF_ROTATION equ 127

INSERT_0 equ 0
INSERT_1 equ 1
INSERT_2 equ 2
INSERT_3 equ 4

INSERT_0_TO_0 equ 0h
INSERT_0_TO_1 equ 10h
INSERT_0_TO_2 equ 20h
INSERT_0_TO_3 equ 30h

INSERT_1_TO_0 equ 40h
INSERT_1_TO_1 equ 50h
INSERT_1_TO_2 equ 60h
INSERT_1_TO_3 equ 70h

INSERT_2_TO_0 equ 80h
INSERT_2_TO_1 equ 90h
INSERT_2_TO_2 equ 0a0h
INSERT_2_TO_3 equ 0b0h

INSERT_3_TO_0 equ 0c0h
INSERT_3_TO_1 equ 0d0h
INSERT_3_TO_2 equ 0e0h

;default cube veritces
align 16
LightDirection real4 0.3, -1.0, 1.6, 0.0
SingleDefVec verticesZOffset, -2.0
SingleDefVec halves, 0.5
SingleDefVec zeroVec, 0.0
SingleDefVec piVec, 3.14159265358979
SingleDefVec twoPiVec, 6.28318530718
SingleDefVec halfPiVec, 1.57079632679
oneAt1 real4 0.0, 1.0, 0.0, 0.0
NanVec dd -1, -1, -1, -1, -1, -1, -1, -1
NegateFistDword dd -1, 1, 1, 1
PosNanVec dd 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647
NegNanVec dd 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh, 0FFFFFFFFh
CubeFaceIndexBuffer db 6, 2, 1
					db 1, 5, 6
					db 7, 4, 3
					db 0, 3, 4
					db 4, 5, 1
					db 1, 0, 4
					db 6, 7, 3
					db 3, 2, 6
					db 5, 4, 7
					db 7, 6, 5
					db 2, 3, 0
					db 0, 1, 2
FaceIndexBuffer db 4, 5, 1
					db 1, 0, 4
LightingOffset real4 0.1
NormalLightingScale real4 0.85
zBuffer dq ?
LIGHTING_CHARS db '`', '.', '!', ',', '-', '+', '*', '|', '[', '\', '#', '$', '?', '&', '%', '@'
LAST_LIGHTING_CHAR real4 15.0
sphereMagicRadiusValue real4 0.2
.code

ConvertHorizonPtToVert macro STORE_LOCATION, MAX_RET_LOC, VERTEX_OFFSET

	mov eax, dword ptr [STORE_LOCATION - sizeof ymmword + VERTEX_OFFSET]
	;load x vertex from ymm4 into MAX_RET_LOC - sizeof ymmword * 4
	mov real4 ptr [MAX_RET_LOC - sizeof ymmword * 4], eax

	mov eax, dword ptr [STORE_LOCATION - sizeof ymmword * 2 + VERTEX_OFFSET]
	;load y vertex from ymm5 into MAX_RET_LOC - sizeof ymmword * 4 + sizeof real4
	mov real4 ptr [MAX_RET_LOC - sizeof ymmword * 4 + sizeof real4 * 1], eax

	mov eax, dword ptr [STORE_LOCATION - sizeof ymmword * 3 + VERTEX_OFFSET]
	;load z vertex from ymm6 into MAX_RET_LOC - sizeof ymmword * 4 + sizeof real4 * 2
	mov real4 ptr [MAX_RET_LOC - sizeof ymmword * 4 + sizeof real4 * 2], eax
	
	;now x vertex is in xmm1, y vertex is in xmm1 + sizeof real4, and z vertex is in xmm1 + sizeof real4 * 2, last real4 part is dummy memory.
	movups xmm1, xmmword ptr [MAX_RET_LOC - sizeof ymmword * 4]
endm

;xmm6: camRotationX, xmm7: camRotationY
RotateVertices macro ROTATE_POINTS_LOC, STORE_LOCATION, VERTEX_OFFSET_INDEX

	MAX_RET_LOC equ STORE_LOCATION - sizeof ymmword * 3

	;;;this initial rotation has two solutions. i have written both. i believe the quaternion one to be simpler so i will leave it in.
	;;;QUATERNION SOLUTION:
	movups xmm0, xmmword ptr [XAxis]
	movss xmm1, xmm6
	call QuatAngleAxis
	movups xmmword ptr [MAX_RET_LOC - sizeof ymmword * 4 - sizeof xmmword], xmm0
	
	movups xmm0, xmmword ptr [worldUp]
	movss xmm1, xmm7
	call QuatAngleAxis
	movups xmm1, xmmword ptr [MAX_RET_LOC - sizeof ymmword * 4 - sizeof xmmword]
	call QuatMult

	;if you want to use this solution test that it still works. last working version at https://github.com/therealnugget/asm/commit/433ce70df883dd0a1b7ae44befeb34c403d587cf
	;;;EULER SOLUTION:
	;call EulerToQuat
	;movups xmmword ptr [MAX_RET_LOC - sizeof ymmword * 4 - sizeof xmmword], xmm0
	;movups xmm0, xmmword ptr [XAxis]
	;movss xmm1, real4 ptr [halfPiVec]
	;call QuatAngleAxis
	;movups xmm1, xmmword ptr [MAX_RET_LOC - sizeof ymmword * 4 - sizeof xmmword]
	;call QuatMult

	ConvertHorizonPtToVert ROTATE_POINTS_LOC, MAX_RET_LOC, VERTEX_OFFSET_INDEX * sizeof real4

	call QuatMultVec
	vmovups ymmword ptr [MAX_RET_LOC - sizeof ymmword * 3], ymm0
	mov eax, dword ptr [MAX_RET_LOC - sizeof ymmword * 3 + sizeof real4 * 0]
	mov dword ptr [STORE_LOCATION + VERTEX_OFFSET_INDEX * sizeof real4 - sizeof ymmword * 1], eax
	mov eax, dword ptr [MAX_RET_LOC - sizeof ymmword * 3 + sizeof real4 * 1]
	mov dword ptr [STORE_LOCATION + VERTEX_OFFSET_INDEX * sizeof real4 - sizeof ymmword * 2], eax
	mov eax, dword ptr [MAX_RET_LOC - sizeof ymmword * 3 + sizeof real4 * 2]
	mov dword ptr [STORE_LOCATION + VERTEX_OFFSET_INDEX * sizeof real4 - sizeof ymmword * 3], eax
endm


RestorePoint macro STORE_LOCATION
	movups xmm0, xmmword ptr [STORE_LOCATION]
endm

;;;;what do i mean by vertical versus horizontal vertices? here is an example:
;;;;this is vertical:
;;;;xmm0: 0, 2, 4, 6
;;;;xmm1: 1, 3, 5, 7
;;;;and we want them horizontally sequential, like so:
;;;;ymm2: 0, 1, 2, 3, 4, 5, 6, 7
;;;;or even like so:
;;;;xmm2: 0, 1, 2, 3
;;;;xmm3: 4, 5, 6, 7
;;;;AND ANOTHER ONE
;;;;vertical:
;;;;ymm0: x0, x1, x2, x3, x4, x5, x6, x7
;;;;ymm1: y0, y1, y2, y3, y4, y5, y6, y7
;;;;to horizontal:
;;;;xmm2: x0 - x1, x2 - x3, x4 - x5, x6 -x7
;;;;xmm3: y0 - y1, y2 - y3, y4 - y5, y6 - y7

;loads first vertical vertices from xmmSrc1 and xmmSrc2 to xmmDst
LoadFirstVerticalVertices macro xmmDst, xmmSrc1, xmmSrc2
	movss xmmDst, xmmSrc1
	insertps xmmDst, xmmSrc2, INSERT_0_TO_1
endm

;loads first vertical vertices from xmmSrc1 and xmmSrc2 to xmmDst. INDEX 1, not first vertices.
LoadVerticalVertices1 macro xmmDst, xmmSrc1, xmmSrc2
	insertps xmmDst, xmmSrc1, INSERT_1_TO_0
	insertps xmmDst, xmmSrc2, INSERT_1_TO_1
endm

;loads vertical vertices index 1 from xmmSrc1 and xmmSrc2 to xmmDst. INDEX 1, not first vertices.
LoadVerticalVertices1_3D macro xmmDst, xmmSrc1, xmmSrc2
	insertps xmmDst, xmmSrc1, INSERT_1_TO_0
	insertps xmmDst, xmmSrc2, INSERT_1_TO_1
endm

;loads vertical vertices index 2 from xmmSrc1 and xmmSrc2 to xmmDst
LoadVerticalVertices2 macro xmmDst, xmmSrc1, xmmSrc2
	insertps xmmDst, xmmSrc1, INSERT_2_TO_0
	insertps xmmDst, xmmSrc2, INSERT_2_TO_1
endm

;loads vertical vertices index 3 from xmmSrc1 and xmmSrc2 to xmmDst
LoadVerticalVertices3 macro xmmDst, xmmSrc1, xmmSrc2
	insertps xmmDst, xmmSrc1, INSERT_3_TO_0
	insertps xmmDst, xmmSrc2, INSERT_3_TO_1
endm

;uses ymmword of stack
LoadVerticalVerticesI macro xmmDst, ymmSrc1, ymmSrc2, i
	vmovups ymmword ptr [rbp - sizeof ymmword], ymmSrc1
	movss xmmDst, real4 ptr [rbp - sizeof ymmword + sizeof real4 * (i)]
	vmovups ymmword ptr [rbp - sizeof ymmword], ymmSrc2
	insertps xmmDst, real4 ptr [rbp - sizeof ymmword + sizeof real4 * (i)], INSERT_0_TO_1
endm

;uses ymmword of stack
LoadVerticalVerticesIAtLoc macro xmmDst, ymmSrc1, ymmSrc2, i, ymmwordMem
	vmovups ymmword ptr [ymmwordMem], ymmSrc1
	movss xmmDst, real4 ptr [ymmwordMem + sizeof real4 * (i)]
	vmovups ymmword ptr [ymmwordMem], ymmSrc2
	insertps xmmDst, real4 ptr [ymmwordMem + sizeof real4 * (i)], INSERT_0_TO_1
endm

;uses ymmword of stack.
LoadVerticalVerticesIAtLocPreexisting macro xmmDst, i, ymmwordLoc1, ymmwordLoc2
	movss xmmDst, real4 ptr [ymmwordLoc1 + sizeof real4 * (i)]
	insertps xmmDst, real4 ptr [ymmwordLoc2 + sizeof real4 * (i)], INSERT_0_TO_1
endm

;xmmInt is intermediate register that will be modified. only xmmDst and xmmInt are used.
AbsDwordVec macro xmmDst, xmmInt
	vpsrad xmmInt, xmmDst, 31
	pxor xmmDst, xmmInt
	psubd xmmDst, xmmInt
endm

LoadLinePts macro finalPosLoad, initialPosLoad, diffPtLoad, pointDiffX, pointDiffY, lineRenderLHLbl, noRenderLbl, doneRenderLbl
	finalPosLoad xmm7, xmm4, xmm5;final single-precision floating point value pos
	cvttps2dq xmm7, xmm7;final dword pos
	initialPosLoad xmm8, xmm4, xmm5;initial pos
	diffPtLoad xmm9, pointDiffX, pointDiffY;difference

	RenderLine lineRenderLHLbl, noRenderLbl, doneRenderLbl
endm


RenderLine macro lineRenderLHLbl, noRenderLbl, doneRenderLbl
	
	vcmpss xmm11, xmm9, PosNanVec, EQU_VEC_CMP
	vcmpss xmm10, xmm9, NegNanVec, EQU_VEC_CMP
	por xmm11, xmm10
	movd eax, xmm11
	pextrd ecx, xmm11, 1
	and al, cl
	test al, 1
	jnz doneRenderLbl

	movaps xmm11, xmm9
	dpps xmm9, xmm9, VECTOR_2_DOT_MASK
	vcmpss xmm10, xmm9, real4 ptr [zero], GREATER_VEC_CMP
	rsqrtss xmm9, xmm9
	pand xmm9, xmm10
	vbroadcastss xmm9, xmm9
	mulps xmm9, xmm11
	
	cvttps2dq xmm10, xmm8
	movd ecx, xmm10
	movd edx, xmm7
	pextrd eax, xmm10, 1
	pextrd r8d, xmm7, 1

	pxor xmm11, xmm11
	vcmpps xmm11, xmm9, xmm11, LESS_EQU_VEC_CMP
	movd r9d, xmm11;r9b = xmm9.x == -ve
	pextrd r10d, xmm11, 1;r10b = xmm9.y == -ve
	
	pxor xmm11, xmm11
	vcmpps xmm11, xmm11, xmm9, LESS_EQU_VEC_CMP
	movd r11d, xmm11;r11b = xmm9.x == +ve
	pextrd r12d, xmm11, 1;r12b = xmm9.y == +ve


	cmp ecx, 0
	setle r13b
	and r13b, r9b
	
	cmp eax, 0
	setle r15b
	and r15b, r10b
	or r15b, r13b

	movzx r14d, word ptr [charBufferMaxVal + sizeof word * 2]
	cmp ecx, r14d
	setg r13b
	and r13b, r11b
	or r13b, r15b

	movzx r14d, word ptr [charBufferMaxVal + sizeof word * 3]
	cmp eax, r14d
	setg r15b
	and r15b, r12b
	or r15b, r13b

	
	sub ecx, edx
	mov r9d, ecx

	sar r9d, 31
	xor ecx, r9d
	sub ecx, r9d

	cmp ecx, 1
	setle cl
	sub eax, r8d
	mov r9d, eax

	sar r9d, 31
	xor eax, r9d
	sub eax, r9d

	cmp eax, 1
	setle al
	and al, cl
	or al, r15b
	test al, 1
	jnz doneRenderLbl

	mov eax, -1
lineRenderLHLbl:
		mov r13d, eax

		movaps xmm10, xmm8
		addps xmm8, xmm9
		movd eax, xmm10
		pextrd ecx, xmm10, 1
		movd r8d, xmm8
		pextrd r9d, xmm8, 1

		cmp eax, r8d
		sete r12b
		vcmpps xmm11, xmm9, zeroVec, NOT_EQU_VEC_CMP
		movd r10d, xmm11
		and r12b, r10b
		
		cmp ecx, r9d
		sete r10b
		pextrd r11d, xmm11, 1
		and r10b, r11b
		or r10b, r12b
		test r10b, 1
		jnz doneRenderLbl


		cvttps2dq xmm10, xmm8
		movd ecx, xmm10
		pextrd eax, xmm10, 1

		cmp ecx, 0
		setl dl

		cmp eax, 0
		setl r8b
		or dl, r8b

		movzx r9d, word ptr [charBufferMaxVal + sizeof word * 2]
		cmp ecx, r9d
		setg r8b
		or dl, r8b

		movzx r9d, word ptr [charBufferMaxVal + sizeof word * 3]
		cmp eax, r9d
		setg r8b
		or dl, r8b

		test dl, 1
		jnz noRenderLbl
		;ebx is still holding the horizontal char buffer size
		mul ebx
		add eax, ecx
		mov edx, sizeof CHAR_INFO
		mul edx
		add rax, qword ptr [charBuffer]
		mov byte ptr [rax], 'o'
		;color is stored here because THIS IS A MACRO, NOT A FUNCTION
		mov rcx, qword ptr [CUBE_DATA_PARAM_LOC]
		mov dx, word ptr (Cube ptr [rcx]).color
		mov word ptr [rax + sizeof word], dx
	noRenderLbl:

		psubd xmm10, xmm7
		AbsDwordVec xmm10, xmm11
		pmulld xmm10, xmm10
		movd eax, xmm10
		pextrd ecx, xmm10, 1
		add eax, ecx
		cmp eax, 2
		setl r14b
		cmp r13d, eax
		setnae r15b
		or r14b, r15b
		test r14b, 1
		jz lineRenderLHLbl

	doneRenderLbl:
endm

ProcessX macro curX, curY, intermediate, curPixel, const, area, loopHead, endFuncLabel
	vaddss intermediate, curY, curX
	addss intermediate, const
	movss area, intermediate
	comiss intermediate, real4 ptr [zero]
	jae endFuncLabel
	movups intermediate, xmmword ptr [oneAt1]
	addps curPixel, intermediate
	jmp loopHead
endFuncLabel:

endm

;i think i've *eventually* come to the conclusion that this is the best and only way to write macros in assembly. dont use actual registers, but rather pass them in. same with labels and instructions, therefore the macros have full transparency from the caller as to what they do and you can look at a macro and straight away tell which registers it uses, etc. That's not to say i'm going to go back and change all of the macros that don't match this type of signature, though.
ExtendSignBackwards macro orig, intermediate1, intermediate2
	xor intermediate1, intermediate1
	test orig, SIGN_BIT_WORD
	mov intermediate2, ADD_HIGH_WORD
	cmovnz intermediate1, intermediate2
	or orig, intermediate1
	test orig, SIGN_BIT_WORD
	mov intermediate2, -1
	cmovnz intermediate1, intermediate2
	mov intermediate2, DESTROY_HIGH_WORD
	cmovz intermediate1, intermediate2
	and orig, intermediate1
endm

;area is weighted by inverse area sum 1 / (areaABP + areaBCP + areaCAP).
CalcLighting macro xmmArea, xmmIntermediate, xmmIntermediate2, zLocation, yLocation, xLocation, cumuLocX, cumuLocY, cumuLocZ
	movss xmmIntermediate, real4 ptr [xLocation]
	insertps xmmIntermediate, real4 ptr [yLocation], INSERT_0_TO_1
	insertps xmmIntermediate, real4 ptr [zLocation], INSERT_0_TO_2

	;vcmpps xmmIntermediate2, xmmIntermediate, xmmword ptr [zeroVec], NOT_EQU_VEC_CMP
	;rcpps xmmIntermediate, xmmIntermediate
	;pand xmmIntermediate, xmmIntermediate2
	;vbroadcastss xmmArea, xmmArea
	;mulps xmmIntermediate, xmmArea

	insertps xmmIntermediate2, xmmIntermediate, INSERT_0_TO_0
	mulss xmmIntermediate2, xmmArea
	addss xmmIntermediate2, real4 ptr [cumuLocX]
	movss real4 ptr [cumuLocX], xmmIntermediate2
	
	insertps xmmIntermediate2, xmmIntermediate, INSERT_1_TO_0
	mulss xmmIntermediate2, xmmArea
	addss xmmIntermediate2, real4 ptr [cumuLocY]
	movss real4 ptr [cumuLocY], xmmIntermediate2
	
	insertps xmmIntermediate2, xmmIntermediate, INSERT_2_TO_0
	vcmpss xmmIntermediate, xmmIntermediate2, real4 ptr [zeroVec], NEQU_VEC_CMP_SS
	rcpss xmmIntermediate2, xmmIntermediate2
	pand xmmIntermediate2, xmmIntermediate
	mulss xmmIntermediate2, xmmArea
	addss xmmIntermediate2, real4 ptr [cumuLocZ]
	movss real4 ptr [cumuLocZ], xmmIntermediate2

endm

ClampToScreenBounds macro GPRClamp, GPRInt1, maxScreen
	movzx GPRInt1, word ptr [maxScreen]
	cmp GPRClamp, GPRInt1
	cmovg GPRClamp, GPRInt1
	xor GPRInt1, GPRInt1
	cmp GPRClamp, GPRInt1
	cmovl GPRClamp, GPRInt1
endm

;rcx: the first two screen triangle vertices (x1, y1, x2, y2), rdx: the last screen triangle vertex (yWorld3Real4HighPart, yWorld3Real4LowPart, x3, y3). in other words, the registers store the vertex data BACKWARDS for caller simplification so that we can shift the vertices into the registers. (x1, x2, etc. are words, z1, z2, xWorld1, yWorld1, etc. are single-precision floating point values)
;ymm2:  (xW3, yW2, xW2, yW1, xW1, z3, z2, z1), (where xWorld3 is the lowest real4)
;stack param #1: color of triangle, stack param #2: 
RasterizeTri proc
	push rbp
	mov rbp, rsp
	MAX_RASTERIZE_REAL4_LOC equ sizeof real4 * 8
	sub rsp, MAX_RASTERIZE_REAL4_LOC + sizeof ymmword + sizeof real4 * 5 + sizeof real4
	push r12
	push r13
	push r14
	push r15 
	push rbx
	PushNonVolatileXmms

	vmovups ymmword ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword], ymm2

	mov r10, rcx

	xor r11d, r11d
	mov r11w, r10w;		y2
	
	movsx r11d, r11w

	cvtsi2ss xmm1, r11d
	insertps xmm1, xmm1, INSERT_0_TO_1

	shr r10, NUM_BITS_IN_WORD

	xor r8d, r8d
	mov r8w, r10w;	x2
	
	movsx r8d, r8w

	cvtsi2ss xmm1, r8d

	shr r10, NUM_BITS_IN_WORD
	xor r9d, r9d
	mov r9w, r10w;	y1

	movsx r9d, r9w

	cvtsi2ss xmm0, r9d
	insertps xmm0, xmm0, INSERT_0_TO_1

	;comparing words here because the max data size is word, but moving in the double word because we need to extend the sign
	mov r12d, r11d
	cmp r11w, r9w
	;r11d: min(y1, y2)
	cmovg r11d, r9d
	;r12d: max(y1, y2)
	cmovl r12d, r9d
	shr r10, NUM_BITS_IN_WORD
	mov r9w, r10w;	x1
	
	movsx r9d, r9w

	cvtsi2ss xmm0, r9d

	mov r13d, r8d
	cmp r8w, r9w
	;r8d: min(x1, x2)
	cmovg r8d, r9d
	;r13d: max(x1, x2)
	cmovl r13d, r9d
	mov r9w, dx;	y3

	movsx r9d, r9w

	cvtsi2ss xmm2, r9d
	insertps xmm2, xmm2, INSERT_0_TO_1

	cmp r11w, r9w
	;r11d: min y
	cmovg r11d, r9d
	ClampToScreenBounds r11d, r14d, charBufferMaxVal.Bottom

	cvtsi2ss xmm6, r11d
	;min y @ rbp - sizeof real4 * 7
	movss real4 ptr [rbp - sizeof real4 * 7], xmm6
	comiss xmm6, xmm6
	jne endOfRasterFunc

	cmp r12w, r9w
	;r12d: max y
	cmovl r12d, r9d
	ClampToScreenBounds r12d, r14d, charBufferMaxVal.Bottom

	cmp r12d, r11d
	jle endOfRasterFunc
	;max y @ rbp - sizeof real4 * 5
	cvtsi2ss xmm6, r12d
	movss real4 ptr [rbp - sizeof real4 * 5], xmm6
	comiss xmm6, xmm6
	jne endOfRasterFunc

	shr rdx, NUM_BITS_IN_WORD
	mov r9w, dx;	x3

	movsx r9d, r9w

	shr rdx, NUM_BITS_IN_WORD
	mov dword ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4], edx
	
	movss xmm5, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 3]
	insertps xmm5, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 4], INSERT_0_TO_1
	insertps xmm5, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword], INSERT_0_TO_2

	movss xmm6, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 5]
	insertps xmm6, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 6], INSERT_0_TO_1
	insertps xmm6, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 1], INSERT_0_TO_2

	movss xmm7, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 7]
	insertps xmm7, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 1], INSERT_0_TO_1
	insertps xmm7, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 2], INSERT_0_TO_2

	vsubps xmm5, xmm6, xmm5
	vsubps xmm6, xmm7, xmm6

	VecCrossMacro xmm5, xmm6, xmm7
	;cross product in xmm5
	Vec3NormalizeMacro xmm5, xmm6, xmm7
	Vector3Dot xmm5, xmmword ptr [LightDirection]
	;mulss xmm5, real4 ptr [negOne]
	addss xmm5, real4 ptr [one]
	mulss xmm5, real4 ptr [NormalLightingScale]

	SURFACE_NORMAL_LIGHT_CALC_LOC equ MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 5 - sizeof real4
	movss real4 ptr [rbp - SURFACE_NORMAL_LIGHT_CALC_LOC], xmm5

	cvtsi2ss xmm2, r9d
	cmp r8w, r9w
	;r8d: min x
	cmovg r8d, r9d
	ClampToScreenBounds r8d, r14d, charBufferMaxVal.Right

	cvtsi2ss xmm6, r8d
	;min x @ rbp - sizeof real4 * 6
	movss real4 ptr [rbp - sizeof real4 * 6], xmm6
	comiss xmm6, xmm6
	jne endOfRasterFunc

	cmp r13w, r9w
	;r13d: max x
	cmovl r13d, r9d
	ClampToScreenBounds r13d, r14d, charBufferMaxVal.Right

	cmp r13d, r8d
	jle endOfRasterFunc
	;max x @ rbp - sizeof real4 * 4
	cvtsi2ss xmm6, r13d
	movss real4 ptr [rbp - sizeof real4 * 4], xmm6
	comiss xmm6, xmm6
	jne endOfRasterFunc

	;xmm0: (x1, y1)
	;xmm1: (x2, y2)
	;xmm2: (x3, y3)

	;min x
	cvtsi2ss xmm9, r8d

	;min y
	cvtsi2ss xmm10, r11d
	
	;xmm10: (min y, min x)
	insertps xmm10, xmm9, INSERT_0_TO_1

	vsubps xmm3, xmm0, xmm1
	pshufd xmm3, xmm3, SHUFFLE_CROSS_X_Y
	mulss xmm3, negOne
	;xmm12: b.y - a.y vertex 0
	movss xmm12, xmm3
	insertps xmm6, xmm3, INSERT_1_TO_0
	;a.x - b.x vertex 0 @ rbp - sizeof real4
	movss real4 ptr [rbp - sizeof real4], xmm6

	;xmm3: p0.x(b.y - a.y) vertex 0
	mulss xmm3, real4 ptr [rbp - sizeof real4 * 6]
	insertps xmm9, xmm3, INSERT_1_TO_0
	;xmm9: p0.y(a.x - b.x) vertex 0
	mulss xmm9, xmm10

	vsubps xmm4, xmm1, xmm2
	pshufd xmm4, xmm4, SHUFFLE_CROSS_X_Y
	mulss xmm4, negOne
	;xmm13: b.y - a.y vertex 1
	movss xmm13, xmm4
	insertps xmm6, xmm4, INSERT_1_TO_0
	;a.x - b.x vertex 1 @ rbp - sizeof real4 * 2
	movss real4 ptr [rbp - sizeof real4 * 2], xmm6

	;xmm4: p0.x(b.y - a.y) vertex 1
	mulss xmm4, real4 ptr [rbp - sizeof real4 * 6]
	insertps xmm15, xmm4, INSERT_1_TO_0
	;xmm15: p0.y(a.x - b.x) vertex 1
	mulss xmm15, xmm10
	
	vsubps xmm5, xmm2, xmm0
	pshufd xmm5, xmm5, SHUFFLE_CROSS_X_Y
	mulss xmm5, negOne
	;xmm14: b.y - a.y vertex 2
	movss xmm14, xmm5
	insertps xmm6, xmm5, INSERT_1_TO_0
	;a.x - b.x vertex 2 @ rbp - sizeof real4 * 3
	movss real4 ptr [rbp - sizeof real4 * 3], xmm6

	;xmm5: p0.x(b.y - a.y) vertex 2
	mulss xmm5, real4 ptr [rbp - sizeof real4 * 6]
	insertps xmm11, xmm5, INSERT_1_TO_0
	;xmm11: p0.y(a.x - b.x) vertex 2
	mulss xmm11, xmm10
	
	pshufd xmm6, xmm0, SHUFFLE_CROSS_X_Y
	mulps xmm6, xmm1
	pshufd xmm7, xmm1, SHUFFLE_CROSS_X_Y
	mulps xmm7, xmm2
	pshufd xmm8, xmm2, SHUFFLE_CROSS_X_Y
	mulps xmm8, xmm0

	;xmm6: b.x * a.y - b.y * a.x vertex 0
	hsubps xmm6, xmm6
	
	;xmm7: b.x * a.y - b.y * a.x vertex 1
	hsubps xmm7, xmm7
	
	;xmm8: b.x * a.y - b.y * a.x vertex 2
	hsubps xmm8, xmm8
	

	;iff (p.x(b.y - a.y) + p.y(a.x - b.x) + b.x * a.y - b.y * a.x) > 0, the point is on the right side of the line.

	subss xmm10, one
	subss xmm9, real4 ptr [rbp - sizeof real4]
	subss xmm15, real4 ptr [rbp - sizeof real4 * 2]
	subss xmm11, real4 ptr [rbp - sizeof real4 * 3]

	mov r9b, byte ptr [rbp + 32 + 8 + 8 + 8]

rasterizeYHead:
	movss xmm1, real4 ptr [rbp - sizeof real4 * 6]

	movss xmm3, xmm1
	mulss xmm3, xmm12
	movss xmm4, xmm1
	mulss xmm4, xmm13
	movss xmm5, xmm1
	mulss xmm5, xmm14

	subss xmm3, xmm12
	subss xmm4, xmm13
	subss xmm5, xmm14

	addss xmm10, one
	insertps xmm10, xmm1, INSERT_0_TO_1
	comiss xmm10, real4 ptr [rbp - sizeof real4 * 5]
	ja breakRasterizeY
	addss xmm9, real4 ptr [rbp - sizeof real4]
	addss xmm15, real4 ptr [rbp - sizeof real4 * 2]
	addss xmm11, real4 ptr [rbp - sizeof real4 * 3]
	rasterizeXHead:
		insertps xmm1, xmm10, INSERT_1_TO_0
		comiss xmm1, real4 ptr [rbp - sizeof real4 * 4]
		ja rasterizeYHead

		addss xmm3, xmm12
		addss xmm4, xmm13
		addss xmm5, xmm14
		
		cvtss2si rax, xmm10
		insertps xmm1, xmm10, INSERT_1_TO_0
		cvtss2si rcx, xmm1
		cmp rax, 0
		setl bl
		cmp rcx, 0
		setl dl
		or bl, dl
		;REMEMBER xmm10 is y, x NOT x, y
		movzx rdx, charBufferMaxVal.Bottom
		cmp rax, rdx
		setg dl
		or bl, dl
		movzx rdx, charBufferMaxVal.Right
		cmp rcx, rdx
		setg dl
		or bl, dl
		test bl, 1
		jnz skipRender
		
		ProcessX xmm3, xmm9, xmm1, xmm10, xmm6, xmm2, rasterizeXHead, efLbl1

		ProcessX xmm4, xmm15, xmm1, xmm10, xmm7, xmm0, rasterizeXHead, efLbl2

		ProcessX xmm5, xmm11, xmm1, xmm10, xmm8, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC], rasterizeXHead, efLbl3

		movss xmm1, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC]
		addss xmm1, xmm0
		addss xmm1, xmm2
		movd edx, xmm1
		cmp edx, -1
		jz skipRender
		rcpss xmm1, xmm1

		movss real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 5], xmm3
		movss xmm3, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC]
		mulss xmm3, xmm1
		movss real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC], xmm3
		mulss xmm0, xmm1
		mulss xmm2, xmm1

		xorpd xmm1, xmm1

		movss real4 ptr [rbp - 72], xmm1
		movss real4 ptr [rbp - 76], xmm1
		movss real4 ptr [rbp - 80], xmm1
		;had to use rbp - 72 here otherwise the line is too long and the compiler can't handle it, but it's rbp - sizeof real4 * 9 - sizeof ymmword - sizeof real4 * 2
		;rbp - 76 is rbp - sizeof real4 * 9 - sizeof ymmword - sizeof real4 * 3, and so on.
		CalcLighting xmm0, xmm3, xmm1, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 4, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 3, rbp - 72, rbp - 76, rbp - 80
		RASTERIZE_X_LOC_1 equ rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 5
		movss xmm0, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC]
		CalcLighting xmm0, xmm3, xmm1, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 1, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 6, RASTERIZE_X_LOC_1, rbp - 72, rbp - 76, rbp - 80
		RASTERIZE_Y_LOC_2 equ rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 1
		CalcLighting xmm2, xmm3, xmm1, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 2, RASTERIZE_Y_LOC_2, rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword + sizeof real4 * 7, rbp - 72, rbp - 76, rbp - 80

		movss xmm0, real4 ptr [rbp - 80]
		xorpd xmm2, xmm2
		vcmpss xmm2, xmm0, xmm2, NEQU_VEC_CMP_SS
		vcmpss xmm3, xmm0, xmm0, EQU_VEC_CMP_SS
		por xmm2, xmm3
		rcpss xmm0, xmm0
		pand xmm0, xmm2
		movss real4 ptr [rbp - 80], xmm0

		xorpd xmm3, xmm3
		comiss xmm0, xmm3
		movss xmm3, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 5]
		ja skipRender

		test r9b, 1
		jnz flatShade

		insertps xmm1, xmm0, INSERT_0_TO_2
		insertps xmm1, real4 ptr [rbp - 72], INSERT_0_TO_0
		insertps xmm1, real4 ptr [rbp - 76], INSERT_0_TO_1

		movaps xmm0, xmm1
		dpps xmm1, xmm1, VECTOR_3_DOT_MASK
		xorpd xmm2, xmm2
		cmpss xmm2, xmm1, LESS_VEC_CMP
		vbroadcastss xmm2, xmm2
		rsqrtss xmm1, xmm1
		vbroadcastss xmm1, xmm1
		mulps xmm1, xmm0
		pand xmm1, xmm2

		Vector3Dot xmm1, xmmword ptr [LightDirection]

		jmp skipFlatShadeInit
	flatShade:
		movss xmm3, real4 ptr [rbp - MAX_RASTERIZE_REAL4_LOC - sizeof ymmword - sizeof real4 * 5]
		FANCY_FLAT_SHADING equ 0
		ife FANCY_FLAT_SHADING
		xorpd xmm1, xmm1
		endif
	skipFlatShadeInit:
		
		movss xmm0, real4 ptr [rbp - SURFACE_NORMAL_LIGHT_CALC_LOC]
		addss xmm1, xmm0
		mulss xmm1, real4 ptr [oneHalf]
		addss xmm1, real4 ptr [LightingOffset]
		minss xmm1, real4 ptr [one]
		maxss xmm1, real4 ptr [zero]

		mulss xmm1, LAST_LIGHTING_CHAR

		movzx rdx, word ptr [charbufferSize]
		mul rdx
		add rax, rcx
		mov rcx, sizeof CHAR_INFO
		mul rcx
		mov rbx, rax
		add rax, qword ptr [charBuffer]
		add rbx, qword ptr [zBuffer]
		cvtss2si rdx, xmm1
		lea rcx, LIGHTING_CHARS
		add rdx, rcx

		movss xmm1, real4 ptr [rbp - 80]

		movss xmm0, real4 ptr [rbx]
		comiss xmm0, xmm1
		movzx rcx, byte ptr [rdx]
		;we reverse the conditions of the z buffer because we define things in front of the camera as having a -ve z
		cmovb rdx, rcx
		movzx rcx, byte ptr [rax]
		cmovae rdx, rcx
		;current z buffer value @ rbx
		movd ecx, xmm1
		cmovb r8d, ecx
		cmovae r8d, real4 ptr [rbx]
		mov dword ptr [rbx], r8d

		mov byte ptr [rax], dl
		;add 8 for return address and 8 for original value of rbp
		mov dx, word ptr [rbp + 32 + 8 + 8]
		movzx r8d, word ptr [rax + sizeof word]
		cmovae edx, r8d
		mov word ptr [rax + sizeof word], dx
		
	skipRender:
		;xmm10: y, x
		movups xmm1, xmmword ptr [oneAt1]
		addps xmm10, xmm1

		jmp rasterizeXHead
	jmp rasterizeYHead
breakRasterizeY:
endOfRasterFunc:

	PopNonVolatileXmms
	pop rbx
	pop r15
	pop r14
	pop r13
	pop r12
	mov rsp, rbp
	pop rbp
	ret
RasterizeTri endp

;initial:
;0, 1, 2, 3, 4, 5, 6, 7

;desired:
;0, 4, 1, 5, 2, 6, 3, 7

;transformations:
;0, 4, 2, 3, 1, 5, 6, 7

;0, 4, 1, 3, 2, 5, 6, 7

;0, 4, 1, 6, 2, 5, 3, 7

;0, 4, 1, 5, 2, 6, 3, 7

;|  |  |  |  |  |  |  |
;|  |  |  |  |  |  |  |
;|  |  |  |  |  |  |  |
;\/ \/ \/ \/ \/ \/ \/ \/

;TODO: use more intermediate registers so that this can be done in less instructions
InterleaveVertices macro loc
	movss xmm3, real4 ptr [loc + sizeof real4 * 1]
	movss xmm11, real4 ptr [loc + sizeof real4 * 4]
	movss real4 ptr [loc + sizeof real4 * 4], xmm3
	movss real4 ptr [loc + sizeof real4 * 1], xmm11

	movss xmm3, real4 ptr [loc + sizeof real4 * 2]
	movss xmm11, real4 ptr [loc + sizeof real4 * 4]
	movss real4 ptr [loc + sizeof real4 * 4], xmm3
	movss real4 ptr [loc + sizeof real4 * 2], xmm11

	movss xmm3, real4 ptr [loc + sizeof real4 * 3]
	movss xmm11, real4 ptr [loc + sizeof real4 * 6]
	movss real4 ptr [loc + sizeof real4 * 6], xmm3
	movss real4 ptr [loc + sizeof real4 * 3], xmm11

	movss xmm3, real4 ptr [loc + sizeof real4 * 3]
	movss xmm11, real4 ptr [loc + sizeof real4 * 5]
	movss real4 ptr [loc + sizeof real4 * 5], xmm3
	movss real4 ptr [loc + sizeof real4 * 3], xmm11
endm

;xmmReg1: (x1, y1, x2, y2) (where y2 is the lowest word), xmmReg2: (yW3Real4HighPart, yW3Real4LowPart, y3, x3)
LoadPointsAndRasterize macro xmmReg1, xmmReg2, xmmReg3, intGpr1, intGpr2, intGpr3, intGprD1, intGprD2, intGprD3, yYmmLoc, lastVertexindex

	xor intGprD2, intGprD2
	movd intGprD2, xmmReg1
	shl intGpr2, NUM_BITS_IN_WORD
	xor intGprD1, intGprD1
	extractps intGprD1, xmmReg1, INSERT_1
	and intGprD1, DESTROY_HIGH_WORD
	or intGprD2, intGprD1
	shl intGpr2, NUM_BITS_IN_WORD
	;;TODO: check if you can remove the xor in these parts (except for the first instance of the instruction to clear intGprD1)
	xor intGprD1, intGprD1
	movd intGprD1, xmmReg2
	and intGprD1, DESTROY_HIGH_WORD
	or intGpr2, intGpr1
	shl intGpr2, NUM_BITS_IN_WORD
	xor intGprD1, intGprD1
	extractps intGprD1, xmmReg2, INSERT_1
	and intGprD1, DESTROY_HIGH_WORD
	or intGpr2, intGpr1
	mov intGprD3, dword ptr [yYmmLoc + sizeof real4 * lastVertexindex]
	shl intGpr3, NUM_BITS_IN_WORD
	xor intGprD1, intGprD1
	extractps intGprD1, xmmReg3, INSERT_0
	and intGprD1, DESTROY_HIGH_WORD
	or intGpr3, intGpr1
	shl intGpr3, NUM_BITS_IN_WORD
	xor intGprD1, intGprD1
	extractps intGprD1, xmmReg3, INSERT_1
	and intGprD1, DESTROY_HIGH_WORD
	or intGpr3, intGpr1

	call RasterizeTri
endm

LoadPointsAndRasterizeOuter macro xmmInt1, xmmInt2, xmmInt3, ymmInt1, ymmInt2, ymmInt3, intGpr1, intGpr2, intGpr3, intGprD1, intGprD2, intGprD3, intGpr4, xLoc, yLoc, zLoc, intLoc, intLoc2, faceOffset, bIsPlane

	lea intGpr1, FaceIndexBuffer
	mov intGpr2, bIsPlane
	and intGpr1, intGpr2
	lea intGpr3, CubeFaceIndexBuffer
	not intGpr2
	and intGpr3, intGpr2
	lea intGpr4, [intGpr1 + intGpr3]
	movzx intGpr1, byte ptr [intGpr4 + sizeof byte * 0 + faceOffset]
	movzx intGpr2, byte ptr [intGpr4 + sizeof byte * 1 + faceOffset]
	movzx intGpr3, byte ptr [intGpr4 + sizeof byte * 2 + faceOffset]

	movss xmmInt1, real4 ptr [zLoc + sizeof real4 * intGpr1]
	movss real4 ptr [intLoc + sizeof real4 * 0], xmmInt1
	movss xmmInt1, real4 ptr [zLoc + sizeof real4 * intGpr2]
	movss real4 ptr [intLoc + sizeof real4 * 1], xmmInt1
	movss xmmInt1, real4 ptr [zLoc + sizeof real4 * intGpr3]
	movss real4 ptr [intLoc + sizeof real4 * 2], xmmInt1
	movss xmmInt1, real4 ptr [xLoc + sizeof real4 * intGpr1]
	movss real4 ptr [intLoc + sizeof real4 * 3], xmmInt1
	movss xmmInt1, real4 ptr [yLoc + sizeof real4 * intGpr1]
	movss real4 ptr [intLoc + sizeof real4 * 4], xmmInt1
	movss xmmInt1, real4 ptr [xLoc + sizeof real4 * intGpr2]
	movss real4 ptr [intLoc + sizeof real4 * 5], xmmInt1
	movss xmmInt1, real4 ptr [yLoc + sizeof real4 * intGpr2]
	movss real4 ptr [intLoc + sizeof real4 * 6], xmmInt1
	movss xmmInt1, real4 ptr [xLoc + sizeof real4 * intGpr3]
	movss real4 ptr [intLoc + sizeof real4 * 7], xmmInt1

	vmovups ymmInt3, ymmword ptr [intLoc]
	;ymmInt3: (xW3, yW2, xW2, yW1, xW1, z3, z2, z1)
	
	LoadVerticalVerticesIAtLoc xmm7, ymm4, ymm5, intGpr1, intLoc2
	LoadVerticalVerticesIAtLoc xmm3, ymm4, ymm5, intGpr2, intLoc2
	LoadVerticalVerticesIAtLoc xmm6, ymm4, ymm5, intGpr3, intLoc2

	LoadPointsAndRasterize xmm7, xmm3, xmm6, intGpr1, intGpr2, intGpr3, intGprD1, intGprD2, intGprD3, yLoc, intGpr3
endm

;ymm0: x screen coords, ymm1: y screen coords, r8: index of coord 0
;returns whether the face should be rendered in al.
CheckClockwiseFace proc
	push rbp
	mov rbp, rsp
	sub rsp, sizeof ymmword * 2
	sub rsp, sizeof xmmword
	movups xmmword ptr [rsp], xmm6

	dec r8
	mov rcx, 3
	mov rax, r8
	mul rcx
	vmovups ymmword ptr [rbp - sizeof ymmword], ymm0
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymm1
	lea r9, FaceIndexBuffer
	mov r11, r12
	and r9, r11
	lea r10, CubeFaceIndexBuffer
	not r11
	and r10, r11
	lea rcx, [r10 + r9]
	movzx r8, byte ptr [rcx + rax]
	LoadVerticalVerticesIAtLocPreexisting xmm2, r8, rbp - sizeof ymmword, rbp - sizeof ymmword * 2
	movzx r8, byte ptr [rcx + sizeof byte * 1 + rax]
	LoadVerticalVerticesIAtLocPreexisting xmm3, r8, rbp - sizeof ymmword, rbp - sizeof ymmword * 2
	movzx r8, byte ptr [rcx + sizeof byte * 2 + rax]
	LoadVerticalVerticesIAtLocPreexisting xmm4, r8, rbp - sizeof ymmword, rbp - sizeof ymmword * 2
	vpsubd xmm5, xmm3, xmm2
	shufps xmm5, xmm5, SHUFFLE_CROSS_X_Y
	movups xmm6, xmmword ptr [NegateFistDword]
	pmulld xmm5, xmm6
	vpsubd xmm6, xmm2, xmm4
	cvtdq2ps xmm5, xmm5
	cvtdq2ps xmm6, xmm6
	Vector3Dot xmm6, xmm5
	comiss xmm6, real4 ptr [zero]
	seta al

	movups xmm6, xmmword ptr [rsp]
	mov rsp, rbp
	pop rbp
	ret
CheckClockwiseFace endp

RestoreRasterizationPoints macro ymmX, ymmY, xLoc, yLoc
	vmovups ymmX, ymmword ptr [xLoc]
	vmovups ymmY, ymmword ptr [yLoc]
endm

TaylorCos macro xmmInput, xmmInt2, xmmInt3, xmmInt4, xmmResult, xmmRadius, GPRD1, GPRD2, GPRD3, GPRD4, cosHead, factHead, powerHead
	divss xmmInput, xmmRadius
	;xmmInput: range from negative pi to pi to take the cos value of, "x"
	mulss xmmInput, real4 ptr [piVec]

	movss xmmResult, real4 ptr [zero]
	;GPRD1: double current resolution
	;GPRD3: current resolution
	mov GPRD3, SPHERE_COORD_EXTRAPOLATE_RES

cosHead:
	movss xmmInt3, xmmInput
	mov GPRD1, GPRD3
	shl GPRD1, 1
	mov GPRD2, GPRD1
	dec GPRD2

powerHead:
	mulss xmmInt3, xmmInput
	loop powerHead

	mov GPRD2, GPRD3
	and GPRD2, 1
	xor GPRD2, 1
	shl GPRD2, 1
	dec GPRD2

	cvtsi2ss xmmInt4, GPRD2
	mulss xmmInt3, xmmInt4

	cvtsi2ss xmmInt2, GPRD1
	movss xmmInt4, xmmInt2
	mov GPRD2, GPRD1
	;subbing by 2 to get rid of cases where xmmInt2 is 0 and 1
	sub GPRD2, 2
	mov GPRD4, 1
	cmp GPRD2, 1
	cmovl GPRD2, GPRD4
factHead:
	subss xmmInt2, real4 ptr [one]
	mulss xmmInt4, xmmInt2
	loop factHead

	;rcpss xmmInt4, xmmInt4
	divss xmmInt3, xmmInt4
	addss xmmResult, xmmInt3

	dec GPRD3
	test GPRD3, -1
	jnz cosHead
	addss xmmResult, real4 ptr [one]
endm

;;this technically doesn't render a sphere, it just renders a really convincing cirlce
;;rcx: pointer to Sphere struct data.
RenderSphere proc
	push rbx
	push r12
	push r13
	push r14
	push r15
	PushXmm xmm6
	PushXmm xmm7
	PushXmm xmm8
	PushXmm xmm9
	PushXmm xmm10
	PushXmm xmm11
	PushXmm xmm12
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword + sizeof qword + 40

	movss xmm0, (Sphere ptr [rcx]).positionX
	addss xmm0, real4 ptr [cameraInputX]
	movss xmm1, (Sphere ptr [rcx]).positionY
	addss xmm1, real4 ptr [cameraInputY]
	movss xmm2, (Sphere ptr [rcx]).positionZ
	addss xmm2, real4 ptr [cameraInputZ]

	movss (Sphere ptr [rcx]).positionX, xmm0
	movss (Sphere ptr [rcx]).positionY, xmm1
	movss (Sphere ptr [rcx]).positionZ, xmm2

	SPHERE_DATA_STACK_LOC equ rbp - sizeof xmmword - sizeof qword
	mov qword ptr [SPHERE_DATA_STACK_LOC], rcx
	movups xmm0, xmmword ptr [XAxis]
	movss xmm1, real4 ptr [camRotationX]
	call QuatAngleAxis
	movups xmmword ptr [rbp - sizeof xmmword], xmm0
	
	movups xmm0, xmmword ptr [worldUp]
	movss xmm1, real4 ptr [camRotationY]
	call QuatAngleAxis
	movups xmm1, xmmword ptr [rbp - sizeof xmmword]
	call QuatMult
	mov rcx, qword ptr [SPHERE_DATA_STACK_LOC]

	movss xmm1, (Sphere ptr [rcx]).positionX
	insertps xmm1, (Sphere ptr [rcx]).positionY, INSERT_0_TO_1
	insertps xmm1, (Sphere ptr [rcx]).positionZ, INSERT_0_TO_2
	call QuatMultVec
	movups xmmword ptr [rbp - sizeof xmmword], xmm0
	mov rcx, qword ptr [SPHERE_DATA_STACK_LOC]

	movss (Sphere ptr [rcx]).positionX, xmm0
	movss xmm1, real4 ptr [rbp - sizeof real4 * 3]
	movss (Sphere ptr [rcx]).positionY, xmm1
	movss xmm2, real4 ptr [rbp - sizeof real4 * 2]
	movss (Sphere ptr [rcx]).positionZ, xmm2
	
	comiss xmm2, real4 ptr [zero]
	jae endFunc

	;xmm5: sphere radius
	movss xmm5, (Sphere ptr [rcx]).radiusSqr

	mov r15w, (Sphere ptr [rcx]).color
	mov r13b, byte ptr (Sphere ptr [rcx]).resolution
	xor r14w, r14w
	
	movzx eax, word ptr [charbufferSize]
	cvtsi2ss xmm3, eax
	movzx eax, word ptr [charbufferSize + sizeof word]
	cvtsi2ss xmm4, eax

	divss xmm0, xmm2
	divss xmm1, xmm2
	mulss xmm0, xmm3
	mulss xmm1, xmm4
	movss xmm6, xmm3
	movss xmm7, xmm4
	mulss xmm6, real4 ptr [oneHalf]
	mulss xmm7, real4 ptr [oneHalf]
	addss xmm0, xmm6
	addss xmm1, xmm7

	insertps xmm0, xmm1, INSERT_0_TO_1

	divss xmm5, xmm2
	pand xmm5, xmmword ptr [ABS_VALUE_MASK_F]
	vbroadcastss xmm5, xmm5
	
	movups xmm11, (Sphere ptr [rcx]).scaleVector

	sqrtss xmm12, xmm5
	vbroadcastss xmm12, xmm12
	divps xmm12, xmm11

	;xmm0: the centre of the sphere in screen space

	;xmm9: the final pixel coordinate
	vaddps xmm9, xmm0, xmm12
	;xmm8: the current pixel coordinate
	vsubps xmm8, xmm0, xmm12

	movzx ebx, (SMALL_RECT ptr [charBufferMaxVal]).Right
	movzx r10d, (SMALL_RECT ptr [charBufferMaxVal]).Bottom

sphereRenderHead:
	vsubps xmm7, xmm8, xmm0
	mulps xmm7, xmm11

	movaps xmm6, xmm7
	divps xmm6, xmm12
	divps xmm6, xmm11

	dpps xmm7, xmm7, VECTOR_2_DOT_MASK
	comiss xmm7, xmm5
	seta r8b

	cvttps2dq xmm7, xmm8
	movd eax, xmm7
	pextrd edx, xmm7, INSERT_1
	
	cmp eax, 0
	setl r9b
	or r8b, r9b
	cmp edx, 0
	setl r9b
	or r8b, r9b
	cmp eax, ebx
	setg r9b
	or r8b, r9b
	cmp edx, r10d
	setg r9b
	or r8b, r9b
	test r8b, 1
	jnz noRender

	mov ax, r14w
	div r13b
	inc r14b
	test ah, -1
	movd eax, xmm7
	jnz doPastRender
	
	;z = sqrt(-y^2-x^2+1)
	movss xmm1, xmm6
	mulss xmm1, xmm1
	mulss xmm1, real4 ptr [negOne]
	insertps xmm2, xmm6, INSERT_1_TO_0
	mulss xmm2, xmm2
	subss xmm1, xmm2
	addss xmm1, real4 ptr [one]
	pand xmm1, xmmword ptr [ABS_VALUE_MASK_F]
	sqrtss xmm1, xmm1
	insertps xmm6, xmm1, INSERT_0_TO_2
	
	mulps xmm6, xmm11
	mulps xmm6, xmm12
	
	mov rcx, qword ptr [SPHERE_DATA_STACK_LOC]
	movss xmm2, (Sphere ptr [rcx]).positionX
	insertps xmm2, (Sphere ptr [rcx]).positionY, INSERT_0_TO_1
	insertps xmm2, (Sphere ptr [rcx]).positionZ, INSERT_0_TO_2
	addps xmm6, xmm2
	insertps xmm2, xmm2, INSERT_2_TO_0
	;if it ain't broke, don't fix it.
	mulss xmm1, real4 ptr [sphereMagicRadiusValue]
	addss xmm2, xmm1
	insertps xmm4, xmm2, INSERT_0_TO_1

	Vec3NormalizeMacro xmm6, xmm1, xmm2
	Vector3Dot xmm6, xmmword ptr [LightDirection]
	mulss xmm6, real4 ptr [negOne]
	addss xmm6, real4 ptr [one]
	mulss xmm6, real4 ptr [oneHalf]
	mulss xmm6, real4 ptr [LAST_LIGHTING_CHAR]
	cvtss2si r12d, xmm6
	lea r11, LIGHTING_CHARS 
	add r11, r12
	mov r11b, byte ptr [r11]

doPastRender:
	mov r8d, eax
	mov eax, edx
	movzx r9d, word ptr [charbufferSize]
	mul r9d
	mov edx, eax
	mov eax, r8d

	;eax holds screen pos of centre of circle.
	add eax, edx
	mov r9d, sizeof CHAR_INFO
	mul r9d
	mov r9, zBuffer
	movss xmm1, real4 ptr [rax + r9]
	insertps xmm2, xmm4, INSERT_1_TO_0
	comiss xmm1, xmm2
	jae noRender
	movss real4 ptr [rax + r9], xmm2
	add rax, qword ptr [charBuffer]
	mov byte ptr [rax], r11b
	mov word ptr [rax + sizeof word], r15w
noRender:
	addss xmm8, real4 ptr [one]
	comiss xmm8, xmm9
	jb sphereRenderHead
	movss xmm8, xmm0
	subss xmm8, xmm12
	addps xmm8, xmmword ptr [oneAt1]
	vcmpps xmm10, xmm8, xmm9, LESS_VEC_CMP
	extractps r12d, xmm10, INSERT_1
	test r12d, 1
	jnz sphereRenderHead


endFunc:
	mov rsp, rbp
	pop rbp
	PopXmm xmm12
	PopXmm xmm11
	PopXmm xmm10
	PopXmm xmm9
	PopXmm xmm8
	PopXmm xmm7
	PopXmm xmm6
	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	ret
RenderSphere endp

RenderModels proc
	push rbx
	push r12
	push r13
	push r14
	push r15

	mov r13, qword ptr [allModels]

	mov rcx, qword ptr [numModels]

renderModelHead:
		mov rbx, rcx
		
		mov rcx, qword ptr [r13 + rbx * sizeof qword - sizeof qword]
		mov r14, qword ptr (model ptr [rcx]).cubes
		mov ecx, dword ptr (model ptr [rcx]).numCubes
	setCubePositionHead:
			mov r12, rcx

			mov rax, r12
			mov rdx, sizeof Cube
			mul rdx
			lea rdx, [r14 + rax - sizeof Cube]
			movups xmm0, xmmword ptr (Cube ptr [rdx]).framePosAdd
			mov r15, rdx
			call AddFinalCubePosition
			xorpd xmm0, xmm0
			movups xmmword ptr (Cube ptr [r15]).framePosAdd, xmm0

			mov rcx, r12
			loop setCubePositionHead

		mov rcx, qword ptr [r13 + rbx * sizeof qword - sizeof qword]
		call RenderModel

		mov rcx, rbx
	loop renderModelHead

	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	ret
RenderModels endp

;;renders a cube adjusted for input
;;stack param: data of cube (Cube struct)
RenderCube proc

	push rbx
	push r12
	push r13
	push r14
	push r15
	PushNonVolatileXmms
	push rbp
	mov rbp, rsp
	sub rsp, sizeof ymmword * 3 + sizeof ymmword * 3 + sizeof ymmword * 4 + sizeof xmmword + 30h
	
	;dont forget to add sizeof qword for return address
	CUBE_DATA_PARAM_LOC equ rbp + 32 + sizeof qword * 7 + sizeof xmmword * NUM_NON_VOLATILE_XMM
	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
	vmovups ymm4, (Cube ptr [rax]).xVert
	vmovups ymm5, (Cube ptr [rax]).yVert
	vmovups ymm6, (Cube ptr [rax]).zVert
	
	;i don't want to abstract the following into a macro even though it's used twice, because i don't like passing in instructions as macro arguments.
	movss xmm12, (Cube ptr [rax]).centre
	vbroadcastss ymm12, xmm12
	vsubps ymm4, ymm4, ymm12

	lea rdx, (Cube ptr [rax]).centre
	movss xmm12, real4 ptr [rdx + sizeof real4]
	vbroadcastss ymm12, xmm12
	vsubps ymm5, ymm5, ymm12

	movss xmm12, real4 ptr [rdx + sizeof real4 * 2]
	vbroadcastss ymm12, xmm12
	vsubps ymm6, ymm6, ymm12

	vmovups ymmword ptr [rbp - sizeof ymmword * 1], ymm4;;;x
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymm5;;;y
	vmovups ymmword ptr [rbp - sizeof ymmword * 3], ymm6;;;z

	rotated_points_loc equ rbp - sizeof ymmword * 3

	movss xmm6, real4 ptr (Cube ptr [rax]).rotationX
	movss xmm7, real4 ptr (Cube ptr [rax]).rotationY
	
	RotateVertices rbp, rotated_points_loc, 0
	RotateVertices rbp, rotated_points_loc, 1
	RotateVertices rbp, rotated_points_loc, 2
	RotateVertices rbp, rotated_points_loc, 3
	
	RotateVertices rbp, rotated_points_loc, 4
	RotateVertices rbp, rotated_points_loc, 5
	RotateVertices rbp, rotated_points_loc, 6
	RotateVertices rbp, rotated_points_loc, 7
	
	vmovups ymm4, ymmword ptr [rotated_points_loc - sizeof ymmword * 1]
	vmovups ymm5, ymmword ptr [rotated_points_loc - sizeof ymmword * 2]
	vmovups ymm6, ymmword ptr [rotated_points_loc - sizeof ymmword * 3]
	
	movss xmm0, real4 ptr [cameraInputX]
	movss xmm1, real4 ptr [cameraInputY]
	movss xmm2, real4 ptr [cameraInputZ]
	vbroadcastss ymm0, xmm0
	vbroadcastss ymm1, xmm1
	vbroadcastss ymm2, xmm2

	vaddps ymm4, ymm4, ymm0
	vaddps ymm5, ymm5, ymm1
	vaddps ymm6, ymm6, ymm2

	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]

	movss xmm12, (Cube ptr [rax]).centre
	vbroadcastss ymm12, xmm12
	vaddps ymm4, ymm4, ymm12

	lea rdx, (Cube ptr [rax]).centre
	movss xmm12, real4 ptr [rdx + sizeof real4]
	vbroadcastss ymm12, xmm12
	vaddps ymm5, ymm5, ymm12
	
	movss xmm12, real4 ptr [rdx + sizeof real4 * 2]
	vbroadcastss ymm12, xmm12
	vaddps ymm6, ymm6, ymm12
	
	vmovups ymmword ptr [rbp - sizeof ymmword * 1], ymm4;;;x
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymm5;;;y
	vmovups ymmword ptr [rbp - sizeof ymmword * 3], ymm6;;;z

	movss xmm6, real4 ptr [camRotationX]
	movss xmm7, real4 ptr [camRotationY]
	
	RotateVertices rbp, rotated_points_loc, 0
	RotateVertices rbp, rotated_points_loc, 1
	RotateVertices rbp, rotated_points_loc, 2
	RotateVertices rbp, rotated_points_loc, 3
	
	RotateVertices rbp, rotated_points_loc, 4
	RotateVertices rbp, rotated_points_loc, 5
	RotateVertices rbp, rotated_points_loc, 6
	RotateVertices rbp, rotated_points_loc, 7
	
	movss xmm0, real4 ptr [cameraInputX]
	
	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
	movups xmm13, (Cube ptr [rax]).centre
	
	insertps xmm0, real4 ptr [cameraInputY], INSERT_0_TO_1
	insertps xmm0, real4 ptr [cameraInputZ], INSERT_0_TO_2
	addps xmm13, xmm0
	
	movups xmm0, xmmword ptr [XAxis]
	movss xmm1, real4 ptr [camRotationX]
	call QuatAngleAxis
	movups xmm12, xmm0
	
	movups xmm0, xmmword ptr [worldUp]
	movss xmm1, real4 ptr [camRotationY]
	call QuatAngleAxis
	movups xmm1, xmm12
	call QuatMult
	
	movups xmm1, xmm13
	call QuatMultVec
	
	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
	movups (Cube ptr [rax]).centre, xmm0
	
	vmovups ymm4, ymmword ptr [rotated_points_loc - sizeof ymmword * 1]
	vmovups ymm5, ymmword ptr [rotated_points_loc - sizeof ymmword * 2]
	vmovups ymm6, ymmword ptr [rotated_points_loc - sizeof ymmword * 3]
	
	vmovups (Cube ptr [rax]).xVert, ymm4
	vmovups (Cube ptr [rax]).yVert, ymm5
	vmovups (Cube ptr [rax]).zVert, ymm6

	movzx eax, word ptr [charbufferSize]
	cvtsi2ss xmm0, eax
	movzx eax, word ptr [charbufferSize + sizeof word]
	cvtsi2ss xmm1, eax
	vbroadcastss ymm2, xmm0
	vbroadcastss ymm3, xmm1

	vpxor ymm7, ymm7, ymm7
	vcmpps ymm7, ymm6, ymm7, GREATER_VEC_CMP; z more than zero ==> not visible to player

	vmovups ymm0, ymmword ptr [negOneVec]
	vpand ymm0, ymm0, ymm7
	vmulps ymm0, ymm0, ymmword ptr [twoVec]
	vaddps ymm0, ymm0, ymmword ptr [oneVec]

	vmovups ymmword ptr [rbp - sizeof ymmword * 7], ymm4
	vmovups ymmword ptr [rbp - sizeof ymmword * 8], ymm5

	;;vpxor ymm8, ymm8, ymmword ptr [NanVec]
	;;vpand ymm4, ymm4, ymm8
	;;vpand ymm5, ymm5, ymm8
	;vpor ymm4, ymm4, ymm7
	;vpor ymm5, ymm5, ymm7

	vdivps ymm4, ymm4, ymm6
	vdivps ymm5, ymm5, ymm6

	vmulps ymm4, ymm4, ymm0
	vmulps ymm5, ymm5, ymm0

	vmovups ymmword ptr [rbp - sizeof ymmword * 10], ymm6

	vmulps ymm4, ymm4, ymm2
	vmulps ymm5, ymm5, ymm3

	vmulps ymm0, ymm2, ymmword ptr [halves]
	vmulps ymm1, ymm3, ymmword ptr [halves]

	vaddps ymm4, ymm4, ymm0;final x floating-point screen space vertices
	vaddps ymm5, ymm5, ymm1;final y floating-point screen space vertices
	
	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
	mov cx, (Cube ptr [rax]).color
	mov word ptr [rsp + 32], cx

	mov cl, (Cube ptr [rax]).bUseFlatShading
	mov byte ptr [rsp + 32 + 8], cl

	if draw_lines

	ymmwordLoc equ rbp - sizeof ymmword
	vertex2dLoc equ ymmwordLoc - sizeof ymmword

	xVertLoc equ rotated_points_loc - sizeof ymmword * 1
	yVertLoc equ rotated_points_loc - sizeof ymmword * 2

	vmovups ymmword ptr [xVertLoc], ymm4
	vmovups ymmword ptr [yVertLoc], ymm5

	InterleaveVertices xVertLoc
	InterleaveVertices yVertLoc

	movups xmm12, xmmword ptr [xVertLoc]
	movups xmm13, xmmword ptr [yVertLoc]
	
	vhsubps xmm14, xmm12, xmmword ptr [xVertLoc + sizeof xmmword]
	vhsubps xmm15, xmm13, xmmword ptr [yVertLoc + sizeof xmmword]
	
	vmovups ymmword ptr [ymmwordLoc], ymm4
	vhsubps xmm0, xmm4, xmmword ptr [ymmwordLoc + sizeof xmmword];floating point dif in x
	vmovups ymmword ptr [ymmwordLoc], ymm5
	vhsubps xmm1, xmm5, xmmword ptr [ymmwordLoc + sizeof xmmword];floating point dif in y

	last_real4_offset equ sizeof real4 * 7

	;;TODO: don't use vertex2dLoc; use xVertLoc & yVertLoc instead.
	vpslldq ymm3, ymm4, sizeof real4
	vmovups ymmword ptr [ymmwordLoc], ymm3
	vmovups ymmword ptr [vertex2dLoc], ymm4
	movss xmm11, real4 ptr [vertex2dLoc + sizeof real4 * 3]
	movss real4 ptr [ymmwordLoc], xmm11

	movss xmm11, real4 ptr [vertex2dLoc + sizeof real4 * 7]
	movss real4 ptr [ymmwordLoc + sizeof real4 * 4], xmm11
	vmovups ymm3, ymmword ptr [ymmwordLoc]

	vhsubps xmm3, xmm3, xmmword ptr [ymmwordLoc + sizeof xmmword];final second point dif in x


	vpslldq ymm6, ymm5, sizeof real4
	vmovups ymmword ptr [ymmwordLoc], ymm6
	vmovups ymmword ptr [vertex2dLoc], ymm5
	movss xmm11, real4 ptr [vertex2dLoc + sizeof real4 * 3]
	movss real4 ptr [ymmwordLoc], xmm11

	movss xmm11, real4 ptr [vertex2dLoc + sizeof real4 * 7]
	movss real4 ptr [ymmwordLoc + sizeof real4 * 4], xmm11
	vmovups ymm6, ymmword ptr [ymmwordLoc]

	vhsubps xmm6, xmm6, xmmword ptr [ymmwordLoc + sizeof xmmword];final second point dif in y

	cvtss2si ebx, xmm2
	

	LoadLinePts LoadFirstVerticalVertices, LoadVerticalVertices1, LoadFirstVerticalVertices, xmm0, xmm1, lh1, nr1, dontRender1
	LoadLinePts LoadVerticalVertices2, LoadVerticalVertices3, LoadVerticalVertices1, xmm0, xmm1, lh2, nr2, dontRender2
	
	LoadVerticalVerticesI xmm7, ymm4, ymm5, 4;final
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 5;initial
	LoadVerticalVertices2 xmm9, xmm0, xmm1;difference
	RenderLine lh4, nr4, dr4
	
	LoadVerticalVerticesI xmm7, ymm4, ymm5, 6;final
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 7;initial
	LoadVerticalVertices3 xmm9, xmm0, xmm1;difference
	RenderLine lh5, nr5, dr5
	
	LoadVerticalVertices3 xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadFirstVerticalVertices xmm8, xmm4, xmm5;final
	LoadFirstVerticalVertices xmm9, xmm3, xmm6;difference
	RenderLine lh6, nr6, dontRender6
	
	LoadVerticalVertices1 xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVertices2 xmm8, xmm4, xmm5;final
	LoadVerticalVertices1 xmm9, xmm3, xmm6;difference
	RenderLine lh7, nr7, dontRender7
	
	LoadVerticalVerticesI xmm7, ymm4, ymm5, 7;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 4;final
	LoadVerticalVertices2 xmm9, xmm3, xmm6;difference
	RenderLine lh8, nr8, dontRender8
	
	LoadVerticalVerticesI xmm7, ymm4, ymm5, 5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 6;final
	LoadVerticalVertices3 xmm9, xmm3, xmm6;difference
	RenderLine lh9, nr9, dontRender9
	
	LoadFirstVerticalVertices xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 4;final
	LoadFirstVerticalVertices xmm9, xmm14, xmm15;difference
	RenderLine lh10, nr10, dontRender10
	
	LoadVerticalVertices1 xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 5;final
	LoadVerticalVertices1 xmm9, xmm14, xmm15;difference
	RenderLine lh11, nr11, dontRender11
	
	LoadVerticalVertices2 xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 6;final
	LoadVerticalVertices2 xmm9, xmm14, xmm15;difference
	RenderLine lh12, nr12, dontRender12
	
	LoadVerticalVertices3 xmm7, xmm4, xmm5;initial
	cvttps2dq xmm7, xmm7
	LoadVerticalVerticesI xmm8, ymm4, ymm5, 7;final
	LoadVerticalVertices3 xmm9, xmm14, xmm15;difference
	RenderLine lh13, nr13, dontRender13

	endif

	vcvttps2dq ymm4, ymm4;final doubleword x vertices
	vcvttps2dq ymm5, ymm5;final doubleword y vertices


	vmovups ymmword ptr [rbp - sizeof ymmword], ymm2
	vmovups ymmword ptr [rbp - sizeof ymmword * 2], ymm4
	vmovups ymmword ptr [rbp - sizeof ymmword * 3], ymm5
	vmovups ymmword ptr [rbp - sizeof ymmword * 4], ymm0

	if draw_faces


	mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
	xor r12, r12
	mov r12b, (Cube ptr [rax]).bIsPlane
	xor r12, -1
	inc r12

	mov eax, FACE_INDEX_BUFFER_NUM_TRI
	and eax, r12d
	mov ecx, CUBE_INDEX_BUFFER_NUM_TRI
	mov r10d, r12d
	not r10d
	and ecx, r10d
	lea rbx, [rax + rcx]

renderFacesHead:
	RestoreRasterizationPoints ymm4, ymm5, rbp - sizeof ymmword * 2, rbp - sizeof ymmword * 3
	vmovaps ymm0, ymm4
	vmovaps ymm1, ymm5
	mov r8d, ebx
	call CheckClockwiseFace
	test al, 1
	jz noFaceRender
	RestoreRasterizationPoints ymm4, ymm5, rbp - sizeof ymmword * 2, rbp - sizeof ymmword * 3
	mov eax, ebx
	mov r10d, 3
	mul r10d
	LoadPointsAndRasterizeOuter xmm1, xmm8, xmm2, ymm1, ymm8, ymm2, r9, rcx, rdx, r9d, ecx, edx, r8, rbp - sizeof ymmword * 7, rbp - sizeof ymmword * 8, rbp - sizeof ymmword * 10, rbp - sizeof ymmword * 9, rbp - sizeof ymmword * 6, rax - 3, r12
noFaceRender:
	dec ebx
	test ebx, -1
	jnz renderFacesHead

	
	endif

	vmovups ymm2, ymmword ptr [rbp - sizeof ymmword]
	vmovups ymm4, ymmword ptr [rbp - sizeof ymmword * 2]
	vmovups ymm5, ymmword ptr [rbp - sizeof ymmword * 3]
	vmovups ymm0, ymmword ptr [rbp - sizeof ymmword * 4]

	;;;uses: ymm2, ymm4, ymm5, ymm0
	;;; | | | | |
	;;; | | | | |
	;;; \/\/\/\/\/
	if draw_vertices
	;still holds charBufferSize x
	vcvttps2dq ymm2, ymm2
	;for the longest time this was a floating point multiply of a double word vector ymm5 and a floating point vector of ymm2. didn't even notice because for some reason it worked the same as this! i think it's got to do with the values in ymm5 being so small that the entire integer fits in the integer part of ymm5.
	vpmulld ymm5, ymm5, ymm2
	;add sizeof word * 2 because we're dipping into a struct's data here
	movzx eax, word ptr [charBufferMaxVal + sizeof word * 2]
	movd xmm3, eax
	vpbroadcastd ymm3, xmm3
	vpcmpgtd ymm7, ymm4, ymm3
	vpxor ymm3, ymm3, ymm3
	vpcmpgtd ymm0, ymm3, ymm4
	vpor ymm7, ymm7, ymm0

	vpcmpgtd ymm0, ymm3, ymm5
	vpor ymm7, ymm7, ymm0
	movd xmm1, maxCharValue
	vpbroadcastd ymm1, xmm1
	vpcmpgtd ymm1, ymm5, ymm1
	vpor ymm7, ymm7, ymm1
	vpor ymm5, ymm5, ymm7
	vpor ymm4, ymm4, ymm7
	vpaddd ymm0, ymm4, ymm5;screen pos

	;;;vmovups ymm4, ymmword ptr [temp]
	;;;vmovups ymm5, ymmword ptr [temp2]
	;;;;x1, x1, x3, x3, x5, x5, x7, x7
	;;;vmovsldup ymm6, ymm4;even
	;;;;x2, x2, x4, x4, x6, x6, x8, x8
	;;;vmovshdup ymm7, ymm4;odd
	;;;vaddps ymm6, ymm6, ymm7

	vmovups ymmword ptr [rbp - sizeof ymmword], ymm0
	mov ecx, sizeof ymmword / sizeof dword
renderCharHead:
		mov eax, ecx
		mov edx, sizeof dword
		mul edx
		
		sub rbp, rax
		mov edx, dword ptr [rbp]
		add rbp, rax

		xor ebx, ebx
		cmp edx, 0
		cmovl edx, ebx
		mov rbx, qword ptr [charBuffer]
		movzx ebx, byte ptr [rbx]
		cmovl eax, ebx
		mov bl, '0'
		cmovge eax, ebx
		
		mov r8d, eax
		mov eax, edx
		mov r9d, sizeof CHAR_INFO
		mul r9d
		mov edx, eax
		mov eax, r8d

		add rdx, qword ptr [charBuffer];HEEEY FUTURE ME when you get a chance read through 3.9 - 4 of the architecture manual
		mov byte ptr [rdx], al
		;color
		mov rax, qword ptr [CUBE_DATA_PARAM_LOC]
		mov ax, word ptr (Cube ptr [rax]).color
		mov word ptr [rdx + sizeof word], ax
	loop renderCharHead
	
	endif
	
	mov rsp, rbp
	pop rbp
	PopNonVolatileXmms
	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx

	ret
RenderCube endp
endif