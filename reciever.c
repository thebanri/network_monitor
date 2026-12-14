#include "utils.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

int main(int argc, char *argv[]) {

  int kod = (argc > 1) ? atoi(argv[1]) : 0; // 0 NRZ-L, 1 NRZI, 2 Manchester

  int fd = socket(AF_INET, SOCK_DGRAM, 0);

  if (fd < 0) {
    perror("socket");
    return 1;
  }

  struct sockaddr_in addr = {
      0}; // memtest(&addr, 0, sizeof(addr)) hali bu memset byteları sıfırlar

  addr.sin_family = AF_INET;
  addr.sin_port = htons(5002);
  addr.sin_addr.s_addr =
      htonl(INADDR_ANY); // LOOPBACK sadece localhostdaki bağlantılara
                         // erişebiliyor 127.0.0.1 deki yani
  struct sockaddr_in client_addr = {
      0}; // karşının ipsini görmek için farklı bir struct açarız
  struct sockaddr_in ack_addr = {0};
  ack_addr.sin_family = AF_INET;
  ack_addr.sin_port = htons(5003);
  inet_pton(AF_INET, "127.0.0.1", &ack_addr.sin_addr);

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  printf("Mesaj bekleniyor...\n");

  char client_ip[INET_ADDRSTRLEN];

  uint8_t wait = 0;
  while (1) {

    double samples[512];
    uint8_t bits[256];
    struct data_frame f;

    socklen_t client_len = sizeof(client_addr);

    ssize_t n = recvfrom(

        fd, samples, sizeof(samples), 0, (struct sockaddr *)&client_addr,
        &client_len);

    if (n < 0) {
      perror("recvfrom");
      close(fd);
      return 1;
    }
    size_t nsamples = (size_t)n / sizeof(double);
    coz(kod, samples, nsamples, bits);
    bits_to_bytes(bits, sizeof(f), (uint8_t *)&f);

    inet_ntop(

        AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip)

    );

    uint32_t crc = crc32((uint8_t *)&f, sizeof(f) - sizeof(f.crc));

    if (crc == f.crc) {
      ssize_t send = sendto(fd, &f.seq, sizeof(f.seq), 0,
                            (struct sockaddr *)&ack_addr, sizeof(ack_addr));
      if (send < 0) {
        perror("sendto");
        close(fd);
        return 1;
      }
      if (f.seq == wait) {
        printf("SAGLAM [seq=%u]: %.*s\n", f.seq, f.len, f.payload);
        wait = 1 - wait;
      } else {
        printf("KOPYA -> Atlandı\n");
      }
    } else {
      printf("BOZUK PAKET -> Düşürüldü\n");
    }

    printf("Gelen byte sayisi: %zd\n", n);
    printf("Mesaj göndericinin IP'si: %s:%d\n", client_ip,
           ntohs(client_addr.sin_port));
  }

  close(fd);

  return 0;
}
