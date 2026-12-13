	AREA |.rodata|, DATA, READONLY
lookup_table
	DCB 2, 3, 5, 7, 11, 13, 17, 19, 23, 29
	ALIGN 				 ; FILL WIRH ZEROS EMPTY SPACE

	AREA |.data|, DATA, READWRITE
hash_in_memory			 ; INSERT WORD SIZED DATA TO MEM
	DCD 0	
		
	AREA |.text|, CODE, READONLY
	EXPORT access_hash   ; MAKE .s FILE VISIBLE TO COMPILER
access_hash PROC 
	PUSH {R4,R5,R6,R7,LR}
	
	MOV R1, R0       ; LOAD ADDRESS
	MOV R2, #0       ; CURRENT CHAR 
	MOV R3, #0       ; INITIALIZE HASH
	MOV R4, #0		 ; INITIALIZE INDEX LOOK UP TABLE 
	MOV R5, #0  	 ; ADDRESS LOOK UP TABLE
	MOV R7, #2
	
Loop
		LDRB R2, [R1]        ; BYTE FROM ADDRESS, CHAR = BYTE
		
		CMP R2,#0            ; CHECK NULL      
		BEQ done
		
		ADD R3, R3, #1       ; COMPUTES LENGTH ONLINE
		
		B check_digit
		
check_digit
		CMP R2,#'0'        
		BLT next_char        ; R2 < 0 GO TO NEXT CHAR
		
		CMP R2,#'9'
		BGT check_upper      ; R2 > 9
		
		; FOUND DIGIT
		SUB R4, R2, #'0'      ; R4 = INDEX = R2(ASCII) - 48
		LDR R5, =lookup_table ; FIRST ELEMENT ADDRESS OF TABLE
		LDRB R6, [R5, R4]	  ; LOAD 1 BYTE FROM R5[R4] = R5[INDEX]
		ADD R3,R3,R6
		
		B next_char          ; JOB DONE
		
check_upper            
		CMP R2,#'A'
		BLT next_char        ; R2 < A   
		
		CMP R2,#'Z'
		BGT check_lower      ; R2 > Z
		
		; FOUND UPPER CASE
		MLA R3,R2,R7,R3	 ; R3 = (R2*R7) + R3 
		
		B next_char
		
check_lower
		CMP R2,#'a'
		BLT next_char		; R2 < a
		
		CMP R2,#'z'			; R2 > z
		BGT next_char
		
		; FOUND LOWER CASE
		AND R2, R2, #0xDF  ; BITWISE AND LOWER TO UPPER (1 -> 0 3o MSB)
		ADD R3, R3, R2
		
		B next_char
		
next_char
		ADD R1,R1,#1       ; GO TO NEXT ADDRESS
		B Loop			   ; EPOMENI EPANALIPSI
		
done
		LDR R5, =hash_in_memory   ; GET ADDRESS TO STORE HASH IN MEMORY
		STR R3,[R5]			; STORE R3 IN ADDRESS IN MEM OF R5
		
		MOV R0, R3			; REURNS HASH TO MAIN
		
		POP {R4,R5,R6,R7,PC}
		ENDP
		END 
		
		

