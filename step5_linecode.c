#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>

void byte_to_bits(const uint8_t *bytes, size_t nbytes, uint8_t *bits) {

  size_t idx = 0;
  for (size_t i = 0; i < nbytes; i++) {
    for (int j = 7; 0 <= j; j--) {
      bits[idx] = (bytes[i] >> j) & 1;
      idx++;
    }
  }
}

void bits_to_bytes(const uint8_t *bits, size_t nbytes, uint8_t *bytes) {

  size_t idx = 0;
  for (size_t i = 0; i < nbytes; i++) {
    uint8_t val = 0;
    for (int j = 0; j < 8; j++) {
      val = (val << 1) | bits[idx++];
    }
    bytes[i] = val;
  }
}

void encode_nrzl(const uint8_t *bits, size_t nbits, double *samples) {

  double s;

  for (size_t i = 0; i < nbits; i++) {
    if (bits[i] == 1) {
      s = 1;
    } else {
      s = -1;
    }
    samples[2 * i] = s;
    samples[2 * i + 1] = s;
  }
};

void decode_nrzl(double *samples, size_t size_s, uint8_t *bits) {

  uint8_t val;

  for (size_t i = 0; i < size_s; i += 2) {
    if (samples[i] + samples[i + 1] >= 0.0) {
      val = 1;
    } else {
      val = 0;
    }
    bits[i / 2] = val;
  }
}

void encode_nrzi(const uint8_t *bits, size_t nbits, double *samples) {

  double s = -1;

  for (size_t i = 0; i < nbits; i++) {
    if (bits[i] == 1) {
      s = -s;
    }

    samples[2 * i] = s;
    samples[2 * i + 1] = s;
  }
};

void decode_nrzi(double *samples, size_t size_s, uint8_t *bits) {

  uint8_t val;
  double prev = -1;

  for (size_t i = 0; i < size_s; i += 2) {

    double cur = (samples[i] + samples[i + 1]) >= 0.0 ? 1.0 : -1.0;
    if (cur == prev) {
      val = 0;
    } else {
      val = 1;
      prev = cur;
    }
    bits[i / 2] = val;
  }
}

void encode_manch(const uint8_t *bits, size_t nbits, double *samples) {

  double s;

  for (size_t i = 0; i < nbits; i++) {
    if (bits[i] == 1) {
      s = -1;
    } else {
      s = 1;
    }
    samples[2 * i] = s;
    samples[2 * i + 1] = -s;
  }
};

void decode_manch(double *samples, size_t size_s, uint8_t *bits) {

  uint8_t val;

  for (size_t i = 0; i < size_s; i += 2) {
    if (samples[i] - samples[i + 1] < 0.0) {
      val = 1;
    } else {
      val = 0;
    }
    bits[i / 2] = val;
  }
}

// static void goster(const char *ad, const double *s, const uint8_t *o) {
//   printf("%-10s ornek: ", ad);
//   for (int i = 0; i < 16; i++)
//     printf("%+.0f ", s[i]);
//   printf("-> bit: ");
//   for (int i = 0; i < 8; i++)
//     printf("%u", o[i]);
//   printf("\n");
// }

int main(void) {
  // uint8_t bits[8] = {1, 0, 1, 1, 0, 0, 1, 0}, out[8];
  double s[64];

  // encode_nrzl(bits, 8, s);
  // decode_nrzl(s, 16, out);
  // goster("NRZ-L", s, out);
  // encode_nrzi(bits, 8, s);
  // decode_nrzi(s, 16, out);
  // goster("NRZI", s, out);
  // encode_manch(bits, 8, s);
  // decode_manch(s, 16, out);
  // goster("Manchester", s, out);

  uint8_t bits[32];
  const char *msg = "Arel";
  byte_to_bits((const uint8_t *)msg, 4, bits);
  encode_manch(bits, 32, s);
  uint8_t out_bytes[257];
  uint8_t out_bits[257];
  decode_manch(s, 64, out_bits);
  bits_to_bytes(out_bits, 4, out_bytes);
  out_bytes[4] = '\0';
  printf("%s\n", out_bytes);
  return 0;
}
