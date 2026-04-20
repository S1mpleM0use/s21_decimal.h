#include "s21_helpers.h"

int s21_truncate(s21_decimal value, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);
  int scale = s21_get_scale(value);
  int sign = s21_get_sign(value);

  s21_big_decimal b = s21_decimal_to_big(value);
  s21_big_set_sign(&b, 0);

  while (scale > 0) {
    int rem = 0;
    b = s21_big_div10(b, &rem);
    scale--;
  }
  s21_big_set_scale(&b, 0);
  s21_big_set_sign(&b, sign);

  return s21_big_to_decimal(b, result);
}

int s21_floor(s21_decimal value, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);

  int scale = s21_get_scale(value);
  int sign = s21_get_sign(value);

  if (scale == 0) {
    *result = value;
    return 0;
  }

  s21_decimal truncated;
  if (s21_truncate(value, &truncated) != 0) return 1;

  if (sign) {
    s21_big_decimal b = s21_decimal_to_big(value);
    s21_big_set_sign(&b, 0);
    int has_frac = 0;
    s21_big_decimal tmp = b;
    int sc = scale;
    while (sc > 0) {
      int rem = 0;
      tmp = s21_big_div10(tmp, &rem);
      if (rem != 0) {
        has_frac = 1;
        break;
      }
      sc--;
    }
    if (has_frac) {
      s21_decimal one;
      s21_from_int_to_decimal(1, &one);
      s21_decimal abs_trunc = truncated;
      s21_set_sign(&abs_trunc, 0);
      s21_decimal sub_result;
      s21_add(abs_trunc, one, &sub_result);
      s21_set_sign(&sub_result, 1);
      *result = sub_result;
      return 0;
    }
  }

  s21_set_sign(&truncated, sign);
  *result = truncated;
  return 0;
}

int s21_round(s21_decimal value, s21_decimal* result) {
  if (!result) return 1;
  s21_zero(result);

  int scale = s21_get_scale(value);
  int sign = s21_get_sign(value);

  if (scale == 0) {
    *result = value;
    return 0;
  }

  s21_big_decimal b = s21_decimal_to_big(value);
  s21_big_set_sign(&b, 0);

  s21_big_decimal tmp = b;
  int sc = scale;
  while (sc > 1) {
    int rem2 = 0;
    tmp = s21_big_div10(tmp, &rem2);
    sc--;
  }
  int first_frac = 0;
  tmp = s21_big_div10(tmp, &first_frac);

  s21_decimal truncated;
  if (s21_truncate(value, &truncated) != 0) return 1;
  s21_set_sign(&truncated, 0);

  int round_up = 0;
  if (first_frac > 5) {
    round_up = 1;
  } else if (first_frac == 5) {
    s21_big_decimal check = b;
    int check_sc = scale;
    while (check_sc > 1) {
      int r = 0;
      check = s21_big_div10(check, &r);
      check_sc--;
    }
    int r5 = 0;
    s21_big_div10(check, &r5);
    if ((truncated.bits[0] & 1) == 1) {
      round_up = 1;
    }
  }

  if (round_up) {
    s21_decimal one;
    s21_from_int_to_decimal(1, &one);
    s21_decimal added;
    s21_add(truncated, one, &added);
    s21_set_sign(&added, sign);
    *result = added;
  } else {
    s21_set_sign(&truncated, sign);
    *result = truncated;
  }
  return 0;
}

int s21_negate(s21_decimal value, s21_decimal* result) {
  if (!result) return 1;
  *result = value;
  int sign = s21_get_sign(value);
  s21_set_sign(result, !sign);
  return 0;
}