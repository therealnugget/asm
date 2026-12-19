ifndef highestInc
.data
highestInc equ 1
;maximum unsigned doubleword value AS a float
u32_max_f real4 4294967295.0

.code
;single defines vector
SingleDefVec macro vecName, value
	vecName real4 value, value, value, value, value, value, value, value
endm
;single defines xmm vector
SingleDefVecX macro vecName, value
	vecName real4 value, value, value, value
endm

PushXmm macro xmmReg
	sub rsp, sizeof xmmword
	movups xmmword ptr [rsp], xmmReg
endm

PushNonVolatileXmms macro
	PushXmm xmm6
	PushXmm xmm7
	PushXmm xmm8
	PushXmm xmm9
	PushXmm xmm10
	PushXmm xmm11
	PushXmm xmm12
	PushXmm xmm13
	PushXmm xmm14
	PushXmm xmm15
endm

PopXmm macro xmmReg
	movups xmmReg, xmmword ptr [rsp]
	add rsp, sizeof xmmword
endm

PopNonVolatileXmms macro
	PopXmm xmm15
	PopXmm xmm14
	PopXmm xmm13
	PopXmm xmm12
	PopXmm xmm11
	PopXmm xmm10
	PopXmm xmm9
	PopXmm xmm8
	PopXmm xmm7
	PopXmm xmm6
endm
endif