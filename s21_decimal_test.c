#include "s21_decimal.h"

#include <check.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static s21_decimal make_decimal(int lo, int mid, int hi, int scale, int sign) {
  s21_decimal d;
  d.bits[0] = lo;
  d.bits[1] = mid;
  d.bits[2] = hi;
  d.bits[3] = 0;
  d.bits[3] |= ((scale & 0xFF) << 16);
  if (sign) d.bits[3] |= (1 << 31);
  return d;
}

/* ========================== from_int_to_decimal ========================= */
START_TEST(test_from_int_to_decimal_zero) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_int_to_decimal(0, &d), 0);
  ck_assert_int_eq(d.bits[0], 0);
  ck_assert_int_eq(d.bits[1], 0);
  ck_assert_int_eq(d.bits[2], 0);
}
END_TEST

START_TEST(test_from_int_to_decimal_positive) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_int_to_decimal(12345, &d), 0);
  ck_assert_int_eq(d.bits[0], 12345);
  ck_assert_int_eq(d.bits[1], 0);
  ck_assert_int_eq(d.bits[2], 0);
}
END_TEST

START_TEST(test_from_int_to_decimal_negative) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_int_to_decimal(-42, &d), 0);
  ck_assert_int_eq(d.bits[0], 42);
  ck_assert_int_eq((d.bits[3] >> 31) & 1, 1);
}
END_TEST

START_TEST(test_from_int_to_decimal_int_min) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_int_to_decimal(-2147483648, &d), 0);
  ck_assert_int_eq((d.bits[3] >> 31) & 1, 1);
}
END_TEST

START_TEST(test_from_int_to_decimal_null) {
  ck_assert_int_eq(s21_from_int_to_decimal(1, NULL), 1);
}
END_TEST

/* ========================== from_decimal_to_int ========================= */
START_TEST(test_from_decimal_to_int_simple) {
  s21_decimal d;
  s21_from_int_to_decimal(100, &d);
  int result;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &result), 0);
  ck_assert_int_eq(result, 100);
}
END_TEST

START_TEST(test_from_decimal_to_int_negative) {
  s21_decimal d;
  s21_from_int_to_decimal(-77, &d);
  int result;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &result), 0);
  ck_assert_int_eq(result, -77);
}
END_TEST

START_TEST(test_from_decimal_to_int_truncate) {
  s21_decimal d = make_decimal(9, 0, 0, 1, 0);
  int result;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &result), 0);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_from_decimal_to_int_overflow) {
  s21_decimal d = make_decimal(0, 1, 0, 0, 0);
  int result;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &result), 1);
}
END_TEST

START_TEST(test_from_decimal_to_int_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_eq(s21_from_decimal_to_int(d, NULL), 1);
}
END_TEST

/* ========================== from_float_to_decimal ======================= */
START_TEST(test_from_float_to_decimal_simple) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(1.5f, &d), 0);
  float back;
  s21_from_decimal_to_float(d, &back);
  ck_assert_float_eq_tol(back, 1.5f, 1e-5f);
}
END_TEST

START_TEST(test_from_float_to_decimal_negative) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(-3.14f, &d), 0);
  ck_assert_int_eq((d.bits[3] >> 31) & 1, 1);
}
END_TEST

START_TEST(test_from_float_to_decimal_zero) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(0.0f, &d), 0);
}
END_TEST

START_TEST(test_from_float_to_decimal_inf) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(INFINITY, &d), 1);
}
END_TEST

START_TEST(test_from_float_to_decimal_nan) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(NAN, &d), 1);
}
END_TEST

START_TEST(test_from_float_to_decimal_too_small) {
  s21_decimal d;
  ck_assert_int_eq(s21_from_float_to_decimal(1e-29f, &d), 1);
}
END_TEST

/* ========================== from_decimal_to_float ======================= */
START_TEST(test_from_decimal_to_float_simple) {
  s21_decimal d = make_decimal(15, 0, 0, 1, 0);
  float f;
  ck_assert_int_eq(s21_from_decimal_to_float(d, &f), 0);
  ck_assert_float_eq_tol(f, 1.5f, 1e-5f);
}
END_TEST

