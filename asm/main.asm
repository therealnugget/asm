include highestInc.inc
include memory.inc
include quaternions.inc
include input.inc
include renderer.inc
include random.inc
include transformations.inc
include cars.inc
include track.inc
include player.inc
include physics.inc
include math.inc
extern GetStdHandle: proc
extern GetProcessHeap: proc
extern WriteConsoleA: proc
extern ReadConsoleA: proc
extern ExitProcess: proc
extern HeapAlloc: proc
extern HeapFree: proc
extern Sleep: proc
extern WriteConsoleOutputA: proc
extern WriteConsoleOutputCharacterA: proc
extern SetConsoleWindowInfo: proc
extern SetConsoleScreenBufferSize: proc
extern DebugBreak: proc
extern GetLastError: proc
extern GetLargestConsoleWindowSize: proc
extern GetConsoleScreenBufferInfo: proc
extern SetConsoleDisplayMode: proc
extern GetConsoleWindow: proc
extern ShowWindow: proc
extern QueryPerformanceCounter: proc
extern QueryPerformanceFrequency: proc
.data
CONSOLE_FULLSCREEN_MODE equ 1
CONSOLE_WINDOWED_MODE equ 2
INVALID_HANDLE_VALUE equ -1
TRUE equ 1
FALSE equ 0
HEAP_GENERATE_EXCEPTIONS equ 4
STD_OUTPUT_HANDLE equ -11
small_rect_size equ sizeof SMALL_RECT
BITS_IN_BYTE equ 8
SW_MAXIMIZE equ 3
NUM_BITS_IN_WORD equ sizeof word * BITS_IN_BYTE
NUM_BITS_IN_DWORD equ sizeof dword * BITS_IN_BYTE
NUM_BITS_IN_QWORD equ sizeof qword * BITS_IN_BYTE
;;i know this is the same as above but i'm just being anal (lol).
NUM_BITS_IN_REAL4 equ sizeof real4 * BITS_IN_BYTE
TIMER_QUADPART_MULTIPLICAND equ 1000000
FRAME_WAIT_TIME equ 1

COORD struct
	X dw 0
	Y dw 0
COORD ends
SMALL_RECT struct
	Left dw ?
	Top dw ?
	Right dw ?
	Bottom dw ?
SMALL_RECT ends
Char union
	;;wide char
	UnicodeChar dw ?
	;;char
	AsciiChar db ?
Char ends
CHAR_INFO struct
	charUnion Char {0}
	Attributes dw ?
CHAR_INFO ends
CONSOLE_SCREEN_BUFFER_INFO struct
	dwSize COORD {?, ?}
	dwCursorPosition COORD {?, ?}
	wAttributes dw ?
	srWindow SMALL_RECT {?}
	dwMaximumWindowSize COORD {?, ?}
CONSOLE_SCREEN_BUFFER_INFO ends
CONSOLE_SCREEN_BUFFER_INFOEX struct
	cbSize dd ?
	dwSize COORD {?}
	dwCursorPosition COORD {?}
	wAttributes dw ?
	srWindow SMALL_RECT {?}
	dwMaximumWindowSize COORD {?}
	wPopupAttributes dw ?
	bFullScreenSupported db ?
	ColorTable dd ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?
CONSOLE_SCREEN_BUFFER_INFOEX ends
DUMMYSTRUCTNAME_LARGE_INTEGER_ struct
	LowPart dd ?
	HighPart dd ?
DUMMYSTRUCTNAME_LARGE_INTEGER_ ends
LARGE_INTEGER union
	dummyStruct DUMMYSTRUCTNAME_LARGE_INTEGER_ {?, ?}
	u DUMMYSTRUCTNAME_LARGE_INTEGER_ {?, ?}
	QuadPart dq ?
LARGE_INTEGER ends

