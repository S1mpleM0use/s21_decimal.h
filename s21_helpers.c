#include "s21_helpers.h"

/* ========================== Decimal bit helpers ========================== */

int s21_get_sign(s21_decimal value) { return (value.bits[3] >> 31) & 1; }

void s21_set_sign(s21_decimal* value, int sign) {
  if (sign)
    value->bits[3] |= (1 << 31);
  else
    value->bits[3] &= ~(1 << 31);
}

int s21_get_scale(s21_decimal value) { return (value.bits[3] >> 16) & 0xFF; }

void s21_set_scale(s21_decimal* value, int scale) {
  value->bits[3] &= ~(0xFF << 16);
  value->bits[3] |= ((scale & 0xFF) << 16);
}

void s21_zero(s21_decimal* value) {
  value->bits[0] = 0;
  value->bits[1] = 0;
  value->bits[2] = 0;
  value->bits[3] = 0;
}

int s21_is_zero(s21_decimal value) {
  return (value.bits[0] == 0 && value.bits[1] == 0 && value.bits[2] == 0);
}

/* ======================== Big decimal helpers ============================ */

void s21_big_zero(s21_big_decimal* b) {
  for (int i = 0; i < 6; i++) b->bits[i] = 0;
}

int s21_big_get_sign(s21_big_decimal b) { return (b.bits[5] >> 31) & 1; }

void s21_big_set_sign(s21_big_decimal* b, int sign) {
  if (sign)
    b->bits[5] |= (1u << 31);
  else
    b->bits[5] &= ~(1u << 31);
}

int s21_big_get_scale(s21_big_decimal b) { return (int)(b.bits[4] & 0xFF); }

void s21_big_set_scale(s21_big_decimal* b, int scale) {
  b->bits[4] = (b->bits[4] & ~0xFF) | (scale & 0xFF);
}

int s21_big_is_zero(s21_big_decimal b) {
  return (b.bits[0] == 0 && b.bits[1] == 0 && b.bits[2] == 0 && b.bits[3] == 0);
}

/* ======================== Conversions =================================== */

s21_big_decimal s21_decimal_to_big(s21_decimal d) {
  s21_big_decimal b;
  s21_big_zero(&b);
  b.bits[0] = (unsigned int)d.bits[0];
  b.bits[1] = (unsigned int)d.bits[1];
  b.bits[2] = (unsigned int)d.bits[2];
  s21_big_set_scale(&b, s21_get_scale(d));
  s21_big_set_sign(&b, s21_get_sign(d));
  return b;
}

int s21_big_to_decimal(s21_big_decimal b, s21_decimal* result) {
  s21_zero(result);
  if (b.bits[3] != 0) {
    return s21_big_get_sign(b) ? 2 : 1;
  }
  result->bits[0] = (int)b.bits[0];
  result->bits[1] = (int)b.bits[1];
  result->bits[2] = (int)b.bits[2];
  s21_set_scale(result, s21_big_get_scale(b));
  s21_set_sign(result, s21_big_get_sign(b));
  return 0;
}

/* ====================== Big arithmetic ================================== */

s21_big_decimal s21_big_add(s21_big_decimal a, s21_big_decimal b) {
  s21_big_decimal res;
  s21_big_zero(&res);
  unsigned long long carry = 0;
  for (int i = 0; i < 4; i++) {
    unsigned long long sum =
        (unsigned long long)a.bits[i] + (unsigned long long)b.bits[i] + carry;
    res.bits[i] = (unsigned int)(sum & 0xFFFFFFFF);
    carry = sum >> 32;
  }
  res.bits[4] = a.bits[4];
  res.bits[5] = a.bits[5];
  return res;
}

