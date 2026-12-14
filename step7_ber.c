#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
int main(void) {

  srand((unsigned)time(NULL));
  FILE *csv = fopen("ber.csv", "w");
  printf("     SNR      |     NRZL     |       NRZI      |      MANCH     |\n");
  fprintf(csv, "SNR,NRZL,NRZI,MANCH\n");
  for (int snr = -2; snr <= 10; snr += 2) {
    double hatalar[3] = {0};
    for (int kod = 0; kod < 3; kod++) {
      double hata = 0;

      uint8_t bits[1000];
      uint8_t out[1000];
      double samples[2000];
      if (kod == 0) {

        for (int j = 0; j < 1000; j++) {
          for (int k = 0; k < 1000; k++) {
            bits[k] = rand() % 2;
          }
          encode_nrzl(bits, 1000, samples);
          add_awgn(samples, 2000, snr);
          decode_nrzl(samples, 2000, out);

          for (int i = 0; i < 1000; i++) {
            if (bits[i] != out[i]) {
              hata++;
            }
          }
        }
        hatalar[kod] = hata / 1000000.0;
      } else if (kod == 1) {
        for (int j = 0; j < 1000; j++) {
          for (int k = 0; k < 1000; k++) {
            bits[k] = rand() % 2;
          }
          encode_nrzi(bits, 1000, samples);
          add_awgn(samples, 2000, snr);
          decode_nrzi(samples, 2000, out);

          for (int i = 0; i < 1000; i++) {
            if (bits[i] != out[i]) {
              hata++;
            }
          }
        }
        hatalar[kod] = hata / 1000000.0;
      } else if (kod == 2) {
        for (int j = 0; j < 1000; j++) {
          for (int k = 0; k < 1000; k++) {
            bits[k] = rand() % 2;
          }
          encode_manch(bits, 1000, samples);
          add_awgn(samples, 2000, snr);
          decode_manch(samples, 2000, out);

          for (int i = 0; i < 1000; i++) {
            if (bits[i] != out[i]) {
              hata++;
            }
          }
        }
        hatalar[kod] = hata / 1000000.0;
      }
    }

    printf("     %d       |  %.6f  |  %.6f  |  %.6f  |\n", snr, hatalar[0],
           hatalar[1], hatalar[2]);
    fprintf(csv, "%d,%.6f,%.6f,%.6f\n", snr, hatalar[0], hatalar[1],
            hatalar[2]);
  }
  fclose(csv);
  return 0;
}
