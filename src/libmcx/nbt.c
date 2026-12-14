/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2025 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#include "endian.h"
#include <errno.h>
#include <libmcx/common.h>
#include <libmcx/error.h>
#include <libmcx/nbt.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

#define PRIMITIVES 7

/* We generally assume no truncation for s64 to ssize_t, let's check that. */
static_assert(sizeof(ssize_t) >= 8,
		"Expected ssize_t to be at least 64-bit.");

enum nbt_platform nbt_platform = NBT_JAVA;

#if BYTE_ORDER == BIG_ENDIAN
#define SHOULD_BSWAP	NBT_BEDROCK
#elif BYTE_ORDER == LITTLE_ENDIAN
#define SHOULD_BSWAP	NBT_JAVA
#endif

static const u8 nbt_primitive_size[] = {
	[NBT_END]      = 0,
	[NBT_S8]       = 1,
	[NBT_S16]      = 2,
	[NBT_S32]      = 4,
	[NBT_S64]      = 8,
	[NBT_F32]      = 4,
	[NBT_F64]      = 8,

	/* Non-primitive items instead contain
	 * the size of the primitive type they store */
	[NBT_ARR_S8]   = 1,
	[NBT_STR]      = 1,
	[NBT_LIST]     = -1,
	[NBT_COMPOUND] = -1,
	[NBT_ARR_S32]  = 4,
	[NBT_ARR_S64]  = 8,
};

MCX_CONST
static bool is_valid_buf(const void *ptr, size_t n)
{
	if (n > SSIZE_MAX)
		return false;

	/* maxlen=0 shouldn't mean that the arguments are invalid.
	 * Just error out when we try to use it. */
	if (n && add_overflow_p((uintptr_t)ptr, n-1, (uintptr_t)0))
		return false;
	return true;
}

static inline __maybe_unused u16 nbt_unaligned_read16(const u8 *buf)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_read16(buf);
	return unaligned_read16(buf);
}
static inline __maybe_unused u32 nbt_unaligned_read32(const u8 *buf)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_read32(buf);
	return unaligned_read32(buf);
}
static inline __maybe_unused u64 nbt_unaligned_read64(const u8 *buf)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_read64(buf);
	return unaligned_read64(buf);
}
static inline __maybe_unused size_t nbt_unaligned_write16(u8 *buf, u16 val)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_write16(buf, val);
	return unaligned_write16(buf, val);
}
static inline __maybe_unused size_t nbt_unaligned_write32(u8 *buf, u32 val)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_write32(buf, val);
	return unaligned_write32(buf, val);
}
static inline __maybe_unused size_t nbt_unaligned_write64(u8 *buf, u64 val)
{
	if (nbt_platform == SHOULD_BSWAP)
		return unaligned_bswap_write64(buf, val);
	return unaligned_write64(buf, val);
}

static ssize_t nbt_popstring(const u8 *buf, size_t maxlen)
{
	if (maxlen < 2)
		return -EFAULT;
	u32 v = nbt_unaligned_read16(buf)+2;
	if (maxlen < v)
		return -EFAULT;
	return v;
}
static ssize_t nbt_poparray(const u8 *buf, size_t maxlen,
		size_t membsize, s32 *length)
{
	if (membsize > nbt_primitive_size[NBT_S64])
		return -EINVAL;
	if (maxlen < 4)
		return -EFAULT;
	s32 n = nbt_unaligned_read32(buf);
	if (n < 0) return -ERANGE;

	s64 v = n * membsize + 4;
	if (maxlen < v)
		return -EFAULT;
	*length = n;
	return v;
}

