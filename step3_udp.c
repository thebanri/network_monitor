
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main(void)
{
    // 1. Socket oluştur
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (fd < 0) {
        perror("socket");
        return 1;
    }

    // 2. Adres hazırla
    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(5002);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    // 3. Portu sahiplen
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(fd);
        return 1;
    }

    printf("Receiver bekliyor...\n");

    // 4. Gelen paketi al
    char buf[1024];

    ssize_t n = recvfrom(
        fd,
        buf,
        sizeof(buf) - 1,
        0,
        NULL,
        NULL
    );

    if (n < 0) {
        perror("recvfrom");
        close(fd);
        return 1;
    }

    // 5. String sonlandır
    buf[n] = '\0';

    printf("Gelen mesaj: %s\n", buf);
    printf("Gelen byte sayisi: %zd\n", n);

    // 6. Socket kapat
    close(fd);

    return 0;
}