Cube struct
	xVert real4 0.5,  0.5,  0.5,  0.5, -0.5, -0.5, -0.5, -0.5
	yVert real4 0.5,  0.5, -0.5, -0.5,  0.5,  0.5, -0.5, -0.5
	zVert real4 0.5, -0.5, -0.5,  0.5,  0.5, -0.5, -0.5,  0.5

	;;this is the center point of the cube. it will move and rotate with the cube as the cube moves and rotates, so that it can be subtracted from the vertices to find the vertices at the origin.
	centre real4 0.0, 0.0, 0.0, 0.0

	;the position of the cube which doesn't affect how the cube will be rendered until the end of frame right before the render update.
	framePosAdd real4 0.0, 0.0, 0.0, 0.0

	rotationX real4 0.0
	rotationY real4 0.0

	color dw FOREGROUND_RED OR FOREGROUND_INTENSITY

	bUseFlatShading db TRUE

	bIsPlane db FALSE
Cube ends

Sphere struct
	align 16
	scaleVector real4 1.0, 2.0, 1.0, 1.0
	
	positionX real4 0.0
	positionY real4 0.0
	positionZ real4 -1.5

	radiusSqr real4 800.0

	color dw FOREGROUND_INTENSITY

	;the lower this is, the higher the resolution of the sphere. 2 would be half resolution, 3 a third, and so on.
	resolution db 3
Sphere ends

align 16
defaultCube Cube {}
;;need to align 16 here so that the first data block of the sphere struct, the "shearVector" is aligned to 16 bytes, as well as the struct itself.
align 16
defaultSphere Sphere {}
charBuffer dq ?
stdOutHandle dq ?
heapHandle dq ?
;the origin of the screen (i.e. the coordinates of the upper-leftmost cell in the buffer) is stored in the first two words of charBufferMaxVal.
charBufferMaxVal SMALL_RECT {0, 0, ?, ?}
charBufferLen dd ?
maxCharValue dd ?
camRotationX real4 0.0
camRotationY real4 0.0
plrRotationX real4 0.0
plrRotationY real4 0.0
SingleDefVec cubeScaleVec, 1.0
SingleDefVec cameraInputX, 0.0
SingleDefVec cameraInputY, 0.0
SingleDefVec cameraInputZ, 0.0
SingleDefVec playerInputX, 0.0
SingleDefVec playerInputY, 0.0
SingleDefVec playerInputZ, 0.0
initSpeed real4 10.0
sprintSpeedAdd real4 25.0
moveSpeed real4 50.0
timerQuadpartSecondDivisor real4 1000000.0
frequency LARGE_INTEGER {{?, ?}}
pTime LARGE_INTEGER {{?, ?}}
cTime LARGE_INTEGER {{?, ?}}
pTimeWait LARGE_INTEGER {{?, ?}}
cTimeWait LARGE_INTEGER {{?, ?}}
align 16
XAxis real4 1.0, 0.0, 0.0, 0.0
YAxis real4 0.0, 1.0, 0.0, 0.0
ZAxis real4 0.0, 0.0, 1.0, 0.0
worldUp real4 0.0, 1.0, 0.0, 0.0
worldForward real4 0.0, 0.0, 1.0, 0.0
charBufferSize COORD {?, ?}
cumulativeDeltaTime real4 0.0
frameCounter real4 0.0
frameWaitTimeF real4 0.005
;main body is always cube 0, that way we can get the position easily.
mainCarModel dq 0
numModels dq 0
modelsCapacity dq 0
allModels dq 0
bIsFirstFrame db -1
initRotationX db 25
camRotationSpeed real4 2.5
align 16
carInitRotation real4 0.35, 0.0, 0.0, 0.0
carBodyScale real4 1.0, 0.4, 2.0, 1.0
carBodyPosition real4 0.0, -0.8, -4.0, 0.0
wheelRelPosition real4 -0.5, 0.0, -0.6, 0.0
				 real4 -0.5, 0.0,  0.6, 0.0
				 real4  0.5, 0.0, -0.6, 0.0
				 real4  0.5, 0.0,  0.6, 0.0
wheelScale real4 0.35, 0.35, 0.35, 0.35
.code

