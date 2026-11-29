#include <stdio.h>
#include <stdint.h>


uint16_t internet_checksum(const uint8_t *data, size_t len){


  uint32_t sum = 0;
  
  for ( size_t i = 0; i < len; i+=2){

	if(len%2 == 0) sum += (data[i] << 8 | data[i+1]);
	else {
		if(len - 1 != i){
			sum += (data[i] << 8 | data[i+1]);
		}
		else{
			sum += (data[i] << 8 | 0x00);
		}
	}
  }

   while (sum >> 16) {sum = (sum >> 16) + (sum & 0xFFFF);}

   return ~sum;
	
}


int main() {

    uint8_t ip_hdr[20] = {
        0x45, 0x00, 0x00, 0x73, 0x00, 0x00, 0x40, 0x00,
        0x40, 0x11, 0x00, 0x00, 0xC0, 0xA8, 0x00, 0x01,
        0xC0, 0xA8, 0x00, 0xC7
    };

 uint16_t sum = internet_checksum(ip_hdr,20);


 uint16_t sonuc = (uint16_t)(~sum);
 printf("checksum: 0x%04x\n", sum);
 printf("checksum: 0x%04x\n", sonuc);


 ip_hdr[10] = sum >> 8;
 ip_hdr[11] = sum & 0xFF;

 uint16_t sum2 = internet_checksum(ip_hdr,20);

 
 uint16_t sonuc2 = (uint16_t)(~sum2);
 printf("checksum2: 0x%04x\n", sum2);
 printf("checksum2: 0x%04x\n", sonuc2);

 uint8_t tek[3] = {0x01, 0x02, 0x03}; 

 uint16_t sum3 = internet_checksum(tek,3);

 
 uint16_t sonuc3 = (uint16_t)(~sum3);
 printf("checksum3: 0x%04x\n", sum3);
 printf("checksum3: 0x%04x\n", sonuc3);

  
}
