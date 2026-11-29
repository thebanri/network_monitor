#include <stdio.h>
#include <stdint.h>

struct test{

	uint8_t a ;
	uint8_t b ;
	
};




int main() {

  struct test pkt = { .a = 0xA5 , .b = 0xA1};

  

  for(int i=7; i >= 0; i--) {
  	printf("%d . bit:  %d\n", i , (pkt.a >> i) & 1 ) ;
  }
  uint8_t fark = pkt.a ^ pkt.b; 
  int count = 0;
	
  for(int i=7; i >= 0; i--){
	 
     int val = (fark >> i) & 1;
     if (val == 1) count ++;
  }

  printf("%d tane fark vardır", count);

  
}