;takes input from posKey and negKey, subtracts (stack push/poop), stores it in xmm0, multiplies by moveSpeed then broadcasts to ymmReg
ConvInputToVec macro posKey, negKey
	mov ecx, posKey
	call GetKey
	mov ebx, eax
	push rbx
	mov ecx, negKey
	call GetKey
	pop rbx
	sub ebx, eax
	push rbx
	sub rsp, 20h
	call DeltaTime
	add rsp, 20h
	pop rbx
	cvtsi2ss xmm1, ebx
	mulss xmm1, moveSpeed
	mulss xmm1, xmm0
	vbroadcastss ymm1, xmm1
endm

;uses xmm0. mov scalar to scalar with memory
MovS2SMem macro memDst, memSrc
	movss xmm0, memSrc
	movss memDst, xmm0
endm

;uses ymm0. mov vector to vector with memory
MovV2VMem macro memDst, memSrc
	movups xmm0, memSrc
	movups memDst, xmm0
endm

;takes input from posKey and negKey, stores it in rotation.
ConvInputToScalar macro posKey, negKey, rotation
	mov ecx, posKey
	sub rsp, 20h
	call GetKey
	shl al, 1
	mov ebx, eax
	mov ecx, negKey
	call GetKey
	shl al, 1
	sub bl, al
	movsx ebx, bl
	call DeltaTime
	add rsp, 20h
	cvtsi2ss xmm1, ebx
	mulss xmm0, xmm1
	mulss xmm0, real4 ptr [camRotationSpeed]
	movss real4 ptr [rotation], xmm0
endm

;dst: destination register, val: value to shift in, shf: imm8 value to shift by
ShiftIntoReg macro dst, val, shf
	or dst, val
	shl dst, shf
endm

;returns delta time in xmm0
DeltaTime proc
	lea rcx, cTime
	sub rsp, 20h
	call QueryPerformanceCounter
	add rsp, 20h
	mov rax, qword ptr [cTime]
	sub rax, qword ptr [pTime]
	mov rdx, TIMER_QUADPART_MULTIPLICAND
	mul rdx
	cvtsi2ss xmm0, rax
	cvtsi2ss xmm1, qword ptr [frequency]
	divss xmm0, xmm1
	movss xmm1, timerQuadpartSecondDivisor
	divss xmm0, xmm1
	ret
DeltaTime endp

;returns delta time in xmm0
DeltaTimeWait proc
	lea rcx, cTimeWait
	sub rsp, 20h
	call QueryPerformanceCounter
	add rsp, 20h
	mov rax, qword ptr [cTimeWait]
	sub rax, qword ptr [pTimeWait]
	mov rdx, TIMER_QUADPART_MULTIPLICAND
	mul rdx
	cvtsi2ss xmm0, rax
	cvtsi2ss xmm1, qword ptr [frequency]
	divss xmm0, xmm1
	movss xmm1, timerQuadpartSecondDivisor
	divss xmm0, xmm1
	ret
DeltaTimeWait endp

main proc

	push rbx
	push rbp
	mov rbp, rsp

	;the sizeof xmmword is to calculate the cube's position rotation for the x axis, so that when that of the y is calculated, the x can be loaded back in before the quaternions are multiplied.
	sub rsp, 32 + 24

	movups xmm0, xmmword ptr [LightDirection]
	Vec3NormalizeMacro xmm0, xmm1, xmm2
	movups xmmword ptr [LightDirection], xmm0
	
	call GetProcessHeap
	mov heapHandle, rax

	mov rcx, STD_OUTPUT_HANDLE; set up first argument for GetStdHandle
	call GetStdHandle; get the handle to the console
	mov stdOutHandle, rax; store the handle in stdOutHandle
	
	cmp rax, INVALID_HANDLE_VALUE
	jne noStdHandleError
	call DebugBreak