START_TEST(test_from_decimal_to_float_negative) {
  s21_decimal d = make_decimal(15, 0, 0, 1, 1);
  float f;
  ck_assert_int_eq(s21_from_decimal_to_float(d, &f), 0);
  ck_assert_float_eq_tol(f, -1.5f, 1e-5f);
}
END_TEST

START_TEST(test_from_decimal_to_float_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_eq(s21_from_decimal_to_float(d, NULL), 1);
}
END_TEST

/* ========================== ADD ========================================= */
START_TEST(test_add_simple) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(3, &a);
  s21_from_int_to_decimal(4, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 7);
}
END_TEST

START_TEST(test_add_negative) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(-3, &a);
  s21_from_int_to_decimal(-4, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -7);
}
END_TEST

START_TEST(test_add_mixed_signs) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(-3, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 7);
}
END_TEST

START_TEST(test_add_zero) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(42, &a);
  s21_from_int_to_decimal(0, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 42);
}
END_TEST

START_TEST(test_add_float_values) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(1.5f, &a);
  s21_from_float_to_decimal(2.5f, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 4.0f, 1e-4f);
}
END_TEST

START_TEST(test_add_null) {
  s21_decimal a, b;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_ne(s21_add(a, b, NULL), 0);
}
END_TEST

START_TEST(test_add_different_scales) {
  s21_decimal a = make_decimal(15, 0, 0, 1, 0);
  s21_decimal b = make_decimal(200, 0, 0, 2, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 3.5f, 1e-4f);
}
END_TEST

START_TEST(test_add_opposite_zero) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(-10, &b);
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

/* ========================== SUB ========================================= */
START_TEST(test_sub_simple) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(4, &b);
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 6);
}
END_TEST

START_TEST(test_sub_negative_result) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(3, &a);
  s21_from_int_to_decimal(10, &b);
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -7);
}
END_TEST

START_TEST(test_sub_zero) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_sub_float) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(3.5f, &a);
  s21_from_float_to_decimal(1.5f, &b);
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 2.0f, 1e-4f);
}
END_TEST

START_TEST(test_sub_null) {
  s21_decimal a, b;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_ne(s21_sub(a, b, NULL), 0);
}
END_TEST

START_TEST(test_sub_negative_from_negative) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(-5, &a);
  s21_from_int_to_decimal(-3, &b);
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -2);
}
END_TEST

/* ========================== MUL ========================================= */
START_TEST(test_mul_simple) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(6, &a);
  s21_from_int_to_decimal(7, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 42);
}
END_TEST

START_TEST(test_mul_by_zero) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(12345, &a);
  s21_from_int_to_decimal(0, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[1], 0);
  ck_assert_int_eq(res.bits[2], 0);
}
END_TEST

START_TEST(test_mul_negative) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(-3, &a);
  s21_from_int_to_decimal(4, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -12);
}
END_TEST

START_TEST(test_mul_both_negative) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(-3, &a);
  s21_from_int_to_decimal(-4, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 12);
}
END_TEST

START_TEST(test_mul_float) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(2.5f, &a);
  s21_from_float_to_decimal(4.0f, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 10.0f, 1e-3f);
}
END_TEST

START_TEST(test_mul_null) {
  s21_decimal a, b;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_ne(s21_mul(a, b, NULL), 0);
}
END_TEST

START_TEST(test_mul_one) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(999, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 999);
}
END_TEST

START_TEST(test_large_mul) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(100000, &a);
  s21_from_int_to_decimal(100000, &b);
  ck_assert_int_eq(s21_mul(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 10000000000.0f, 1.0f);
}
END_TEST

/* ========================== DIV ========================================= */
START_TEST(test_div_simple) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(2, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 5);
}
END_TEST

START_TEST(test_div_by_zero) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(0, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 3);
}
END_TEST

START_TEST(test_div_float_result) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(4, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 0.25f, 1e-5f);
}
END_TEST

START_TEST(test_div_negative) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(-10, &a);
  s21_from_int_to_decimal(2, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -5);
}
END_TEST

