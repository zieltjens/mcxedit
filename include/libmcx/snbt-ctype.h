/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2026 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
 #ifndef LIBMCX_SNBT_CTYPE_H
#define LIBMCX_SNBT_CTYPE_H	1
#include <libmcx/common.h>
#include <libmcx/nbt.h>
#include <stdint.h>

#define SNBT_ISSPACE	0x0100
#define SNBT_ISDIGIT	0x0200
#define SNBT_ISUPPER	0x0400
#define SNBT_ISLOWER	0x0800
#define SNBT_ISALHEX	0x1000	/* Only alphapetic hex digits. */
#define SNBT_ISSNBTP	0x2000	/* SNBT string punctuation */
#define SNBT_ISALNUM	(SNBT_ISDIGIT|SNBT_ISUPPER|SNBT_ISLOWER)
#define SNBT_ISALPHA	(SNBT_ISUPPER|SNBT_ISLOWER)
#define SNBT_ISXDIGIT	(SNBT_ISALHEX|SNBT_ISDIGIT)
#define SNBT_ISSNBTS	(SNBT_ISDIGIT|SNBT_ISUPPER|SNBT_ISLOWER|SNBT_ISSNBTP)

/* Upper byte encodes above classes,
 * lower byte encodes ID. */
extern uint16_t snbt_ctype_flags[256];

/*
 * STDC defines these as using "int",
 * I don't agree in this instance.
 * Similarly with this not handling EOF at all, again,
 * this is a nonstandard implementation with different design constraints.
 *
 * The functionality is primarily for internal use,
 * but may be useful externally in certain circumstances.
 */

#define snbt_ctype_ckmsk(c, mask) (snbt_ctype_flags[(unsigned char)(c)]&(mask))

#define snbt_isalnum(c) 	snbt_ctype_ckmsk(c, SNBT_ISALNUM)
#define snbt_isalpha(c) 	snbt_ctype_ckmsk(c, SNBT_ISALPHA)
#define snbt_isascii(c) 	((unsigned char)(c) <= 0x7F)
#define snbt_isdigit(c) 	snbt_ctype_ckmsk(c, SNBT_ISDIGIT)
#define snbt_islower(c) 	snbt_ctype_ckmsk(c, SNBT_ISLOWER)
#define snbt_isspace(c) 	snbt_ctype_ckmsk(c, SNBT_ISSPACE)
#define snbt_isupper(c) 	snbt_ctype_ckmsk(c, SNBT_ISUPPER)
#define snbt_isxdigit(c)	snbt_ctype_ckmsk(c, SNBT_ISXDIGIT)

/* Non-standard / SNBT-specific */
#define snbt_isalhex(c) 	snbt_ctype_ckmsk(c, SNBT_ISALHEX)
#define snbt_issnbtp(c) 	snbt_ctype_ckmsk(c, SNBT_ISSNBTP)
#define snbt_issnbts(c) 	snbt_ctype_ckmsk(c, SNBT_ISSNBTS)

#define snbt_get_tagid(c)	(snbt_ctype_flags[(unsigned char)(c)] & 0xFF)
#define snbt_is_tagid(c, id)	(snbt_get_tagid(c) == (enum nbt_tagid)(id))

static inline unsigned char snbt_toupper(unsigned char c)
{
	if (snbt_islower(c))
		c -= 'a' - 'A';
	return c;
}
static inline unsigned char snbt_tolower(unsigned char c)
{
	if (snbt_isupper(c))
		c += 'a' - 'A';
	return c;
}

#endif /* LIBMCX_SNBT_CTYPE_H */