noStdHandleError:

	call GetConsoleWindow
	mov rcx, rax
	mov rdx, SW_MAXIMIZE
	call ShowWindow

	sub rsp, sizeof CONSOLE_SCREEN_BUFFER_INFO
	mov rcx, stdOutHandle
	mov rdx, rsp
	call GetConsoleScreenBufferInfo

	mov eax, COORD ptr [rsp + sizeof CONSOLE_SCREEN_BUFFER_INFO - sizeof COORD]
	add rsp, sizeof CONSOLE_SCREEN_BUFFER_INFO
	mov charBufferSize, eax

	xor eax, eax
	mov ax, charBufferSize.X

	mov cx, charBufferSize.Y
	mul cx
	mov charBufferLen, eax
	mov ebx, eax
	dec eax
	mov maxCharValue, eax

	mov eax, ebx
	mov ecx, sizeof CHAR_INFO
	mul ecx
	mov ecx, eax
	call MemAlloc
	mov charBuffer, rax

	mov eax, ebx
	mov ecx, sizeof real4
	mul ecx
	mov ecx, eax
	call MemAlloc
	mov qword ptr [zBuffer], rax

	mov ax, charBufferSize.X
	dec ax
	mov charBufferMaxVal.Right, ax
	mov ax, charBufferSize.Y
	dec ax
	mov charBufferMaxVal.Bottom, ax

	mov rcx, stdOutHandle
	mov edx, charBufferSize
	call SetConsoleScreenBufferSize

	cmp rax, 0
	jnz noErrorConsoleBufferSize
	call DebugBreak
noErrorConsoleBufferSize:

	mov rcx, stdOutHandle
	mov rdx, TRUE
	lea r8, charBufferMaxVal
	call SetConsoleWindowInfo

	cmp rax, 0
	jnz noConsoleWindowInfoError
	call DebugBreak
	
noConsoleWindowInfoError:

	mov rcx, KEYCODE_MAX
	call MemAlloc
	mov qword ptr [pressedKeys], rax
	mov ecx, KEYCODE_MAX
clearPastKeyLoop:
		mov rdx, qword ptr [pressedKeys]
		mov byte ptr [rdx + rcx * sizeof byte - sizeof byte], 0
	loop clearPastKeyLoop

	lea rcx, frequency
	call QueryPerformanceFrequency
	lea rcx, pTime
	call QueryPerformanceCounter

	call SeedRandom

	NUM_WHEELS equ 4
	mov ecx, NUM_WHEELS
addWheelPosition:
		mov rax, rcx
		mov r8, sizeof xmmword
		mul r8
		lea rdx, wheelRelPosition
		movups xmm0, xmmword ptr [rdx + rax - sizeof xmmword]
		addps xmm0, xmmword ptr [carBodyPosition]
		movups xmmword ptr [rdx + rax - sizeof xmmword], xmm0
	loop addWheelPosition

	mov rcx, 1
	lea rdx, carBodyScale
	mov r8, NUM_WHEELS
	lea r9, wheelScale
	sub rsp, 16
	lea rax, carBodyPosition
	mov qword ptr [rsp + 32], rax
	lea rax, wheelRelPosition
	mov qword ptr [rsp + 32 + 8], rax
	mov qword ptr [rsp + 32 + 16], 1

	call MakeModel
	add rsp, 16
	mov qword ptr [mainCarModel], rax

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_LEFT
	call MakeTrack

	mov rcx, TRACK_TURN_LEFT
	call MakeTrack

	mov rcx, TRACK_VEER_LEFT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_TURN_LEFT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_LEFT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_TURN_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	mov rcx, TRACK_VEER_RIGHT
	call MakeTrack

	mov rcx, TRACK_STRAIGHT
	call MakeTrack

	movups xmm0, xmmword ptr [carInitRotation]
	call RotateCameraDown

