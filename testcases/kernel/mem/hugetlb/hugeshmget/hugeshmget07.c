// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) 2005-2006 David Gibson & Adam Litke, IBM Corporation.
 * Copyright (c) 2026 Pavithra <pavrampu@linux.ibm.com>
 */

/*\
 * Test :manpage:`shmget(2)` shared memory segment with hugepages.
 *
 * A hugepage-backed shared memory segment is created and attached to
 * the process address space. The test reads one hugepage at a time
 * from ``/dev/zero`` directly into the shared memory region,
 * verifying that each read delivers the full hugepage worth of data.
 * The segment is then detached and removed.
 *
 * Requires root for :manpage:`shmget(2)` with ``SHM_HUGETLB``.
 */

#include "tst_test.h"
#include "tst_safe_sysv_ipc.h"

#define NR_HUGEPAGES 2

static int shmid = -1;
static int zero_fd = -1;
static long hpage_size;

static void setup(void)
{
	hpage_size = tst_get_hugepage_size();
	zero_fd = SAFE_OPEN("/dev/zero", O_RDONLY);
}

static void cleanup(void)
{
	if (shmid >= 0)
		SAFE_SHMCTL(shmid, IPC_RMID, NULL);

	if (zero_fd != -1)
		SAFE_CLOSE(zero_fd);
}

static void run_test(void)
{
	size_t i;
	size_t size = hpage_size * NR_HUGEPAGES;
	char *shmaddr;

	shmid = SAFE_SHMGET(IPC_PRIVATE, size, SHM_HUGETLB | SHM_R | SHM_W);

	shmaddr = SAFE_SHMAT(shmid, 0, SHM_RND);
	tst_res(TINFO, "shmaddr: %p", shmaddr);

	for (i = 0; i < size; i += hpage_size) {
		TST_EXP_VAL(read(zero_fd, shmaddr + i, hpage_size),
			(ssize_t)hpage_size);
	}

	SAFE_SHMDT(shmaddr);
	SAFE_SHMCTL(shmid, IPC_RMID, NULL);
}

static struct tst_test test = {
	.needs_root = 1,
	.setup = setup,
	.cleanup = cleanup,
	.test_all = run_test,
	.hugepages = {NR_HUGEPAGES, TST_NEEDS},
};
