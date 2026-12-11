/* SPDX-License-Identifier: BSD-2-Clause
 * SPDX-FileCopyrightText: ©2026 Quinn Zieltjens <zieltjens@pigeonware.org>
 */
#include "utest/test.h"
#include <libmcx/error.h>
#include <libmcx/nbt.h>

static u8 nbtdat[0x1000];
static const size_t nbtdatmax = sizeof(nbtdat);
static struct nbt_cache cache;

static inline ssize_t t(ssize_t n)
{
	if (n < 0)
		testmsg("wrapped error: %s\n", mcx_strerror(-n));
	return n;
}

static int _nbt_taglen_list_of_lists(void)
{
	size_t n = 0;
	n += t(nbt_addkey_list(nbtdat+n, nbtdatmax-n, "list", NBT_LIST, 3));
	n += t(nbt_addkey_list(nbtdat+n, nbtdatmax-n, NULL, NBT_COMPOUND, 1));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, "Hi!", "sloink"));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, "Hi2!", "sloink2"));
	n += t(nbt_addkey_end(nbtdat+n, nbtdatmax-n));
	n += t(nbt_addkey_list(nbtdat+n, nbtdatmax-n, NULL, NBT_STR, 4));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, NULL, "World"));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, NULL, "Hello"));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, NULL, "Haha"));
	n += t(nbt_addkey_str(nbtdat+n, nbtdatmax-n, NULL, "UwU"));
	n += t(nbt_addkey_list(nbtdat+n, nbtdatmax-n, NULL, NBT_F64, 1));
	n += t(nbt_addkey_f64(nbtdat+n, nbtdatmax-n, NULL, 0.5f));

	ssize_t result = nbt_taglen(nbtdat, n, 0, &cache);
	if (result < 0)
		testmsg("%s\n", mcx_strerror(-result));
	if (result != n)
		testmsg("expected: %lld, acquired: %lld\n",
			(llong)n, (llong)result);
	return !(result == n);
}
static int nbt_taglen_list_of_lists(void)
{
	int res = 0;
	nbt_platform = NBT_JAVA;
	testlog((res |= _nbt_taglen_list_of_lists()), "Java\n");
	nbt_platform = NBT_BEDROCK;
	testlog((res |= _nbt_taglen_list_of_lists()), "Bedrock\n");
	return res;
}
test_register(nbt_taglen_list_of_lists);

static int _nbt_taglen_value(void)
{
	size_t n = 0;
	n += t(nbt_addkey_s32(nbtdat+n, nbtdatmax-n, "value", 0x50505050));
	ssize_t result = nbt_taglen(nbtdat, n, 0, &cache);
	if (result < 0)
		testmsg("%s\n", mcx_strerror(-result));
	if (result != n)
		testmsg("expected: %lld, acquired: %lld\n",
			(llong)n, (llong)result);
	return !(result == n);
}
static int nbt_taglen_value(void)
{
	int res = 0;
	nbt_platform = NBT_JAVA;
	testlog((res |= _nbt_taglen_value()), "Java\n");
	nbt_platform = NBT_BEDROCK;
	testlog((res |= _nbt_taglen_value()), "Bedrock\n");
	return res;
}
test_register(nbt_taglen_value);

static int _nbt_taglen_array(void)
{
	s32 arr[32] = {0x50505050, 0x50505050, 0x50505050, 0, 0, /* ... */ };
	size_t n = 0;
	n += t(nbt_addkey_arr_s32(nbtdat+n, nbtdatmax-n, "array", arr, 32));
	ssize_t result = nbt_taglen(nbtdat, n, 0, &cache);
	if (result < 0)
		testmsg("%s\n", mcx_strerror(-result));
	if (result != n)
		testmsg("expected: %lld, acquired: %lld\n",
			(llong)n, (llong)result);
	return !(result == n);
}
static int nbt_taglen_array(void)
{
	int res = 0;
	nbt_platform = NBT_JAVA;
	testlog((res |= _nbt_taglen_array()), "Java\n");
	nbt_platform = NBT_BEDROCK;
	testlog((res |= _nbt_taglen_array()), "Bedrock\n");
	return res;
}
test_register(nbt_taglen_array);

static int _nbt_taglen_compound(void)
{
	size_t n = 0;
	n += t(nbt_addkey_compound(nbtdat+n, nbtdatmax-n, "root"));
	n += t(nbt_addkey_end(nbtdat+n, nbtdatmax-n));
	ssize_t result = nbt_taglen(nbtdat, n, 0, &cache);
	if (result < 0)
		testmsg("%s\n", mcx_strerror(-result));
	if (result != n)
		testmsg("expected: %lld, acquired: %lld\n",
			(llong)result, (llong)n);
	return !(result == n);
}
static int nbt_taglen_compound(void)
{
	int res = 0;
	nbt_platform = NBT_JAVA;
	testlog((res |= _nbt_taglen_compound()), "Java\n");
	nbt_platform = NBT_BEDROCK;
	testlog((res |= _nbt_taglen_compound()), "Bedrock\n");
	return res;
}
test_register(nbt_taglen_compound);
