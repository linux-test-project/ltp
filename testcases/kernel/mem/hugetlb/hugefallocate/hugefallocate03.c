// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2026 Pavithra <pavrampu@linux.ibm.com>
 */

/*\
 * Stress test :manpage:`fallocate(2)`. This test starts three threads:
 *
 * - Thread one will continually punch/fill holes via :manpage:`fallocate(2)`.
 * - Thread two will continually fault in those same pages.
 * - Thread three will continually :manpage:`mmap(2)` / :manpage:`munmap(2)` that page range.
 *
 * Requires root to mount hugetlbfs.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <sys/mount.h>
#include <limits.h>
#include <sys/param.h>
#include <sys/types.h>
#include <pthread.h>
#include <signal.h>
#include <setjmp.h>
#include <time.h>

#include "tse_hugetlb.h"
#include "lapi/fallocate.h"
#include "tst_safe_pthread.h"

#define MNTPOINT "hugetlbfs/"
#define MAX_PAGES_TO_USE 100
#define FALLOCATE_ITERATIONS 100000

static int fd = -1;
static unsigned long max_hpages;
static long hpage_size;
static void *thread_fallocate(void *arg)
{
	int i, err;
	long tpage;

	(void)arg;

	for (i = 0; i < FALLOCATE_ITERATIONS && tst_remaining_runtime(); i++) {
		tpage = ((long long)random()) % (max_hpages);
		err = fallocate(fd,
				FALLOC_FL_PUNCH_HOLE | FALLOC_FL_KEEP_SIZE,
				tpage * hpage_size, hpage_size);
		if (err) {
			tst_res(TFAIL | TERRNO, "fallocate(PUNCH_HOLE) failed at page %ld", tpage);
			return NULL;
		}
		err = fallocate(fd, 0, tpage * hpage_size, hpage_size);
		if (err) {
			tst_res(TFAIL | TERRNO, "fallocate(fill) failed at page %ld", tpage);
			return NULL;
		}
	}
	return NULL;
}

static volatile int run;
static sigjmp_buf fault_jmp;

static void sigbus_handler(int signum LTP_ATTRIBUTE_UNUSED)
{
	siglongjmp(fault_jmp, 1);
}

static void *thread_fault(void *arg)
{
	long tpage;
	char foo;
	void *addr;
	struct sigaction sa = {
		.sa_handler = sigbus_handler,
	};
	struct sigaction old_sa;

	(void)arg;

	SAFE_SIGACTION(SIGBUS, &sa, &old_sa);

	addr = SAFE_MMAP(NULL, max_hpages * hpage_size,
			PROT_READ | PROT_WRITE, MAP_SHARED,
			fd, 0);

	while (run) {
		tpage = ((long long)random()) % (max_hpages);

		if (sigsetjmp(fault_jmp, 1) == 0) {
			foo = *((char *)(addr + (tpage * hpage_size)));
			*((volatile char *)(addr + (tpage * hpage_size))) = foo;
		}
	}

	SAFE_MUNMAP(addr, max_hpages * hpage_size);

	/* fault_jmp is no longer valid once this thread exits */
	SAFE_SIGACTION(SIGBUS, &old_sa, NULL);

	return NULL;
}

static void *thread_mmap_munmap(void *arg)
{
	void *addr;

	(void)arg;

	while (run) {
		addr = mmap(NULL, max_hpages * hpage_size,
				PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		if (addr != MAP_FAILED)
			SAFE_MUNMAP(addr, max_hpages * hpage_size);
	}

	return NULL;
}

static void run_test(void)
{
	int err;
	long nr_hpages_free;
	unsigned long free_before, free_after;
	unsigned long rsvd_before, rsvd_after;
	pthread_t falloc_th, fault_th, mmap_munmap_th;

	fd = tst_creat_unlinked(MNTPOINT, 0, 0600);

	unsigned int seed = (unsigned int)getpid() * time(NULL);

	srandom(seed);
	tst_res(TINFO, "Seed = %u", seed);
	nr_hpages_free = SAFE_READ_MEMINFO(MEMINFO_HPAGE_FREE);
	if (!tst_hugepages || !nr_hpages_free)
		tst_brk(TCONF, "No huge pages available");

	max_hpages = MIN(nr_hpages_free, MAX_PAGES_TO_USE);
	free_before = nr_hpages_free;
	rsvd_before = SAFE_READ_MEMINFO(MEMINFO_HPAGE_RSVD);

	/* First preallocate file with max_hpages pages */
	err = fallocate(fd, 0, 0, hpage_size * max_hpages);
	if (err) {
		if (errno == EOPNOTSUPP)
			tst_brk(TCONF, "fallocate() Operation is not supported");
		tst_brk(TBROK | TERRNO, "fallocate() failed to preallocate");
	}

	free_after = SAFE_READ_MEMINFO(MEMINFO_HPAGE_FREE);
	if (free_before - free_after != max_hpages) {
		tst_brk(TBROK, "fallocate did not preallocate %lu huge pages",
				max_hpages);
	}

	run = 1;

	SAFE_PTHREAD_CREATE(&falloc_th, NULL, thread_fallocate, NULL);

	SAFE_PTHREAD_CREATE(&fault_th, NULL, thread_fault, NULL);

	SAFE_PTHREAD_CREATE(&mmap_munmap_th, NULL, thread_mmap_munmap, NULL);

	SAFE_PTHREAD_JOIN(falloc_th, NULL);

	run = 0;

	SAFE_PTHREAD_JOIN(fault_th, NULL);

	SAFE_PTHREAD_JOIN(mmap_munmap_th, NULL);

	SAFE_CLOSE(fd);

	free_after = SAFE_READ_MEMINFO(MEMINFO_HPAGE_FREE);
	rsvd_after = SAFE_READ_MEMINFO(MEMINFO_HPAGE_RSVD);

	TST_EXP_EQ_LU(free_after, free_before);
	TST_EXP_EQ_LU(rsvd_after, rsvd_before);
}

static void setup(void)
{
	hpage_size = tst_get_hugepage_size();
}

static void cleanup(void)
{
	if (fd != -1)
		SAFE_CLOSE(fd);
}

static struct tst_test test = {
	.needs_root = 1,
	.mntpoint = MNTPOINT,
	.needs_hugetlbfs = 1,
	.needs_tmpdir = 1,
	.setup = setup,
	.cleanup = cleanup,
	.test_all = run_test,
	.runtime = 60,
	.hugepages = {MAX_PAGES_TO_USE, TST_REQUEST},
};
