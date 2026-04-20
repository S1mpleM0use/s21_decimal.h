#include "s21_helpers.h"

static int s21_compare(s21_decimal a, s21_decimal b) {
  int sign_a = s21_get_sign(a);
  int sign_b = s21_get_sign(b);

  int zero_a = s21_is_zero(a);
  int zero_b = s21_is_zero(b);

  if (zero_a && zero_b) return 0;
  if (zero_a) return sign_b ? 1 : -1;
  if (zero_b) return sign_a ? -1 : 1;

  if (sign_a != sign_b) return sign_a ? -1 : 1;

  s21_big_decimal ba = s21_decimal_to_big(a);
  s21_big_decimal bb = s21_decimal_to_big(b);
  s21_align_scales(&ba, &bb);

  int cmp = s21_big_cmp_mantissa(ba, bb);
  if (sign_a) cmp = -cmp;
  return cmp;
}

int s21_is_less(s21_decimal a, s21_decimal b) { return s21_compare(a, b) < 0; }

int s21_is_less_or_equal(s21_decimal a, s21_decimal b) {
  return s21_compare(a, b) <= 0;
}

int s21_is_greater(s21_decimal a, s21_decimal b) {
  return s21_compare(a, b) > 0;
}

int s21_is_greater_or_equal(s21_decimal a, s21_decimal b) {
  return s21_compare(a, b) >= 0;
}

int s21_is_equal(s21_decimal a, s21_decimal b) {
  return s21_compare(a, b) == 0;
}

int s21_is_not_equal(s21_decimal a, s21_decimal b) {
  return s21_compare(a, b) != 0;
}