	AREA |.data|, DATA, READWRITE
store_mod			 ; INSERT WORD SIZED DATA TO MEM
	DCD 0	
		
	AREA |.text|, CODE, READONLY
	EXPORT clearance_level   ; MAKE .s FILE VISIBLE TO COMPILER
clearance_level PROC
	
	PUSH {R4, R5, R6, LR}
	
	MOV R1, R0      ; R1 --> COPY OF HASH	
	MOV R2, #0      ; TEMP RESULT OF AND
	MOV R3, #0      ; COUNTER 1s
	MOV R4, #0      ; QUOTIENT 
	MOV R5, #0	    ; MODULO 
	MOV R6, #6      
	
	
ones_loop
		AND R2, R1, #1
		CMP R2, #0
		BEQ next_bit   ; IF LAST DIGIT = 0	
		
		; FOUND 1
		ADD R3, R3, #1   ; COUNTER++
		B next_bit 
		
		
next_bit
		LSR R1, R1, #1
		CMP R1, #0        ; IF R1=0 --> ALL ZEROS
		BNE ones_loop
		
	
mod
		UDIV R4, R3, R6     ; R4 = R3/R6  
		MLS R5, R4, R6, R3  ; R5 = R3 - R4*R6    !!!!!
		
		LDR R6, =store_mod  ; GET ADDRESS TO STORE HASH IN MEMORY
		STR R5, [R6]        ; STORE R5 IN ADDRESS IN MEM OF R6
		
		MOV R0, R5
		
		POP {R4, R5, R6, PC}
		ENDP 
		END
	
	
	