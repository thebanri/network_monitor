#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdint.h>

struct __attribute__((packed)) data_frame {
  uint8_t seq;
  uint8_t len;
  uint8_t payload[16];
  uint32_t crc;
};

uint32_t crc32(const uint8_t *data, size_t len);

void byte_to_bits(const uint8_t *bytes, size_t nbytes, uint8_t *bits);

void bits_to_bytes(const uint8_t *bits, size_t nbytes, uint8_t *bytes);

void encode_nrzl(const uint8_t *bits, size_t nbits, double *samples);

void decode_nrzl(double *samples, size_t size_s, uint8_t *bits);

void encode_nrzi(const uint8_t *bits, size_t nbits, double *samples);

void decode_nrzi(double *samples, size_t size_s, uint8_t *bits);

void encode_manch(const uint8_t *bits, size_t nbits, double *samples);

void decode_manch(double *samples, size_t size_s, uint8_t *bits);

double gauss_random(void);

void add_awgn(double *samples, size_t nsamples, double snr_db);

void kodla(int kod, const uint8_t *bits, size_t nbits, double *samples);

void coz(int kod, double *samples, size_t size_s, uint8_t *bits);

uint16_t internet_checksum(const uint8_t *data, size_t len);

#endif