START_TEST(test_div_null) {
  s21_decimal a, b;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_ne(s21_div(a, b, NULL), 0);
}
END_TEST

START_TEST(test_div_one) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(7, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 7.0f, 1e-4f);
}
END_TEST

START_TEST(test_div_same) {
  s21_decimal a, b, res;
  s21_from_int_to_decimal(7, &a);
  s21_from_int_to_decimal(7, &b);
  ck_assert_int_eq(s21_div(a, b, &res), 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 1.0f, 1e-4f);
}
END_TEST

/* ========================== COMPARISON ================================== */
START_TEST(test_is_less_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(3, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_false) {
  s21_decimal a, b;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(3, &b);
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_equal) {
  s21_decimal a, b;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_or_equal_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_less_or_equal_less) {
  s21_decimal a, b;
  s21_from_int_to_decimal(3, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(10, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_false) {
  s21_decimal a, b;
  s21_from_int_to_decimal(3, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_is_greater_or_equal_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_equal_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(42, &a);
  s21_from_int_to_decimal(42, &b);
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_equal_false) {
  s21_decimal a, b;
  s21_from_int_to_decimal(42, &a);
  s21_from_int_to_decimal(43, &b);
  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_not_equal_true) {
  s21_decimal a, b;
  s21_from_int_to_decimal(1, &a);
  s21_from_int_to_decimal(2, &b);
  ck_assert_int_eq(s21_is_not_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_not_equal_false) {
  s21_decimal a, b;
  s21_from_int_to_decimal(5, &a);
  s21_from_int_to_decimal(5, &b);
  ck_assert_int_eq(s21_is_not_equal(a, b), 0);
}
END_TEST

START_TEST(test_compare_negative_positive) {
  s21_decimal a, b;
  s21_from_int_to_decimal(-1, &a);
  s21_from_int_to_decimal(1, &b);
  ck_assert_int_eq(s21_is_less(a, b), 1);
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_compare_both_negative) {
  s21_decimal a, b;
  s21_from_int_to_decimal(-5, &a);
  s21_from_int_to_decimal(-3, &b);
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_compare_zero_neg_zero) {
  s21_decimal a = make_decimal(0, 0, 0, 0, 0);
  s21_decimal b = make_decimal(0, 0, 0, 0, 1);
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_less_with_float) {
  s21_decimal a, b;
  s21_from_float_to_decimal(1.1f, &a);
  s21_from_float_to_decimal(1.2f, &b);
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

/* ========================== TRUNCATE ==================================== */
START_TEST(test_truncate_positive) {
  s21_decimal d = make_decimal(19, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_truncate(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 1);
}
END_TEST

START_TEST(test_truncate_negative) {
  s21_decimal d = make_decimal(19, 0, 0, 1, 1);
  s21_decimal res;
  ck_assert_int_eq(s21_truncate(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -1);
}
END_TEST

START_TEST(test_truncate_no_fraction) {
  s21_decimal d;
  s21_from_int_to_decimal(5, &d);
  s21_decimal res;
  ck_assert_int_eq(s21_truncate(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 5);
}
END_TEST

START_TEST(test_truncate_zero_point_nine) {
  s21_decimal d = make_decimal(9, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_truncate(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 0);
}
END_TEST

START_TEST(test_truncate_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_ne(s21_truncate(d, NULL), 0);
}
END_TEST

/* ========================== FLOOR ======================================= */
START_TEST(test_floor_positive) {
  s21_decimal d = make_decimal(19, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_floor(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 1);
}
END_TEST

START_TEST(test_floor_negative) {
  s21_decimal d = make_decimal(15, 0, 0, 1, 1);
  s21_decimal res;
  ck_assert_int_eq(s21_floor(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -2);
}
END_TEST

START_TEST(test_floor_integer) {
  s21_decimal d;
  s21_from_int_to_decimal(3, &d);
  s21_decimal res;
  ck_assert_int_eq(s21_floor(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 3);
}
END_TEST

START_TEST(test_floor_negative_integer) {
  s21_decimal d;
  s21_from_int_to_decimal(-3, &d);
  s21_decimal res;
  ck_assert_int_eq(s21_floor(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -3);
}
END_TEST

START_TEST(test_floor_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_ne(s21_floor(d, NULL), 0);
}
END_TEST

/* ========================== ROUND ======================================= */
START_TEST(test_round_up) {
  s21_decimal d = make_decimal(16, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_round(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 2);
}
END_TEST

START_TEST(test_round_down) {
  s21_decimal d = make_decimal(14, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_round(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 1);
}
END_TEST

START_TEST(test_round_half_banking) {
  s21_decimal d = make_decimal(25, 0, 0, 1, 0);
  s21_decimal res;
  ck_assert_int_eq(s21_round(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 2);
}
END_TEST

START_TEST(test_round_negative) {
  s21_decimal d = make_decimal(16, 0, 0, 1, 1);
  s21_decimal res;
  ck_assert_int_eq(s21_round(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -2);
}
END_TEST

START_TEST(test_round_integer) {
  s21_decimal d;
  s21_from_int_to_decimal(7, &d);
  s21_decimal res;
  ck_assert_int_eq(s21_round(d, &res), 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 7);
}
END_TEST

START_TEST(test_round_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_ne(s21_round(d, NULL), 0);
}
END_TEST

START_TEST(test_div_bank_round) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(1.0f, &a);
  s21_from_float_to_decimal(3.0f, &b);
  int code = s21_div(a, b, &res);
  ck_assert_int_eq(code, 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 0.3333333333333333f, 1e-6f);
}
END_TEST

START_TEST(test_mul_large_scale_round) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(1.1234567890123456789012345678f, &a);
  s21_from_float_to_decimal(1.1234567890123456789012345678f, &b);
  int code = s21_mul(a, b, &res);
  ck_assert_int_eq(code, 0);

  int is_zero = 1;
  for (int i = 0; i < 4; i++) {
    if (res.bits[i] != 0) {
      is_zero = 0;
      break;
    }
  }
  ck_assert_int_eq(is_zero, 0);
}
END_TEST

START_TEST(test_add_overflow_and_round) {
  s21_decimal res;
  s21_decimal max_dec = {0};
  max_dec.bits[0] = 0xFFFFFFFF;
  max_dec.bits[1] = 0xFFFFFFFF;
  max_dec.bits[2] = 0xFFFFFFFF;
  max_dec.bits[3] = 0;
  s21_decimal one;
  s21_from_int_to_decimal(1, &one);
  int code = s21_add(max_dec, one, &res);
  ck_assert_int_eq(code, 1);
}
END_TEST

START_TEST(test_div_bank_round_large_scale) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(1.2345678901234567890123456789f, &a);
  s21_from_float_to_decimal(9.8765432109876543210987654321f, &b);
  int code = s21_div(a, b, &res);
  ck_assert_int_eq(code, 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_gt(f, 0.0f);
}
END_TEST

START_TEST(test_big_to_decimal_overflow) {
  s21_decimal res;
  s21_decimal large1 = {0}, large2 = {0};
  large1.bits[0] = 0xFFFFFFFF;
  large1.bits[1] = 0xFFFFFFFF;
  large1.bits[2] = 0xFFFFFFFF;
  large1.bits[3] = 0;
  large2.bits[0] = 0xFFFFFFFF;
  large2.bits[1] = 0xFFFFFFFF;
  large2.bits[2] = 0xFFFFFFFF;
  large2.bits[3] = 0;
  int code = s21_add(large1, large2, &res);
  ck_assert_int_eq(code, 1);
}
END_TEST

START_TEST(test_mul_negative_large_scale) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(-1.23456789f, &a);
  s21_from_float_to_decimal(-2.3456789f, &b);
  int code = s21_mul(a, b, &res);
  ck_assert_int_eq(code, 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_gt(f, 0.0f);
}
END_TEST

START_TEST(test_div_bank_round_half) {
  s21_decimal a, b, res;
  s21_from_float_to_decimal(5.0f, &a);
  s21_from_float_to_decimal(2.0f, &b);
  int code = s21_div(a, b, &res);
  ck_assert_int_eq(code, 0);
  float f;
  s21_from_decimal_to_float(res, &f);
  ck_assert_float_eq_tol(f, 2.5f, 1e-6f);
}
END_TEST

/* ========================== NEGATE ====================================== */
START_TEST(test_negate_positive) {
  s21_decimal d, res;
  s21_from_int_to_decimal(5, &d);
  ck_assert_int_eq(s21_negate(d, &res), 0);
  ck_assert_int_eq((res.bits[3] >> 31) & 1, 1);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, -5);
}
END_TEST

START_TEST(test_negate_negative) {
  s21_decimal d, res;
  s21_from_int_to_decimal(-5, &d);
  ck_assert_int_eq(s21_negate(d, &res), 0);
  ck_assert_int_eq((res.bits[3] >> 31) & 1, 0);
  int val;
  s21_from_decimal_to_int(res, &val);
  ck_assert_int_eq(val, 5);
}
END_TEST

START_TEST(test_negate_zero) {
  s21_decimal d, res;
  s21_from_int_to_decimal(0, &d);
  ck_assert_int_eq(s21_negate(d, &res), 0);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_negate_null) {
  s21_decimal d;
  s21_from_int_to_decimal(1, &d);
  ck_assert_int_ne(s21_negate(d, NULL), 0);
}
END_TEST

/* ========================== Test suite builder ========================== */
Suite* s21_decimal_suite(void) {
  Suite* s = suite_create("s21_decimal");

  TCase* tc_conv = tcase_create("Converters");
  tcase_add_test(tc_conv, test_from_int_to_decimal_zero);
  tcase_add_test(tc_conv, test_from_int_to_decimal_positive);
  tcase_add_test(tc_conv, test_from_int_to_decimal_negative);
  tcase_add_test(tc_conv, test_from_int_to_decimal_int_min);
  tcase_add_test(tc_conv, test_from_int_to_decimal_null);
  tcase_add_test(tc_conv, test_from_decimal_to_int_simple);
  tcase_add_test(tc_conv, test_from_decimal_to_int_negative);
  tcase_add_test(tc_conv, test_from_decimal_to_int_truncate);
  tcase_add_test(tc_conv, test_from_decimal_to_int_overflow);
  tcase_add_test(tc_conv, test_from_decimal_to_int_null);
  tcase_add_test(tc_conv, test_from_float_to_decimal_simple);
  tcase_add_test(tc_conv, test_from_float_to_decimal_negative);
  tcase_add_test(tc_conv, test_from_float_to_decimal_zero);
  tcase_add_test(tc_conv, test_from_float_to_decimal_inf);
  tcase_add_test(tc_conv, test_from_float_to_decimal_nan);
  tcase_add_test(tc_conv, test_from_float_to_decimal_too_small);
  tcase_add_test(tc_conv, test_from_decimal_to_float_simple);
  tcase_add_test(tc_conv, test_from_decimal_to_float_negative);
  tcase_add_test(tc_conv, test_from_decimal_to_float_null);
  suite_add_tcase(s, tc_conv);

  TCase* tc_arith = tcase_create("Arithmetic");
  tcase_add_test(tc_arith, test_add_simple);
  tcase_add_test(tc_arith, test_add_negative);
  tcase_add_test(tc_arith, test_add_mixed_signs);
  tcase_add_test(tc_arith, test_add_zero);
  tcase_add_test(tc_arith, test_add_float_values);
  tcase_add_test(tc_arith, test_add_null);
  tcase_add_test(tc_arith, test_add_different_scales);
  tcase_add_test(tc_arith, test_add_opposite_zero);
  tcase_add_test(tc_arith, test_sub_simple);
  tcase_add_test(tc_arith, test_sub_negative_result);
  tcase_add_test(tc_arith, test_sub_zero);
  tcase_add_test(tc_arith, test_sub_float);
  tcase_add_test(tc_arith, test_sub_null);
  tcase_add_test(tc_arith, test_sub_negative_from_negative);
  tcase_add_test(tc_arith, test_mul_simple);
  tcase_add_test(tc_arith, test_mul_by_zero);
  tcase_add_test(tc_arith, test_mul_negative);
  tcase_add_test(tc_arith, test_mul_both_negative);
  tcase_add_test(tc_arith, test_mul_float);
  tcase_add_test(tc_arith, test_mul_null);
  tcase_add_test(tc_arith, test_mul_one);
  tcase_add_test(tc_arith, test_large_mul);
  tcase_add_test(tc_arith, test_div_simple);
  tcase_add_test(tc_arith, test_div_by_zero);
  tcase_add_test(tc_arith, test_div_float_result);
  tcase_add_test(tc_arith, test_div_negative);
  tcase_add_test(tc_arith, test_div_null);
  tcase_add_test(tc_arith, test_div_one);
  tcase_add_test(tc_arith, test_div_same);
  tcase_add_test(tc_arith, test_div_bank_round);
  tcase_add_test(tc_arith, test_mul_large_scale_round);
  tcase_add_test(tc_arith, test_add_overflow_and_round);
  tcase_add_test(tc_arith, test_div_bank_round_large_scale);
  tcase_add_test(tc_arith, test_big_to_decimal_overflow);
  tcase_add_test(tc_arith, test_mul_negative_large_scale);
  tcase_add_test(tc_arith, test_div_bank_round_half);
  suite_add_tcase(s, tc_arith);

  TCase* tc_cmp = tcase_create("Comparison");
  tcase_add_test(tc_cmp, test_is_less_true);
  tcase_add_test(tc_cmp, test_is_less_false);
  tcase_add_test(tc_cmp, test_is_less_equal);
  tcase_add_test(tc_cmp, test_is_less_or_equal_true);
  tcase_add_test(tc_cmp, test_is_less_or_equal_less);
  tcase_add_test(tc_cmp, test_is_greater_true);
  tcase_add_test(tc_cmp, test_is_greater_false);
  tcase_add_test(tc_cmp, test_is_greater_or_equal_true);
  tcase_add_test(tc_cmp, test_is_equal_true);
  tcase_add_test(tc_cmp, test_is_equal_false);
  tcase_add_test(tc_cmp, test_is_not_equal_true);
  tcase_add_test(tc_cmp, test_is_not_equal_false);
  tcase_add_test(tc_cmp, test_compare_negative_positive);
  tcase_add_test(tc_cmp, test_compare_both_negative);
  tcase_add_test(tc_cmp, test_compare_zero_neg_zero);
  tcase_add_test(tc_cmp, test_is_less_with_float);
  suite_add_tcase(s, tc_cmp);

  TCase* tc_other = tcase_create("Other");
  tcase_add_test(tc_other, test_truncate_positive);
  tcase_add_test(tc_other, test_truncate_negative);
  tcase_add_test(tc_other, test_truncate_no_fraction);
  tcase_add_test(tc_other, test_truncate_zero_point_nine);
  tcase_add_test(tc_other, test_truncate_null);
  tcase_add_test(tc_other, test_floor_positive);
  tcase_add_test(tc_other, test_floor_negative);
  tcase_add_test(tc_other, test_floor_integer);
  tcase_add_test(tc_other, test_floor_negative_integer);
  tcase_add_test(tc_other, test_floor_null);
  tcase_add_test(tc_other, test_round_up);
  tcase_add_test(tc_other, test_round_down);
  tcase_add_test(tc_other, test_round_half_banking);
  tcase_add_test(tc_other, test_round_negative);
  tcase_add_test(tc_other, test_round_integer);
  tcase_add_test(tc_other, test_round_null);
  tcase_add_test(tc_other, test_negate_positive);
  tcase_add_test(tc_other, test_negate_negative);
  tcase_add_test(tc_other, test_negate_zero);
  tcase_add_test(tc_other, test_negate_null);
  suite_add_tcase(s, tc_other);

  return s;
}

int main(void) {
  int number_failed;
  Suite* s = s21_decimal_suite();
  SRunner* sr = srunner_create(s);
  srunner_set_fork_status(sr, CK_NOFORK);
  srunner_run_all(sr, CK_NORMAL);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);
  return (number_failed == 0) ? 0 : 1;
}