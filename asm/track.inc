ifndef trackInc
include player.inc
.data
trackInc equ 1
TRACK_Z_LEN equ 4.0
TRACK_Y_LEN equ 0.3
TRACK_X_LEN equ 2.75
align 16
track_offsets real4  0.0, 0.0,  -TRACK_Z_LEN, 0.0
			  real4 -1.0, 0.0, -TRACK_X_LEN, 0.0
			  real4  1.0, 0.0, -TRACK_X_LEN, 0.0
			  real4  -0.925, 0.0, -TRACK_X_LEN, 0.0
			  real4  0.925, 0.0, -TRACK_X_LEN, 0.0

track_rotations real4 0.0, 0.78539816, -0.78539816, 1.57079633, -1.57079633
TRACK_STRAIGHT equ 0
TRACK_VEER_RIGHT equ 1
TRACK_VEER_LEFT equ 2
TRACK_TURN_RIGHT equ 3
TRACK_TURN_LEFT equ 4
TRACK_COLOR equ FOREGROUND_NEUTRAL or FOREGROUND_INTENSITY

align 16
;current track position RELATIVE to player
currentTrackPosition real4 0.0, 0.0, 0.0, 0.0
trackScale real4 TRACK_X_LEN, TRACK_Y_LEN, TRACK_Z_LEN, 1.0
trackCumYRot real4 0.0
trackRotations real4 0.0
trackYOffset real4 -0.4
firstTrackPeice db TRUE

.code
;rcx: type of track to spawn (qword)
;returns ptr to allocated track model in rax. cannot be called before player is created as it bases it's position on plr position.
MakeTrack proc
	PushXmm xmm6
	push rbx
	push r12
	push rbp
	mov rbp, rsp
	sub rsp, sizeof xmmword + 38h

	mov r12, rcx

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

	xorpd xmm1, xmm1
	insertps xmm1, real4 ptr [trackYOffset], INSERT_0_TO_1
	addps xmm6, xmm1
	movups xmm0, xmm6

	test firstTrackPeice, -1
	jnz noTrackPosAdd

	lea rcx, track_offsets
	mov rax, sizeof xmmword
	mul r12
	movups xmm0, xmmword ptr [rcx + rax]
	xorpd xmm2, xmm2
	movss xmm3, real4 ptr [trackCumYRot]
	call RotateVector2

	addps xmm6, xmm0
	movups xmm2, xmmword ptr [currentTrackPosition]
	addps xmm6, xmm2
	addps xmm2, xmm0
	movups xmmword ptr [currentTrackPosition], xmm2

	movups xmm0, xmm6

noTrackPosAdd:

	mov byte ptr [firstTrackPeice], FALSE

	mov rdx, (model ptr [rbx]).cubes
	mov (Cube ptr [rdx]).bIsPlane, TRUE
	mov (Cube ptr [rdx]).color, TRACK_COLOR
	call SetFinalCubePosition

	xorpd xmm0, xmm0
	lea rax, track_rotations
	movss xmm1, real4 ptr [rax + r12 * sizeof real4]

	addss xmm1, real4 ptr [trackCumYRot]
	movss real4 ptr [trackCumYRot], xmm1

	insertps xmm0, xmm1, INSERT_0_TO_1

	movups xmm1, xmm6
	mov r8, rbx
	call RotateModelAroundPoint

	mov rax, rbx

	mov rsp, rbp
	pop rbp
	pop r12
	pop rbx
	PopXmm xmm6
	ret
MakeTrack endp

endif