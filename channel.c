#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void) {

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

  uint8_t buf[2048];

  while (1) {

    memset(&buf, 0, sizeof(buf));
    ssize_t rec = recvfrom(fd, buf, sizeof(buf) - 1, 0, NULL, NULL);

    if (rec < 0) {
      perror("recvfrom");
      close(fd);
      return 1;
    }

    buf[rec] = '\0';

    printf("Gelen byte sayisi: %zd\n", rec);
    printf("Gelen mesaj: %s\n", buf);

    if (rec > 0) {
      ssize_t send = sendto(fd, buf, (size_t)rec, 0,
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
