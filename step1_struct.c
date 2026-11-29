#include <stdio.h>
#include <stdint.h>

struct __attribute__((packed)) MiniBaslikPacked{

	uint8_t tip;
	uint16_t uzunluk;
	uint32_t sira_no;
	
};


struct __attribute__(()) MiniBaslik{

	uint8_t tip;
	uint16_t uzunluk;
	uint32_t sira_no;

		
};

int main() {

	//size_t n = sizeof(struct MiniBaslik);
	size_t p = sizeof(struct MiniBaslikPacked);

	struct	MiniBaslikPacked pkt = { .tip = 1, .uzunluk = 0xAABB, .sira_no =  0x11223344 };

	uint8_t *ptr = (uint8_t *)&pkt;
	
	for (size_t i=0; i < p; i++){
		printf("%02X ", ptr[i]);
	}
	 
	printf("%d\n", pkt.tip );
	printf("%d\n", pkt.uzunluk);
	printf("%d\n", pkt.sira_no);
  
    
}
