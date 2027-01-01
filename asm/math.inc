ifndef mathInc
mathInc equ 1
.data
LARGE_DELTA_TIME real4 0.1
.code
;xmm0: v0, xmm1: v1, xmm2: t
;returns lerped vector in xmm0
VecLerp proc
	vsubps xmm4, xmm1, xmm0
	mulps xmm4, xmm2
	addps xmm0, xmm4
	ret
VecLerp endp

;xmm0: v0, xmm1: v1, xmm2: t
;t is multiplied by deltatime.
;only lerps in range 0-1
;returns lerped vector in xmm0
VecLerpByDT proc
	PushXmm xmm6
	PushXmm xmm7
	PushXmm xmm8
	sub rsp, 20h

	movups xmm6, xmm0
	movups xmm7, xmm1
	movss xmm8, xmm2
	call DeltaTime
	movss xmm2, xmm8
	mulss xmm2, xmm0
	minss xmm2, real4 ptr [one]
	vbroadcastss xmm2, xmm2
	movups xmm0, xmm6
	movups xmm1, xmm7
	call VecLerp

	add rsp, 20h
	PopXmm xmm8
	PopXmm xmm7
	PopXmm xmm6
	ret
VecLerpByDT endp
endif