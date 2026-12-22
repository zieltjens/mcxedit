/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2026 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#include <errno.h>
#include <libmcx/common.h>
#include <libmcx/snbt-ctype.h>
#include <libmcx/snbt.h>
#include <stdint.h>

char *snbt_popnode(char *path)
{
	char c;
	do c = *path++;
	while (c && c != '.');
	path[-1] = '\0';
	return c ? path : NULL;
}

static const char *strip_base_prefix(const char *s, uint *base)
{
	if (s[0] == '0') {
		switch(snbt_tolower(s[1])) {
		case 'b':
			*base = 2;
			return s+2;
		case 'x':
			*base = 16;
			return s+2;
		default:
			/* Octal notation is a libmcx extension. */
			*base = 8;
			return s+1;
		}
	}
	*base = 10;
	return s;
}

static int snbt_to_u64(const char *s, u64 *out, const char **end)
{
	bool sign = *s == '-';
	if (sign || *s == '+')
		s++;

	uint base;
	s = strip_base_prefix(s, &base);
	*out = 0;
	if (end)
		*end = s;
	if (!*s)
		return -ECANCELED;
	if (*s == '_')
		return -EINVAL;
#if !CONFIG_SNBT_OCTAL_INTEGERS
	if (base == 8)
		return -EINVAL;
#endif
	do {
		uchar c = *s;
		uint  i = c - '0';
		if (c == '_')
			continue;
		if (base > 10 && snbt_isalpha(c))
			i = snbt_tolower(c) - ('a'-10);

		if (i >= base)
			goto parse_error;

		if (mul_overflow(*out, base, out))
			goto overflow;
		if (add_overflow(*out, i, out))
			goto overflow;
	} while (*++s);
	if (end)
		*end = s;

	*out = sign ? -*out : *out;
	if (*--s == '_')
		return -EINVAL;
	return 0;
parse_error:
	*out = sign ? -*out : *out;
	if (end)
		*end = s;
	return -EINVAL;
overflow:
	*out = sign ? -UINT64_MAX : UINT64_MAX;
	if (end)
		*end = s;
	return -ERANGE;
}
