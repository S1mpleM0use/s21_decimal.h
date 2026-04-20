CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
GCOV_FLAGS = -fprofile-arcs -ftest-coverage
LDFLAGS = -lm

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S), Darwin)
    CFLAGS += -I/opt/homebrew/include
    LDFLAGS += -L/opt/homebrew/lib
    CHECK_FLAGS = -lcheck -lm -lpthread
else
    CHECK_FLAGS = -lcheck -lm -lpthread -lsubunit
    LCOV_IGNORE_ERRORS = --ignore-errors unused
endif

SRC = s21_helpers.c s21_arithmetic.c s21_comparison.c s21_converters.c s21_other.c
OBJ = $(SRC:.c=.o)
TEST_SRC = s21_decimal_test.c
LIB = s21_decimal.a

.PHONY: all clean test s21_decimal.a gcov_report clang

all: s21_decimal.a

s21_decimal.a: $(OBJ)
	ar rcs $(LIB) $(OBJ)
	ranlib $(LIB)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: clean_gcov $(LIB)
	$(CC) $(CFLAGS) $(GCOV_FLAGS) $(SRC) $(TEST_SRC) -o s21_test $(LDFLAGS) $(CHECK_FLAGS)
	./s21_test

gcov_report: clean_gcov
	$(CC) $(CFLAGS) $(GCOV_FLAGS) $(SRC) $(TEST_SRC) -o s21_test_gcov $(LDFLAGS) $(CHECK_FLAGS)
	./s21_test_gcov
	lcov --capture --directory . --output-file coverage.info $(LCOV_IGNORE_ERRORS)
	lcov --remove coverage.info '/usr/*' --output-file coverage.info $(LCOV_IGNORE_ERRORS)
	genhtml coverage.info --output-directory gcov_report
	@echo "Report generated in gcov_report/index.html"

clean_gcov:
	rm -f *.gcda *.gcno *.gcov coverage.info
	rm -rf gcov_report

clean: clean_gcov
	rm -f $(OBJ) $(LIB) s21_test s21_test_gcov *.o

clang:
	clang-format -i --style="{BasedOnStyle: Google}" *.c *.h