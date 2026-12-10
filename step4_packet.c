#include "packet.h"
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>

uint16_t internet_checksum(const uint8_t *data, size_t len) {

  uint32_t sum = 0;

  for (size_t i = 0; i < len; i += 2) {

    if (len % 2 == 0)
      sum += (data[i] << 8 | data[i + 1]);
    else {
      if (len - 1 != i) {
        sum += (data[i] << 8 | data[i + 1]);
      } else {
        sum += (data[i] << 8 | 0x00);
      }
    }
  }

  while (sum >> 16) {
    sum = (sum >> 16) + (sum & 0xFFFF);
  }

  return ~sum;
};

int main(void) {

  struct udp_hdr udp = {0};
  struct ipv4_hdr ip = {0};
  struct eth_hdr eth = {0};

  eth.ethertype = htons(0x0800);

  ip.ver_ihl = 0x45;
  ip.total_len = htons(
      20 + 8 +
      5); // ipv4 struct boyutu + udp struct boyutu + mesaj boyutu, ethernet
          // boyutu yani 14 ü almıyoruz çünkü o bir üst katmanda işimiz yok
  ip.ttl = 64;
  ip.protocol = 17; // udp mi tcp mi tcp olsaydı eğer 6 olurdu.
  ip.src_ip = htonl(INADDR_LOOPBACK);
  ip.dst_ip = htonl(INADDR_LOOPBACK);
  ip.checksum = 0;

  uint16_t cs = internet_checksum((uint8_t *)&ip, sizeof(ip));
  ip.checksum = htons(cs);

  printf("Chekcsum: %u\n", ntohs(ip.checksum));

  uint16_t verify = internet_checksum((uint8_t *)&ip, sizeof(ip));

  printf("Dogrulama: 0x%04X\n", verify);

  udp.src_port = htons(5001);
  udp.dst_port = htons(5002);
  udp.length = htons(8 + 5);
  udp.checksum = 0;
}