s21_big_decimal s21_big_sub(s21_big_decimal a, s21_big_decimal b) {
  s21_big_decimal res;
  s21_big_zero(&res);
  long long borrow = 0;
  for (int i = 0; i < 4; i++) {
    long long diff = (long long)a.bits[i] - (long long)b.bits[i] - borrow;
    if (diff < 0) {
      diff += (long long)0x100000000LL;
      borrow = 1;
    } else {
      borrow = 0;
    }
    res.bits[i] = (unsigned int)(diff & 0xFFFFFFFF);
  }
  res.bits[4] = a.bits[4];
  res.bits[5] = a.bits[5];
  return res;
}

s21_big_decimal s21_big_mul10(s21_big_decimal a) {
  s21_big_decimal res;
  s21_big_zero(&res);
  unsigned long long carry = 0;
  for (int i = 0; i < 4; i++) {
    unsigned long long prod = (unsigned long long)a.bits[i] * 10 + carry;
    res.bits[i] = (unsigned int)(prod & 0xFFFFFFFF);
    carry = prod >> 32;
  }
  res.bits[4] = a.bits[4];
  res.bits[5] = a.bits[5];
  return res;
}

s21_big_decimal s21_big_div10(s21_big_decimal a, int* remainder) {
  s21_big_decimal res;
  s21_big_zero(&res);
  unsigned long long rem = 0;
  for (int i = 3; i >= 0; i--) {
    unsigned long long cur =
        rem * (unsigned long long)0x100000000LL + (unsigned long long)a.bits[i];
    res.bits[i] = (unsigned int)(cur / 10);
    rem = cur % 10;
  }
  if (remainder) *remainder = (int)rem;
  res.bits[4] = a.bits[4];
  res.bits[5] = a.bits[5];
  return res;
}

int s21_big_cmp_mantissa(s21_big_decimal a, s21_big_decimal b) {
  for (int i = 3; i >= 0; i--) {
    if (a.bits[i] > b.bits[i]) return 1;
    if (a.bits[i] < b.bits[i]) return -1;
  }
  return 0;
}

s21_big_decimal s21_big_mul(s21_big_decimal a, s21_big_decimal b) {
  unsigned int tmp[8] = {0};
  for (int i = 0; i < 4; i++) {
    unsigned long long carry = 0;
    for (int j = 0; j < 4; j++) {
      unsigned long long prod =
          (unsigned long long)a.bits[i] * (unsigned long long)b.bits[j] +
          (unsigned long long)tmp[i + j] + carry;
      tmp[i + j] = (unsigned int)(prod & 0xFFFFFFFF);
      carry = prod >> 32;
    }
    tmp[i + 4] += (unsigned int)carry;
  }
  s21_big_decimal res;
  s21_big_zero(&res);
  for (int i = 0; i < 4; i++) res.bits[i] = tmp[i];
  for (int i = 4; i < 8; i++) {
    if (tmp[i] != 0) {
      res.bits[3] = 0xFFFFFFFF;
      break;
    }
  }
  return res;
}

/* ====================== Scale alignment ================================= */

void s21_align_scales(s21_big_decimal* a, s21_big_decimal* b) {
  int sa = s21_big_get_scale(*a);
  int sb = s21_big_get_scale(*b);
  while (sa < sb) {
    *a = s21_big_mul10(*a);
    sa++;
    s21_big_set_scale(a, sa);
  }
  while (sb < sa) {
    *b = s21_big_mul10(*b);
    sb++;
    s21_big_set_scale(b, sb);
  }
}

/* ====================== Banking round =================================== */

int s21_bank_round(s21_big_decimal* b) {
  int rem = 0;
  s21_big_decimal tmp = s21_big_div10(*b, &rem);
  int scale = s21_big_get_scale(*b) - 1;
  if (scale < 0) return 1;

  if (rem > 5 || (rem == 5 && (tmp.bits[0] & 1))) {
    s21_big_decimal one;
    s21_big_zero(&one);
    one.bits[0] = 1;
    tmp = s21_big_add(tmp, one);
  }
  s21_big_set_scale(&tmp, scale);
  s21_big_set_sign(&tmp, s21_big_get_sign(*b));
  *b = tmp;
  return (b->bits[3] != 0) ? 1 : 0;
}