mainLoopHead:

		mov ecx, KEYCODE_CONTROL
		call GetKey
		mov bl, al
		mov ecx, KEYCODE_Q
		call GetKeyDown
		and al, bl
		test al, 1
		jnz afterMainLoop

		mov rbx, qword ptr [zBuffer]
		mov rax, qword ptr [charBuffer]
		mov ecx, dword ptr [maxCharValue]
		mov dl, " "

	charAssignHead:
		mov byte ptr [rax + rcx * sizeof CHAR_INFO - sizeof CHAR_INFO], dl
		mov word ptr [rax + rcx * sizeof CHAR_INFO - sizeof CHAR_INFO + sizeof word], BACKGROUND_INTENSITY
		or word ptr [rax + rcx * sizeof CHAR_INFO - sizeof CHAR_INFO + sizeof word], BACKGROUND_BLUE
		or word ptr [rax + rcx * sizeof CHAR_INFO - sizeof CHAR_INFO + sizeof word], BACKGROUND_GREEN
		mov dword ptr [rbx + rcx * sizeof real4 - sizeof real4], FLT_MIN_I
		loop charAssignHead

		mov ecx, KEYCODE_LSHIFT
		call GetKey
		cvtsi2ss xmm0, eax
		mulss xmm0, real4 ptr [sprintSpeedAdd]
		addss xmm0, real4 ptr [initSpeed]
		movss real4 ptr [moveSpeed], xmm0

		ConvInputToVec KEYCODE_RIGHT, KEYCODE_LEFT
		vmovups ymmword ptr [cameraInputX], ymm1

		ConvInputToVec KEYCODE_Q, KEYCODE_E
		vmovups ymmword ptr [cameraInputY], ymm1

		ConvInputToVec KEYCODE_UP, KEYCODE_DOWN
		vmovups ymmword ptr [cameraInputZ], ymm1

		;ConvInputToScalar KEYCODE_LEFT, KEYCODE_RIGHT, camRotationY
		;ConvInputToScalar KEYCODE_DOWN, KEYCODE_UP, camRotationX

		;handles input and camera stuff, therefore called before EarlyUpdate.
		call PlayerEarlyUpdate

		call EarlyUpdate

		movss xmm0, real4 ptr [camRotationX]
		insertps xmm0, real4 ptr [camRotationY], INSERT_0_TO_1
		call RotateGlobalVectors
		
		call PlayerUpdate

		call PhysicsUpdate

		call RenderModels

		mov rcx, stdOutHandle
		mov rdx, qword ptr [charBuffer]
		mov r8d, COORD ptr [charBufferSize]
		mov r9d, COORD ptr [charBufferMaxVal]
		;this looks weird because we're indexing from rsp. i just tried to interperet this mentally having written it months and months ago and was completely brain-fucked. may as well be coding in brain-fuck. we're adding 32 because remember it's stack so we're not reading backwards towards rsp + 24, we're reading forwards to rsp + 32 + 8, and likewise we're reading forwards from rsp + 32 + 8 to rsp + 32 + 16.
		mov rax, SMALL_RECT ptr [charBufferMaxVal]
		mov SMALL_RECT ptr [rsp + 32 + 8], rax
		lea rax, [rsp + 32 + 8]
		mov qword ptr [rsp + 32], rax
		call WriteConsoleOutputA
	
		mov ecx, KEYCODE_MAX
	pastKeyLoop:
		mov ebx, ecx
		call GetKey
		mov ecx, ebx
		mov rdx, qword ptr [pressedKeys]
		mov byte ptr [rdx + rcx * sizeof byte - sizeof byte], al

		loop pastKeyLoop

		call DeltaTime
		movss xmm1, real4 ptr [cumulativeDeltaTime]
		addss xmm1, xmm0
		movss real4 ptr [cumulativeDeltaTime], xmm1
		movss xmm0, real4 ptr [frameCounter]
		addss xmm0, real4 ptr [one]
		movss real4 ptr [frameCounter], xmm0

		lea rcx, pTime
		call QueryPerformanceCounter

		lea rcx, pTimeWait
		call QueryPerformanceCounter

		;mov ecx, FRAME_WAIT_TIME
		;call Sleep
	waitTimeHead:
		call DeltaTimeWait
		comiss xmm0, real4 ptr [frameWaitTimeF]
		jae mainLoopHead
		jmp waitTimeHead
		
	jmp mainLoopHead
afterMainLoop:
	movss xmm0, cumulativeDeltaTime
	divss xmm0, real4 ptr [frameCounter]
	movss xmm1, real4 ptr [one]
	divss xmm1, xmm0
	mov rcx, charBuffer
	call MemFree
	mov rsp, rbp
	pop rbp;just good convention to pop base ptr and restore stack ptr
	pop rbx
	mov rcx, rax; pass non-error arg to ExitProcess(int)
	sub rsp, 8
	call ExitProcess
	ret
main endp

end