
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void) {

  int fd = socket(AF_INET, SOCK_DGRAM, 0);

  if (fd < 0) {
    perror("socket");
    return 1;
  }

  struct sockaddr_in addr = {
      0}; // memtest(&addr, 0, sizeof(addr)) hali bu memset byteları sıfırlar
  struct sockaddr_in client_addr = {
      0}; // karşının ipsini görmek için farklı bir struct açarız

  addr.sin_family = AF_INET;
  addr.sin_port = htons(5002);
  addr.sin_addr.s_addr =
      htonl(INADDR_ANY); // LOOPBACK sadece localhostdaki bağlantılara
                         // erişebiliyor 127.0.0.1 deki yani

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  printf("Mesaj bekleniyor...\n");

  char client_ip[INET_ADDRSTRLEN];

  char buf[1024];

  while (1) {

    socklen_t client_len = sizeof(client_addr);

    ssize_t n = recvfrom(

        fd, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&client_addr,
        &client_len);

    if (n < 0) {
      perror("recvfrom");
      close(fd);
      return 1;
    }

    buf[n] = '\0';

    inet_ntop(

        AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip)

    );

    printf("Gelen mesaj: %s\n", buf);
    printf("Gelen byte sayisi: %zd\n", n);
    printf("Mesaj göndericinin IP'si: %s:%d\n", client_ip,
           ntohs(client_addr.sin_port));
  }

  close(fd);

  return 0;
}