static ssize_t nbt_poptag(const u8 *restrict tag, size_t maxlen,
	int *depth, struct nbt_cache *restrict cache, enum nbt_tagid id)
{
	const u8 *head = tag;

	s32 n;
	ssize_t size;
	switch (id) {
	case NBT_S8:
	case NBT_S16:
	case NBT_S32:
	case NBT_S64:
	case NBT_F32:
	case NBT_F64:
		size = nbt_primitive_size[id];
		if (maxlen < size)
			return -EFAULT;
		head   += size;
		maxlen -= size;
		goto next;
	case NBT_STR:
		size = nbt_popstring(head, maxlen);
		if (size < 0) return size;
		head   += size;
		maxlen -= size;
		goto next;
	case NBT_COMPOUND:
		n  = 0;
		id = 0;
		goto depth_increase;
	case NBT_LIST:
		if (maxlen < 5)
			return -EFAULT;
		id = *head++;
		maxlen--;

		/* NOTE: TAG_END is allowed, but has a size of 0. */
		if (id >= PRIMITIVES) {
			if (*depth >= NBT_NEST_MAX-1)
				return -EMCXITER;
			size = nbt_poparray(head, maxlen, 0, &n);
			if (size < 0) return size;
			head   += size;
			maxlen -= size;
			if (n == 0) goto next; /* Just ignore it */
			goto depth_increase;
		}
		fallthrough;
	case NBT_ARR_S8:
	case NBT_ARR_S32:
	case NBT_ARR_S64:
		size = nbt_poparray(head, maxlen,
				nbt_primitive_size[id], &n);
		if (size < 0) return size;
		head   += size;
		maxlen -= size;
		goto next;
	case NBT_END:
	default:
		return -EMCXTAG;
	}
depth_increase:
	(*depth)++;
	if (*depth >= NBT_NEST_MAX)
		return -EMCXITER;
	cache->lens[*depth] = n;
	cache->tags[*depth] = id;
next:
	return head-tag;
}

/* If (for whatever reason) cache needs to be expanded in the future,
 * here's my suggested method for doing so:
 *   Instead of the cache being 512 entries, we'll use a dynamic array of which
 *   each item will contain the cache entry. Due to padding, this'll be 8 bytes.
 *   We can use those 3 extra bytes, though I'd start with 2 as a count.
 *   This count will increment for compounds, "depth" is only ever decremented
 *   if this count is 0. (so, a list) */
ssize_t nbt_taglen(const u8 *restrict tag, size_t maxlen, int root,
	struct nbt_cache *restrict cache)
{
	if (!is_valid_buf(tag, maxlen))
		return -EINVAL;
	if ((unsigned)root >= NBT_NEST_MAX)
		return -EINVAL;

	/* This ensures we're working with a clean cache.
	 * (in case it's corrupt due to an error) */
	cache->lens[root] = 0;
	cache->tags[root] = 0;

	int depth = root;
	ssize_t size;
	enum nbt_tagid id;
	const u8 *head = tag;

	do {
		/* Acquire the tag */
		if (!cache->tags[depth]) {
			if (maxlen < 1)
				return -EFAULT;
			id = *head++;
			maxlen--;

			if (id == NBT_END) {
				/* If we were called on an end tag,
				 * we should stop here. */
				if (unlikely(root == depth)) break;
				goto depth_decrease;
			}

			/* Skip the tag name. */
			size = nbt_popstring(head, maxlen);
			if (size < 0) return size;
			head   += size;
			maxlen -= size;
		} else {
			/* Lists are a bitch to parse. */
			if (!cache->lens[depth])
				goto depth_decrease;
			cache->lens[depth]--;
			id = cache->tags[depth];
		}

		size = nbt_poptag(head, maxlen, &depth, cache, id);
		if (size < 0) return size;
		head   += size;
		maxlen -= size;
		continue;
depth_decrease:
		depth--;
		continue;
	} while (depth != root);
	return head - tag; /* head could be 0 due to overflow, probably fine. */
}

static ssize_t nbt_add_header(u8 *restrict buf, size_t count,
                            const char *name, enum nbt_tagid id)
{
	u8 *head = buf;
	if (name) {
		if (count < 3)
			return -EFAULT;
		*head++ = id;
		count--;

		/* This function is also used by nbt_addkey_str.
		 * That's fine, as long as we keep name NULL. */
		ssize_t n = nbt_addkey_str(head, count, NULL, name);
		if (n < 0) return n;
		head  += n;
		count -= n;
	}
	return head - buf;
}

