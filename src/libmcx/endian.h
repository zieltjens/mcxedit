/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2025 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#ifndef LIBMCX_ENDIAN_H
#define LIBMCX_ENDIAN_H	1

#include <libmcx/common.h>

/* Mostly copied from Linux using:
 * $ grep HAVE_EFFICIENT_UNALIGNED_ACCESS arch/.../Kconfig
 */
#if defined(__i386__) || defined(__x86_64__) ||\
	defined(__aarch64__) || defined(__riscv__)
#define MAY_UNALIGNED_ACCESS 1
#endif

#if !defined(BYTE_ORDER) || !defined(BIG_ENDIAN) || !defined(LITTLE_ENDIAN)
#if  defined(BYTE_ORDER) ||  defined(BIG_ENDIAN) || defined(LITTLE_ENDIAN)
#error "BYTE_ORDER, BIG_ENDIAN, LITTLE_ENDIAN should all be defined or undefined."
#endif
#define BYTE_ORDER	__BYTE_ORDER__
#define BIG_ENDIAN	__ORDER_BIG_ENDIAN__
#define LITTLE_ENDIAN	__ORDER_LITTLE_ENDIAN__
#endif

#define bswap16(x)	(u16)__builtin_bswap16((u16)x)
#define bswap32(x)	(u32)__builtin_bswap32((u32)x)
#define bswap64(x)	(u64)__builtin_bswap64((u64)x)

#if BYTE_ORDER == LITTLE_ENDIAN
#define le16_to_host(x)	((__force u16)(le16)(x))
#define le32_to_host(x)	((__force u32)(le32)(x))
#define le64_to_host(x)	((__force u64)(le64)(x))
#define host_to_le16(x)	((__force le16)(u16)(x))
#define host_to_le32(x)	((__force le32)(u32)(x))
#define host_to_le64(x)	((__force le64)(u64)(x))
#define be16_to_host(x)	(bswap16((__force u16)(be16)(x)))
#define be32_to_host(x)	(bswap32((__force u32)(be32)(x)))
#define be64_to_host(x)	(bswap64((__force u64)(be64)(x)))
#define host_to_be16(x)	((__force be16)bswap16(x))
#define host_to_be32(x)	((__force be32)bswap32(x))
#define host_to_be64(x)	((__force be64)bswap64(x))
#elif BYTE_ORDER == BIG_ENDIAN
#define le16_to_host(x)	(bswap16((__force u16)(le16)(x)))
#define le32_to_host(x)	(bswap32((__force u32)(le32)(x)))
#define le64_to_host(x)	(bswap64((__force u64)(le64)(x)))
#define host_to_le16(x)	((__force le16)bswap16((x)))
#define host_to_le32(x)	((__force le32)bswap32((x)))
#define host_to_le64(x)	((__force le64)bswap64((x)))
#define be16_to_host(x)	((__force u16)(be16)(x))
#define be32_to_host(x)	((__force u32)(be32)(x))
#define be64_to_host(x)	((__force u64)(be64)(x))
#define host_to_be16(x)	((__force be16)(u16)(x))
#define host_to_be32(x)	((__force be32)(u32)(x))
#define host_to_be64(x)	((__force be64)(u64)(x))
#else
#error "Machine architecture unsupported! Expected either big-endian or little-endian."
#endif

#define unaligned_read(ptr) __extension__ ({				\
		const struct { typeof(*(ptr)) _val; } __packed *_v;	\
		_v = (typeof(_v))(ptr);					\
		_v->_val;						\
	})

#define unaligned_write(ptr, val) do {					\
		struct { typeof(*(ptr)) _val; } __packed *_v;		\
		_v = (typeof(_v))(ptr);					\
		_v->_val = (val);					\
	} while (0)

static inline u16 unaligned_read_le16(const void *buf)
{
	return le16_to_host(unaligned_read((le16 *)buf));
}

static inline u32 unaligned_read_le32(const void *buf)
{
	return le32_to_host(unaligned_read((le32 *)buf));
}

static inline u64 unaligned_read_le64(const void *buf)
{
	return le64_to_host(unaligned_read((le64 *)buf));
}

static inline u16 unaligned_read_be16(const void *buf)
{
	return be16_to_host(unaligned_read((be16 *)buf));
}

static inline u32 unaligned_read_be32(const void *buf)
{
	return be32_to_host(unaligned_read((be32 *)buf));
}

static inline u64 unaligned_read_be64(const void *buf)
{
	return be64_to_host(unaligned_read((be64 *)buf));
}

static inline void unaligned_write_le16(void *buf, u16 val)
{
	unaligned_write((le16 *)buf, host_to_le16(val));
}

static inline void unaligned_write_le32(void *buf, u32 val)
{
	unaligned_write((le32 *)buf, host_to_le32(val));
}

static inline void unaligned_write_le64(void *buf, u64 val)
{
	unaligned_write((le64 *)buf, host_to_le64(val));
}

static inline void unaligned_write_be16(void *buf, u16 val)
{
	unaligned_write((be16 *)buf, host_to_be16(val));
}

static inline void unaligned_write_be32(void *buf, u32 val)
{
	unaligned_write((be32 *)buf, host_to_be32(val));
}

static inline void unaligned_write_be64(void *buf, u64 val)
{
	unaligned_write((be64 *)buf, host_to_be64(val));
}

#endif /* LIBMCX_ENDIAN_H */
