ifndef trackInc
include player.inc
.data
trackInc equ 1
TRACK_STRAIGHT equ 0
TRACK_COLOR equ FOREGROUND_NEUTRAL or FOREGROUND_INTENSITY

align 16
trackScale real4 1.5, 0.4, 3.5, 1.0
trackRotations real4 0.0
trackYOffset real4 -0.4
currentTrackPosition real4 0.0, 0.0, 0.0, 0.0

.code
;rcx: type of track to spawn (qword)
;returns ptr to allocated track model in rax. cannot be called before player is created as it bases it's position on plr position.
MakeTrack proc
	push rbx
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword + 38h

	call ExactPlayerPos
	movups xmm6, xmm0
	mov rcx, 1
	lea rdx, trackScale
	xor r8, r8
	xor r9, r9

	movups real4 ptr [rbp - sizeof xmmword], xmm0
	lea rax, [rbp - sizeof xmmword]
	mov qword ptr [rsp + 32], rax
	mov qword ptr [rsp + 32 + 8], 0
	mov qword ptr [rsp + 32 + 16], 0
	call MakeModel
	mov rbx, rax

	mov rax, (model ptr [rax]).cubes
	mov (Cube ptr [rax]).bIsPlane, TRUE
	mov (Cube ptr [rax]).color, TRACK_COLOR
	xorpd xmm1, xmm1
	insertps xmm1, real4 ptr [trackYOffset], INSERT_0_TO_1
	addps xmm6, xmm1
	movups xmm0, xmm6
	mov rdx, rax
	call SetFinalCubePosition
	mov rax, rbx

	mov rsp, rbp
	pop rbp
	pop rbx
	ret
MakeTrack endp

endif