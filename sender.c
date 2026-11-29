
#include <stdio.h>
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

    // 2. Hedef adresi hazırla
    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(5002);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    // 3. Gönderilecek mesaj
    const char *msg = "Merhaba Arel!";

    // 4. Mesajı gönder
    ssize_t n = sendto(
        fd,
        msg,
        strlen(msg),
        0,
        (struct sockaddr *)&addr,
        sizeof(addr)
    );

    if (n < 0) {
        perror("sendto");
        close(fd);
        return 1;
    }

    printf("%zd byte gonderildi.\n", n);

    // 5. Socket kapat
    close(fd);

    return 0;
}
