// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2026 Xuewen Wang <wangxuewen@kylinos.cn>
 */

/*\
 * Verify that :manpage:`cachestat(2)` only reveals page cache statistics for
 * files the calling process has write access to, owns, or has open for
 * writing.
 *
 * This is a test for the permission check implemented in
 * 5f537664e705 ("cachestat: fix page cache statistics permission checking")
 *
 * Before the fix, :manpage:`cachestat(2)` could be used to query page cache
 * statistics of arbitrary readable files, which leaks information about the
 * file access patterns of other users. Since v6.14 the call fails with EPERM
 * unless one of these applies:
 *
 * - the file descriptor was open for writing
 * - the caller owns the file
 * - the caller has write permission to the file
 *
 * The descriptor for the write-access case is opened while the child is
 * still root, so that it refers to a file the unprivileged caller could
 * not open for writing.
 *
 * [Algorithm]
 *
 * - fork a child which opens a test file with the open flags of the test
 *   case, then drops all privileges to an unassigned uid and gid
 * - the child calls :manpage:`cachestat(2)` on the file descriptor
 * - the call either succeeds, or fails with EPERM if the descriptor is not
 *   open for writing and the child neither owns the file nor has write
 *   permission to it
 */

#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "tst_test.h"
#include "tst_uid.h"
#include "cachestat.h"

#define FILE_RDWR   "cachestat05_rw"
#define FILE_OWNED  "cachestat05_owned"
#define FILE_RDONLY "cachestat05_ro"

static uid_t uid;
static gid_t gid;
static struct cachestat *cs;
static struct cachestat_range *cs_range;

static struct tcase {
	const char *file;
	int open_flags;
	int exp_errno;
	const char *desc;
} tcases[] = {
	{FILE_RDONLY, O_RDWR, 0, "descriptor open for writing"},
	{FILE_OWNED, O_RDONLY, 0, "file owned by the caller"},
	{FILE_RDWR, O_RDONLY, 0, "file writable by the caller"},
	{FILE_RDONLY, O_RDONLY, EPERM, "file read-only for the caller"},
};

static void verify_cachestat(unsigned int n)
{
	struct tcase *tc = &tcases[n];
	int fd;

	if (SAFE_FORK())
		return;

	fd = SAFE_OPEN(tc->file, tc->open_flags);

	SAFE_SETGROUPS(0, NULL);
	SAFE_SETGID(gid);
	SAFE_SETUID(uid);

	if (tc->exp_errno) {
		TST_EXP_FAIL(cachestat(fd, cs_range, cs, 0), tc->exp_errno,
			     "%s", tc->desc);
	} else {
		TST_EXP_PASS(cachestat(fd, cs_range, cs, 0), "%s", tc->desc);
		print_cachestat(cs);
	}

	SAFE_CLOSE(fd);
}

static void setup(void)
{
	int fd;

	uid = tst_get_free_uid(0);
	gid = tst_get_free_gid(0);

	umask(0);

	/* len == 0 queries the whole file */
	cs_range->off = 0;
	cs_range->len = 0;

	fd = SAFE_OPEN(FILE_RDWR, O_CREAT | O_RDWR, 0666);
	SAFE_CLOSE(fd);

	fd = SAFE_OPEN(FILE_OWNED, O_CREAT | O_RDWR, 0400);
	SAFE_CLOSE(fd);
	SAFE_CHOWN(FILE_OWNED, uid, -1);

	fd = SAFE_OPEN(FILE_RDONLY, O_CREAT | O_RDONLY, 0444);
	SAFE_CLOSE(fd);
}

static struct tst_test test = {
	.setup = setup,
	.test = verify_cachestat,
	.tcnt = ARRAY_SIZE(tcases),
	.needs_root = 1,
	.forks_child = 1,
	.needs_tmpdir = 1,
	.bufs = (struct tst_buffers []) {
		{&cs, .size = sizeof(struct cachestat)},
		{&cs_range, .size = sizeof(struct cachestat_range)},
		{}
	},
	.tags = (const struct tst_tag[]) {
		{"linux-git", "5f537664e705"},
		{}
	},
};
