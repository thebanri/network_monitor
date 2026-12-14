#include "utils.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
int main(int argc, char *argv[]) {

  double snr_db = (argc > 1) ? atof(argv[1]) : 10.0;
  srand((unsigned)time(NULL));

  int fd = socket(AF_INET, SOCK_DGRAM, 0);

  struct sockaddr_in addr = {0};
  struct sockaddr_in sup_addr = {0};

  addr.sin_family = AF_INET;
  addr.sin_port = htons(5001);
  addr.sin_addr.s_addr = htonl(INADDR_ANY);

  sup_addr.sin_family = AF_INET;
  sup_addr.sin_port = htons(5002);

  if (inet_pton(AF_INET, "127.0.0.1", &sup_addr.sin_addr) <= 0) {
    perror("inet_pton");
    close(fd);
    return 1;
  }

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {

    perror("bind");
    close(fd);
    return 1;
  }

  printf("Mesaj bekleniyor...\n");

  double samples[512];

  while (1) {

    memset(&samples, 0, sizeof(samples));
    ssize_t rec = recvfrom(fd, samples, sizeof(samples), 0, NULL, NULL);

    if (rec < 0) {
      perror("recvfrom");
      close(fd);
      return 1;
    }

    printf("Gelen byte sayisi: %zd\n", rec);

    if (rec > 0) {
      size_t nsamples = (size_t)rec / sizeof(double);
      add_awgn(samples, nsamples, snr_db);
      ssize_t send = sendto(fd, samples, (size_t)rec, 0,
                            (struct sockaddr *)&sup_addr, sizeof(sup_addr));
      if (send < 0) {
        perror("sendto");
        close(fd);
        return 1;
      }
    }
  }

  close(fd);

  return 0;
}