ssize_t nbt_addkey_end(u8 *restrict buf, size_t count)
{
	if (count > SSIZE_MAX)
		return -EINVAL;
	if (!count)
		return -EFAULT;
	*buf = NBT_END;
	return 1;
}

static ssize_t nbt_addkey_int(u8 *restrict buf, size_t count,
		const char *name, u64 val, enum nbt_tagid id)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	if ((unsigned)id >= PRIMITIVES)
		return -EINVAL;
	u8 *head = buf;

	ssize_t n = nbt_add_header(buf, count, name, id);
	if (n < 0) return n;
	head  += n;
	count -= n;

	if (count < nbt_primitive_size[id])
		return -EFAULT;

	switch (id) {
	case NBT_S8:
		*head++ = val;
		count--;
		break;
	case NBT_S16:
		nbt_unaligned_write16(head, val);
		head  += 2;
		count -= 2;
		break;
	case NBT_S32:
		nbt_unaligned_write32(head, val);
		head  += 4;
		count -= 4;
		break;
	case NBT_S64:
		nbt_unaligned_write64(head, val);
		head  += 8;
		count -= 8;
		break;
	default:
		return -EINVAL;
	}
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}
ssize_t nbt_addkey_s8(u8 *restrict buf, size_t count,
		const char *name, s8 val)
{
	return nbt_addkey_int(buf, count, name, val, NBT_S8);
}
ssize_t nbt_addkey_s16(u8 *restrict buf, size_t count,
		const char *name, s16 val)
{
	return nbt_addkey_int(buf, count, name, val, NBT_S16);
}
ssize_t nbt_addkey_s32(u8 *restrict buf, size_t count,
		const char *name, s32 val)
{
	return nbt_addkey_int(buf, count, name, val, NBT_S32);
}
ssize_t nbt_addkey_s64(u8 *restrict buf, size_t count,
		const char *name, s64 val)
{
	return nbt_addkey_int(buf, count, name, val, NBT_S64);
}

union nbt_float {
	u32 as_u32;
	u64 as_u64;
	f32 as_f32;
	f64 as_f64;
};
static ssize_t nbt_addkey_float(u8 *restrict buf, size_t count,
		const char *name, union nbt_float val, enum nbt_tagid id)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	if ((unsigned)id >= PRIMITIVES)
		return -EINVAL;
	u8 *head = buf;

	ssize_t n = nbt_add_header(buf, count, name, id);
	if (n < 0) return n;
	head  += n;
	count -= n;

	if (count < nbt_primitive_size[id])
		return -EFAULT;

	switch (id) {
	case NBT_F32:
		nbt_unaligned_write32(head, val.as_u32);
		head  += 4;
		count -= 4;
		break;
	case NBT_F64:
		nbt_unaligned_write64(head, val.as_u64);
		head  += 8;
		count -= 8;
		break;
	default:
		return -EINVAL;
	}
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}
ssize_t nbt_addkey_f32(u8 *restrict buf, size_t count,
		const char *name, float val)
{
	return nbt_addkey_float(buf, count, name,
			(union nbt_float){.as_f32 = val}, NBT_F32);
}
ssize_t nbt_addkey_f64(u8 *restrict buf, size_t count,
		const char *name, double val)
{
	return nbt_addkey_float(buf, count, name,
			(union nbt_float){.as_f64 = val}, NBT_F64);
}

