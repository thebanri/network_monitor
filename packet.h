#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>
#include <stdio.h>

struct __attribute__((packed)) eth_hdr {

  uint8_t dst_mac[6];
  uint8_t src_mac[6];

  uint16_t ethertype;
};

struct __attribute__((packed)) ipv4_hdr {

  uint8_t ver_ihl;
  uint8_t tos;
  uint16_t total_len;
  uint16_t id;
  uint16_t flags_frag;
  uint8_t ttl;
  uint8_t protocol;
  uint16_t checksum;
  uint32_t src_ip;
  uint32_t dst_ip;
};

struct __attribute__((packed)) udp_hdr {
  uint16_t src_port, dst_port, length, checksum;
};

#endif
