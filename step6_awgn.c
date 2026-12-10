#include <math.h>
#include <stdlib.h>
#include <time.h>
#define PI 3.14159265358979323846
#include <stdint.h>
#include <stdio.h>

double gauss_random(void) {
  double u1 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);
  double u2 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);

  double z = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2);
  return z;
}

void add_awgn(double *samples, size_t nsamples, double snr_db) {

  double snr_lin = pow(10.0, snr_db / 10.0);
  double sigma = 1.0 / sqrt(snr_lin);

  for (size_t i = 0; i < nsamples; i++) {

    samples[i] += sigma * gauss_random();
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
}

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

int main(void) {

  srand((unsigned)time(NULL));

  uint8_t bits[1000];
  double s[2000];
  double snr_db[3] = {10.0, 2.0, -2.0};
  uint8_t out_bits[1000];

  for (int i = 0; i < 1000; i++) {
    bits[i] = i % 2;
  }

  double hata = 0;
  for (int i = 0; i < 3; i++) {
    encode_nrzl(bits, 1000, s);
    add_awgn(s, 2000, snr_db[i]);
    decode_nrzl(s, 2000, out_bits);
    for (int i = 0; i < 1000; i++) {
      if (bits[i] != out_bits[i]) {
        hata++;
      }
    }
    printf("SNR=%5.1f dB | hata=%3f/1000 | BER=%.4f\n", snr_db[i], hata,
           hata / 1000.0);
  }
}
