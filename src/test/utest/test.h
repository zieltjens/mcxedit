/* SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: ©2026 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#ifndef UTEST_TEST_H
#define UTEST_TEST_H 1
#include <libmcx/error.h>
#include <libmcx/nbt.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define TESTLOG_MSG 0x100

struct test {
	int (*test)(void);
	const char *name;
	enum nbt_platform platform;
};

extern bool stdout_isatty;
extern struct test *tests;
extern size_t testlen;
extern size_t testcap;

#define nbt_test_register(func) _test_register(func, 1)
#define test_register(func)     _test_register(func, 0)
#define _test_register(func, _isnbt)                                           \
	__attribute__((__constructor__))                                       \
	static void test_register_##func(void)                                 \
	{                                                                      \
		register_test(func, #func"()", _isnbt);                        \
	}                                                                      \
	void test_register_##func(void)

void register_test(int (*test)(void), const char *name, bool isnbt);

/* Execute all tests,
 * return value is 0 if all tests were successful. */
int test_main(int argc, char **argv);

/* Prints in a format similar to what returning a test would do,
 * but visually distinct to indicate this is a "subtask". */
__attribute__((__format__(printf, 2, 3)))
int test_printf(int res, const char *fmt, ...);
int test_vprintf(int res, const char *fmt, va_list args);

/* Short-hands for test_printf. */
#define testlog(res, ...) test_printf(res, __VA_ARGS__)
#define testmsg(...)      test_printf(TESTLOG_MSG, __VA_ARGS__)

/* Useful for chaining conditions, whilst having logging on each step. */
#define testeval(cond) (testlog(!(cond), #cond "\n"), cond)

#ifdef TEST_IMPLEMENTATION
#if defined(__unix__)
#include <unistd.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#error "Unkown platform, unsure what action to take."
#endif

bool stdout_isatty = false;
struct test *tests = NULL;
size_t testlen = 0;
size_t testcap = 0;

void register_test(int (*test)(void), const char *name, bool isnbt)
{
	enum nbt_platform platform = isnbt ? NBT_JAVA : -1;
add_test:
	if (testlen >= testcap) {
		testcap = testcap ? testcap : 1;
		testcap *= 2;
		tests = realloc(tests, testcap * sizeof(*tests));
		if (!tests) {
			perror("cannot realloc test array");
			exit(1);
		}
	}
	tests[testlen].test = test;
	tests[testlen].name = name;
	tests[testlen].platform = platform;
	testlen++;
	if (isnbt && platform == NBT_JAVA) {
		platform = NBT_BEDROCK;
		goto add_test;
	}
}

static int perform_test(struct test *test)
{
	const char *platform = "(N/A)";
	const char *msg      = "";

	if (test->platform != -1) {
		nbt_platform = test->platform;
		platform = test->platform == NBT_JAVA
			? "Java"
			: "Bedrock";
	} else {
		/* Make the running of some tests not affect others. */
		nbt_platform = NBT_JAVA;
	}

	int res = test->test();
	if (res < 0)
		msg = mcx_strerror(-res);

	const char *status;
	if (!res) {
		status = stdout_isatty
			? "\033[1;32m OK \033[0m"
			: " OK ";
	} else {
		status = stdout_isatty
			? "\033[1;31mFAIL\033[0m"
			: "FAIL";
	}

	printf("[%s] %-8s: %-32s %s\n", status, platform, test->name, msg);
	return res;
}

int test_main(int argc, char **argv)
{
	(void)argc, (void)argv; /* NOTE: Flags unneeded at this time. */

#if defined(__unix__)
	stdout_isatty = isatty(STDOUT_FILENO);
#elif defined(_WIN32)
	CONSOLE_SCREEN_BUFFER_INFO info;
	HANDLE stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
	stdout_isatty = !GetConsoleScreenBufferInfo(stdout_handle, &info);
#endif

	/* Execute Tests. */
	size_t n = testlen;
	size_t success = 0;
	struct test *test = tests;
	while (n--)
		success += !perform_test(test++);
	printf("%llu/%llu tests successful.\n",
		(unsigned long long)success,
		(unsigned long long)testlen);
	return testlen != success;
}

int test_vprintf(int res, const char *fmt, va_list args)
{
	const char *status;
	if (!res) {
		status = stdout_isatty
			? "\033[1;32m OK \033[0m"
			: " OK ";
	} else if (res == TESTLOG_MSG) {
		status = stdout_isatty
			? "\033[36minfo\033[0m"
			: "info";
	} else {
		status = stdout_isatty
			? "\033[1;31mFAIL\033[0m"
			: "FAIL";
	}

	int n1, n2;
	if ((n1 = printf("  ↓(%s)  ", status)) < 0)
		return n1;
	if ((n2 = vprintf(fmt, args)) < 0)
		return n2;
	return n1 + n2;

}
int test_printf(int res, const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	int ret = test_vprintf(res, fmt, args);
	va_end(args);
	return ret;
}
#endif /* TEST_IMPLEMENTATION */
#endif /* UTEST_TEST_H */
