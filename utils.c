#include "utils.h"
#include <math.h>
#define PI 3.14159265358979323846
#include <stdlib.h>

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

uint32_t crc32(const uint8_t *data, size_t len) {

  uint32_t crc = 0xFFFFFFFF;

  for (size_t i = 0; i < len; i++) {

    crc ^= data[i];

    for (int j = 0; j < 8; j++) {

      if (crc & 1)
        crc = (crc >> 1) ^ 0xEDB88320;
      else
        crc = (crc >> 1);
    }
  }

  return ~crc;
}

void kodla(int kod, const uint8_t *bits, size_t nbits, double *samples) {
  if (kod == 0) {
    encode_nrzl(bits, nbits, samples);
  } else if (kod == 1) {
    encode_nrzi(bits, nbits, samples);
  } else if (kod == 2) {
    encode_manch(bits, nbits, samples);
  }
}

void coz(int kod, double *samples, size_t size_s, uint8_t *bits) {
  if (kod == 0) {
    decode_nrzl(samples, size_s, bits);
  } else if (kod == 1) {
    decode_nrzi(samples, size_s, bits);
  } else if (kod == 2) {
    decode_manch(samples, size_s, bits);
  }
}

// RFC 1071, step2_check.c'den taşındı
uint16_t internet_checksum(const uint8_t *data, size_t len){


  uint32_t sum = 0;
  
  for ( size_t i = 0; i < len; i+=2){

	if(len%2 == 0) sum += (data[i] << 8 | data[i+1]);
	else {
		if(len - 1 != i){
			sum += (data[i] << 8 | data[i+1]);
		}
		else{
			sum += (data[i] << 8 | 0x00);
		}
	}
  }

   while (sum >> 16) {sum = (sum >> 16) + (sum & 0xFFFF);}

   return ~sum;
	
}