static ssize_t nbt_addkey_arr(u8 *restrict buf, size_t count,
		const char *name, const void *dat, s32 len, enum nbt_tagid id)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	if (len < 0)
		return -EINVAL;
	if (id != NBT_ARR_S8 && id != NBT_ARR_S32 && id != NBT_ARR_S64)
		return -EINVAL;
	u8 *head = buf;

	ssize_t n = nbt_add_header(buf, count, name, id);
	if (n < 0) return n;
	head  += n;
	count -= n;

	int membsize = nbt_primitive_size[id];
	size_t size = len * membsize;
	if (count < 4+size)
		return -EFAULT;
	if (nbt_platform != SHOULD_BSWAP) {
		unaligned_write32(head, len);
		head  += 4;
		count -= 4;
		memcpy(head, dat, size);
		head  += size;
		count -= size;
		/* head could be 0 due to overflow, probably fine. */
		return head - buf;
	}
	unaligned_bswap_write32(head, len);
	head  += 4;
	count -= 4;
	switch (membsize) {
	case 1:
		memcpy(head, dat, size);
		head  += size;
		count -= size;
		break;
	case 4:
		while (len--) {
			unaligned_bswap_write32(head, *(u32 *)dat);
			head += 4;
			dat  += 4;
		}
		count -= size;
		break;
	case 8:
		while (len--) {
			unaligned_bswap_write64(head, *(u64 *)dat);
			head += 8;
			dat  += 8;
		}
		count -= size;
		break;
	}
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}
ssize_t nbt_addkey_arr_s8(u8 *restrict buf, size_t count,
		const char *name, const s8 *dat, s32 len)
{
	return nbt_addkey_arr(buf, count, name, dat, len, NBT_ARR_S8);
}
ssize_t nbt_addkey_arr_s32(u8 *restrict buf, size_t count,
		const char *name, const s32 *dat, s32 len)
{
	return nbt_addkey_arr(buf, count, name, dat, len, NBT_ARR_S32);
}
ssize_t nbt_addkey_arr_s64(u8 *restrict buf, size_t count,
		const char *name, const s64 *dat, s32 len)
{
	return nbt_addkey_arr(buf, count, name, dat, len, NBT_ARR_S64);
}

ssize_t nbt_addkey_str(u8 *restrict buf, size_t count,
	const char *name, const char *str)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	u8 *head = buf;
	ssize_t n;

	n = nbt_add_header(buf, count, name, NBT_STR);
	if (n < 0) return n;
	head += n;

	if (count < 2)
		return -EFAULT;
	u8 *shead = head+2;
	count -= 2;
	size_t scount = min(0xFFFF, count);
	bool fault = scount == count;

	while (*str && scount--)
		*shead++ = *str++;
	if (*str)
		return fault ? -EFAULT : -EOVERFLOW;
	nbt_unaligned_write16(head, shead-head-2);
	head  = shead;
	count = scount;
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}

ssize_t nbt_addkey_list(u8 *restrict buf, size_t count,
	const char *name, enum nbt_tagid id, s32 len)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	if ((unsigned)id >= sizeof(nbt_primitive_size))
		return -EINVAL;
	if (len < 0)
		return -EINVAL;
	u8 *head = buf;

	ssize_t n = nbt_add_header(buf, count, name, NBT_LIST);
	if (n < 0) return n;
	head  += n;
	count -= n;

	if (count < 5)
		return -EFAULT;
	*head++ = id;
	nbt_unaligned_write32(head, len);
	head  += 4;
	count -= 5;
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}

ssize_t nbt_addkey_compound(u8 *restrict buf, size_t count, const char *name)
{
	if (!is_valid_buf(buf, count))
		return -EINVAL;
	u8 *head = buf;

	ssize_t n = nbt_add_header(buf, count, name, NBT_COMPOUND);
	if (n < 0) return n;
	head  += n;
	count -= n;
	return head - buf; /* head could be 0 due to overflow, probably fine. */
}

int nbt_tagnamecmp(const u8 *tag, const char *str)
{
	u16 n;
	tag++;
	n = nbt_unaligned_read16(tag);
	tag += 2;
	int v;

	if (!n) return !!*str;
	while (n-- && *str && !(v = *str++ - *tag++));
	return v;
}
