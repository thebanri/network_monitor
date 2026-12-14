#include "packet.h"
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/if_ether.h>
#include <netpacket/packet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void) {
  int fd =
      socket(AF_PACKET, SOCK_RAW, htons(ETH_P_IP)); // geçen her IPv4 paketi
  if (fd < 0) {
    perror("socket");
    return 1;
  }

  struct sockaddr_ll ll = {0};
  ll.sll_family = AF_PACKET;
  ll.sll_protocol = htons(ETH_P_IP);
  ll.sll_ifindex = if_nametoindex("lo"); // 127.0.0.1 trafiği buradan geçer
  if (bind(fd, (struct sockaddr *)&ll, sizeof(ll)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  uint8_t buf[65536];
  while (1) {
    ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
    if (n < 0) {
      perror("recvfrom");
      return 1;
    }
    if (n < 42)
      continue; // 14 + 20 + 8, başlıklar bile sığmıyor

    struct ipv4_hdr *ip = (struct ipv4_hdr *)(buf + 14); // Ethernet'i atla
    if (ip->protocol != 17)
      continue;                            // 17 = UDP
    int ip_len = (ip->ver_ihl & 0x0F) * 4; // IP başlığının boyu
    struct udp_hdr *udp = (struct udp_hdr *)(buf + 14 + ip_len);

    // 4) kaynak port, hedef port ve n'i yazdır
    printf("%d -> %d , %zd", ntohs(udp->src_port), ntohs(udp->dst_port), n);
  }
}
