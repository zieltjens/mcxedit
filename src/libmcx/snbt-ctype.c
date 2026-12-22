/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2026 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#include <libmcx/nbt.h>
#include <libmcx/snbt-ctype.h>

#define S	SNBT_ISSPACE
#define D	SNBT_ISDIGIT
#define U	SNBT_ISUPPER
#define L	SNBT_ISLOWER
#define X	SNBT_ISALHEX	/* Should only be on alphabetic hex digits */
#define P	SNBT_ISSNBTP	/* SNBT string punctuation */

/* See ascii(7) */
__extension__
u16 snbt_ctype_flags[256] = {
	['\t' ... '\r'] = S,
	['+']           = P,
	['-' ... '.']   = P,
	['0' ... '9']   = D,
	[' ']           = S,
	['A']           = U|X,
	['B']           = U|X | NBT_S8,
	['C']           = U|X,
	['D']           = U|X | NBT_F64,
	['E']           = U|X,
	['F']           = U|X | NBT_F32,
	['G' ... 'H']   = U,
	['I']           = U   | NBT_S32,
	['J' ... 'K']   = U,
	['L']           = U   | NBT_S64,
	['M' ... 'R']   = U,
	['S']           = U   | NBT_S16,
	['T' ... 'Z']   = U,
	['_']           = P,
	['a']           = L|X,
	['b']           = L|X | NBT_S8,
	['c']           = L|X,
	['d']           = L|X | NBT_F64,
	['e']           = L|X,
	['f']           = L|X | NBT_F32,
	['g' ... 'h']   = L,
	['i']           = L   | NBT_S32,
	['j' ... 'k']   = L,
	['l']           = L   | NBT_S64,
	['m' ... 'r']   = L,
	['s']           = L   | NBT_S16,
	['t' ... 'z']   = L,
};
