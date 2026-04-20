#include "s21_helpers.h"

int s21_from_int_to_decimal(int src, s21_decimal* dst) {
  if (!dst) return 1;
  s21_zero(dst);
  if (src < 0) {
    s21_set_sign(dst, 1);
    unsigned int val =
        (src == -2147483648) ? 2147483648u : (unsigned int)(-src);
    dst->bits[0] = (int)val;
  } else {
    dst->bits[0] = src;
  }
  return 0;
}

int s21_from_float_to_decimal(float src, s21_decimal* dst) {
  if (!dst) return 1;
  s21_zero(dst);

  if (isinf(src) || isnan(src)) return 1;

  float abs_src = fabsf(src);
  if (abs_src != 0.0f && abs_src < 1e-28f) return 1;
  if (abs_src > 79228162514264337593543950335.0f) return 1;

  int sign = (src < 0.0f) ? 1 : 0;

  int exp10 = 0;
  if (abs_src != 0.0f) {
    exp10 = (int)floorf(log10f(abs_src));
  }

  int scale = 6 - exp10;
  if (scale < 0) scale = 0;
  if (scale > 28) scale = 28;

  float scaled = abs_src * powf(10.0f, (float)scale);
  unsigned int mantissa = (unsigned int)(scaled + 0.5f);

  while (scale > 0 && mantissa % 10 == 0) {
    mantissa /= 10;
    scale--;
  }

  s21_zero(dst);
  dst->bits[0] = (int)mantissa;
  s21_set_scale(dst, scale);
  s21_set_sign(dst, sign);
  return 0;
}

int s21_from_decimal_to_int(s21_decimal src, int* dst) {
  if (!dst) return 1;

  s21_decimal truncated;
  if (s21_truncate(src, &truncated) != 0) return 1;

  if (truncated.bits[1] != 0 || truncated.bits[2] != 0) return 1;
  unsigned int val = (unsigned int)truncated.bits[0];
  int sign = s21_get_sign(truncated);

  if (sign) {
    if (val > 2147483648u) return 1;
    *dst = -(int)val;
  } else {
    if (val > 2147483647u) return 1;
    *dst = (int)val;
  }
  return 0;
}

int s21_from_decimal_to_float(s21_decimal src, float* dst) {
  if (!dst) return 1;
  int scale = s21_get_scale(src);
  int sign = s21_get_sign(src);

  double result = 0.0;
  double base = 1.0;
  result += (unsigned int)src.bits[0] * base;
  base *= 4294967296.0;
  result += (unsigned int)src.bits[1] * base;
  base *= 4294967296.0;
  result += (unsigned int)src.bits[2] * base;

  for (int i = 0; i < scale; i++) result /= 10.0;

  if (sign) result = -result;
  *dst = (float)result;
  return 0;
}