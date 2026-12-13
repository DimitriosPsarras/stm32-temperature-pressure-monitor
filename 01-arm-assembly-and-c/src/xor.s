	AREA |.data|, DATA, READWRITE
checksum			 ; INSERT WORD SIZED DATA TO MEM
	DCD 0
		
	AREA |.text|, CODE, READONLY
	EXPORT xor   ; MAKE .s FILE VISIBLE TO COMPILER

xor PROC
	
	PUSH {R4,R5,LR}
	
	MOV R1, R0
	MOV R2, #0xAA
	MOV R3, #0    ; TEMP CHAR
	MOV R4, #0    ; STORE XOR OF TEMP CHAR WITH SALT
	MOV R5, #0	  ; STORE CHECKSUM
	
	
Loop
		LDRB R3,[R1]
		ADD R1,R1,#1
		
		CMP R3, #0
		BEQ pin_finished
		
		EOR R4,R3,R2
		
		EOR R5, R5, R4		; CHECKSUM XOR (XOR TEMP CHAR)
		
		B Loop	
		
pin_finished
		LDR R4, =checksum
		STR R5, [R4]
		
		MOV R0,R5
		
		POP {R4,R5,PC}
		ENDP 
		END	
		
		