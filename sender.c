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

  struct sockaddr_in addr = {0};

  addr.sin_family = AF_INET;
  addr.sin_port = htons(5001);

  struct sockaddr_in ack_addr = {0};
  ack_addr.sin_family = AF_INET;
  ack_addr.sin_port = htons(5003);
  ack_addr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) < 0) {

    perror("inet_pton");
    return 1;
  }

  if (bind(fd, (struct sockaddr *)&ack_addr, sizeof(ack_addr)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  struct timeval tv = {.tv_sec = 0, .tv_usec = 200000}; // 200 ms
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

  const char *mesajlar[3] = {"Merhaba", "Nasilsin", "Gorusuruz"};
  uint8_t seq = 0;
  for (int m = 0; m < 3; m++) {

    int gonderim = 0;

    int bozuk = 0;
    for (int p = 0; p < 5; p++) {

      struct data_frame f = {0};
      f.seq = seq;
      snprintf((char *)f.payload, sizeof(f.payload), "%s-%d", mesajlar[m], p);
      f.len = (uint8_t)strlen((char *)f.payload);
      f.crc = crc32((uint8_t *)&f, sizeof(f) - sizeof(f.crc));

      uint8_t bits[sizeof(f) * 8];       // 22 * 8 = 176 bit
      double samples[sizeof(f) * 8 * 2]; // her bit 2 sayı = 352
      byte_to_bits((uint8_t *)&f, sizeof(f), bits);
      kodla(kod, bits, (size_t)(sizeof(f) * 8), samples);

      for (int d = 0; d < 10; d++) {

        ssize_t n = sendto(

            fd, samples, sizeof(samples), 0, (struct sockaddr *)&addr,
            sizeof(addr));

        if (n < 0) {
          perror("sendto");
          return 1;
        }
        gonderim++;
        uint8_t ack;
        ssize_t rec = recvfrom(fd, &ack, 1, 0, NULL, NULL);
        if (rec == 1 && ack == f.seq) {
          printf("ACK Geldi\n");
          seq = 1 - seq;
          break;
        } else {
          printf("Tekrar yollanıyor...\n");
          bozuk++;
        }
      }
    }
    double fer = (double)bozuk / gonderim;
    printf("%s mesajı için FER oranı: %.6f\n", mesajlar[m], fer);
  }

  //   for (int p = 0; p < 10; p++) {
  //
  //     uint8_t seq = p % 2;
  //     struct data_frame f = {0};
  //     f.seq = seq;
  //     snprintf((char *)f.payload, sizeof(f.payload), "Paket-%d", p);
  //     f.len = (uint8_t)strlen((char *)f.payload);
  //     f.crc = crc32((uint8_t *)&f, sizeof(f) - sizeof(f.crc));
  //
  //     uint8_t bits[sizeof(f) * 8];       // 22 * 8 = 176 bit
  //     double samples[sizeof(f) * 8 * 2]; // her bit 2 sayı = 352
  //     byte_to_bits((uint8_t *)&f, sizeof(f), bits);
  //     kodla(kod, bits, (size_t)(sizeof(f) * 8), samples);
  //
  //     while (1) {
  //
  //       ssize_t n = sendto(
  //
  //           fd, samples,
  //           sizeof(samples), // sizeof yapmıyoruz çünkü her seferinde 1024
  //           döner
  //                            // eğer strlen yaparsak sadece mesajın boyutu
  //                            döner
  //           0, (struct sockaddr *)&addr, sizeof(addr)
  //
  //       );
  //       if (n < 0) {
  //         perror("sendto");
  //         return 1;
  //       }
  //       uint8_t ack;
  //       ssize_t rec = recvfrom(fd, &ack, 1, 0, NULL, NULL);
  //       if (rec == 1 && ack == f.seq) {
  //         printf("ACK Geldi\n");
  //         break;
  //       } else {
  //         printf("Tekrar yollanıyor...\n");
  //       }
  //     }
  //   }
  close(fd);

  return 0;
}
