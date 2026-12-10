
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

  struct sockaddr_in addr = {0};

  addr.sin_family = AF_INET;
  addr.sin_port = htons(5001);

  if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) < 0) {

    perror("inet_pton");
    return 1;
  }

  char msg[1024];

  while (1) {
    printf("Mesaj giriniz: \n");

    if (fgets(msg, sizeof(msg), stdin) == NULL) {
      fprintf(stderr, "Mesaj okunmadi.\n");
      close(fd);
      return 1;
    }

    msg[strcspn(msg, "\n")] = '\0';

    ssize_t n = sendto(

        fd, msg,
        strlen(msg), // sizeof yapmıyoruz çünkü her seferinde 1024 döner eğer
                     // strlen yaparsak sadece mesajın boyutu döner
        0, (struct sockaddr *)&addr, sizeof(addr)

    );

    if (n < 0) {
      perror("sendto");
      close(fd);
      return 1;
    }

    printf("%zd byte gönderildi. \n", n);
  }

  close(fd);

  return 0;
}
