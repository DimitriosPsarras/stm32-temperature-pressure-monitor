	AREA |.data|, DATA, READWRITE
lucas_result			 ; INSERT WORD SIZED DATA TO MEM
	DCD 0	
	
	AREA |.text|, CODE, READONLY
	EXPORT lucas   ; MAKE .s FILE VISIBLE TO COMPILER

lucas PROC 
	PUSH {R4, LR}
	
	;R0=N FROM MAIN
	
	BL lucas_recursive
	
	LDR R4, =lucas_result    ; GET ADDRESS TO STORE HASH IN MEMORY
	STR R0, [R4]              ; STORE R0 IN ADDRESS IN MEM OF R4
	POP {R4, PC}
	ENDP
	
	
	
lucas_recursive PROC
	PUSH {R4, R5, LR}
	
	CMP R0, #0
	BEQ zero
	
	CMP R0, #1
	BEQ one
	
	; FROM NOW R0 IS A "COMMUNICATION CHANEL"
	
	MOV R4, R0           ; R4 = SAVE INITIAL n 
	
	SUB R0, R4, #1       ; R0 = n - 1
	BL lucas_recursive 
	
	MOV R5, R0           ; STORE L(n-1)  R5 = R0 = L(n-1) = RETURN OF lucas_recursive (R4-1)
	
	SUB R0, R4, #2       ; R0 = n - 2
	BL lucas_recursive   ; R0 = L(n-2)
	
	ADD R0, R0, R5       ; R0 = L(n-1) + L(n-2)
	B lucas_exit
	
	
zero
		MOV R0, #2
		B lucas_exit
	
	
one
		MOV R0, #1
		B lucas_exit
		
		
lucas_exit
		POP {R4, R5, PC}
		ENDP		
	END