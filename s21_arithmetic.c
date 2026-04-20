#include "s21_helpers.h"

static int s21_normalize(s21_big_decimal* b) {
  while (b->bits[3] != 0) {
    int scale = s21_big_get_scale(*b);
    if (scale == 0) {
      return s21_big_get_sign(*b) ? 2 : 1;
    }
    if (s21_bank_round(b)) {
      continue;
    }
  }
  while (s21_big_get_scale(*b) > 28) {
    s21_bank_round(b);
  }
  return 0;
}

int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);

  s21_big_decimal a = s21_decimal_to_big(value_1);
  s21_big_decimal b = s21_decimal_to_big(value_2);
  s21_align_scales(&a, &b);

  int sign_a = s21_big_get_sign(a);
  int sign_b = s21_big_get_sign(b);
  int scale = s21_big_get_scale(a);

  s21_big_decimal res;
  s21_big_zero(&res);
  s21_big_set_scale(&res, scale);

  if (sign_a == sign_b) {
    res = s21_big_add(a, b);
    s21_big_set_sign(&res, sign_a);
    s21_big_set_scale(&res, scale);
  } else {
    int cmp = s21_big_cmp_mantissa(a, b);
    if (cmp == 0) {
      return 0;
    } else if (cmp > 0) {
      res = s21_big_sub(a, b);
      s21_big_set_sign(&res, sign_a);
      s21_big_set_scale(&res, scale);
    } else {
      res = s21_big_sub(b, a);
      s21_big_set_sign(&res, sign_b);
      s21_big_set_scale(&res, scale);
    }
  }

  int err = s21_normalize(&res);
  if (err) return err;
  return s21_big_to_decimal(res, result);
}

int s21_sub(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (!result) return 1;
  s21_decimal neg2 = value_2;
  int sign = s21_get_sign(neg2);
  s21_set_sign(&neg2, !sign);
  return s21_add(value_1, neg2, result);
}

int s21_mul(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);

  s21_big_decimal a = s21_decimal_to_big(value_1);
  s21_big_decimal b = s21_decimal_to_big(value_2);

  int sign = s21_big_get_sign(a) ^ s21_big_get_sign(b);
  int scale = s21_big_get_scale(a) + s21_big_get_scale(b);

  s21_big_set_sign(&a, 0);
  s21_big_set_sign(&b, 0);

  s21_big_decimal res = s21_big_mul(a, b);
  s21_big_set_sign(&res, sign);
  s21_big_set_scale(&res, scale > 28 ? 28 : scale);

  if (scale > 28) {
    s21_big_set_scale(&res, scale);
    while (s21_big_get_scale(res) > 28) {
      s21_bank_round(&res);
    }
  }

  int err = s21_normalize(&res);
  if (err) return err;
  return s21_big_to_decimal(res, result);
}

int s21_div(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);

  if (s21_is_zero(value_2)) return 3;

  s21_big_decimal a = s21_decimal_to_big(value_1);
  s21_big_decimal b = s21_decimal_to_big(value_2);

  int sign = s21_big_get_sign(a) ^ s21_big_get_sign(b);
  int scale_a = s21_big_get_scale(a);
  int scale_b = s21_big_get_scale(b);

  s21_big_set_sign(&a, 0);
  s21_big_set_sign(&b, 0);

  s21_big_decimal dividend = a;
  int extra_scale = 0;

  while (extra_scale < 28) {
    dividend = s21_big_mul10(dividend);
    extra_scale++;
    if (dividend.bits[3] != 0) {
      extra_scale--;
      int rem_undo = 0;
      dividend = s21_big_div10(dividend, &rem_undo);
      break;
    }
  }

  s21_big_decimal quotient;
  s21_big_zero(&quotient);
  s21_big_decimal remainder_bd;
  s21_big_zero(&remainder_bd);

  for (int i = 127; i >= 0; i--) {
    unsigned long long carry2 = 0;
    for (int j = 0; j < 4; j++) {
      unsigned long long val =
          ((unsigned long long)remainder_bd.bits[j] << 1) | carry2;
      remainder_bd.bits[j] = (unsigned int)(val & 0xFFFFFFFF);
      carry2 = val >> 32;
    }
    int dbit = (i < 128) ? (int)((dividend.bits[i / 32] >> (i % 32)) & 1) : 0;
    remainder_bd.bits[0] |= (unsigned int)dbit;

    if (s21_big_cmp_mantissa(remainder_bd, b) >= 0) {
      remainder_bd = s21_big_sub(remainder_bd, b);
      if (i < 128) quotient.bits[i / 32] |= (1u << (i % 32));
    }
  }

  int final_scale = scale_a - scale_b + extra_scale;
  if (final_scale < 0) {
    while (final_scale < 0) {
      quotient = s21_big_mul10(quotient);
      final_scale++;
    }
  }

  s21_big_set_scale(&quotient, final_scale < 0 ? 0 : final_scale);
  s21_big_set_sign(&quotient, sign);

  int err = s21_normalize(&quotient);
  if (err) return err;
  return s21_big_to_decimal(quotient, result);
}