#include <stdio.h>
#include <stdint.h>


uint32_t crc32(const uint8_t *data, size_t len){

  uint32_t crc = 0xFFFFFFFF;
  
  for (size_t i = 0; i < len; i++){

	crc ^= data[i];

	for (int j = 0; j < 8; j++){
	
	  	if(crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
	  	else crc = (crc >> 1);
	
	  }
  }
 
  return ~crc;

}

int main() {

uint8_t d1[4] = {0x11, 0x22, 0x33, 0x44};
uint8_t d2[4] = {0x33, 0x44, 0x11, 0x22};

uint32_t res = crc32((const uint8_t *)"123456789",9);

uint32_t res_d1 = crc32(d1,4);
uint32_t res_d2 = crc32(d2,4);

printf("crc: 0x%08X\n",res);
printf("d1: 0x%08X\n",res_d1);
printf("d2: 0x%08X\n",res_d2);
  
}
