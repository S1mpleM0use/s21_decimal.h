#ifndef S21_HELPERS_H
#define S21_HELPERS_H

#include "s21_decimal.h"

typedef struct {
  unsigned int bits[6];
} s21_big_decimal;

int s21_get_bit(s21_decimal value, int n);
void s21_set_bit(s21_decimal* value, int n, int bit);
int s21_get_sign(s21_decimal value);
void s21_set_sign(s21_decimal* value, int sign);
int s21_get_scale(s21_decimal value);
void s21_set_scale(s21_decimal* value, int scale);
void s21_zero(s21_decimal* value);
int s21_is_zero(s21_decimal value);

void s21_big_zero(s21_big_decimal* b);
int s21_big_get_bit(s21_big_decimal b, int n);
void s21_big_set_bit(s21_big_decimal* b, int n, int bit);
int s21_big_get_sign(s21_big_decimal b);
void s21_big_set_sign(s21_big_decimal* b, int sign);
int s21_big_get_scale(s21_big_decimal b);
void s21_big_set_scale(s21_big_decimal* b, int scale);
int s21_big_is_zero(s21_big_decimal b);

s21_big_decimal s21_decimal_to_big(s21_decimal d);
int s21_big_to_decimal(s21_big_decimal b, s21_decimal* result);

s21_big_decimal s21_big_add(s21_big_decimal a, s21_big_decimal b);
s21_big_decimal s21_big_sub(s21_big_decimal a, s21_big_decimal b);
s21_big_decimal s21_big_mul10(s21_big_decimal a);
s21_big_decimal s21_big_div10(s21_big_decimal a, int* remainder);
int s21_big_cmp_mantissa(s21_big_decimal a, s21_big_decimal b);
s21_big_decimal s21_big_mul(s21_big_decimal a, s21_big_decimal b);

void s21_align_scales(s21_big_decimal* a, s21_big_decimal* b);

int s21_bank_round(s21_big_decimal* b);

#endif /* S21_HELPERS_H */