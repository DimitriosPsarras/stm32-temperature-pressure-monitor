#include <stdio.h>

int access_hash(char *pin);
int xor(char *pin);
int clearance_level(int hash);
int lucas(int level);

int main()
{
	char pin[]="d8K5";
	
	int hash=0;
	hash = access_hash(pin);
	printf("HASH:\t%d\n",hash); 
	
	int xor_result=0;
	xor_result = xor(pin);
	printf("XOR:\t%d\n",xor_result);
	
	int level=0;
	level = clearance_level(hash);
	printf("CLEARANCE LEVEL:\t%d\n",level);
	
	int final_code=0;
	final_code = lucas(level);
	printf("FINAL CODE:\t%d\n",final_code);
	
	return 0;	
}
