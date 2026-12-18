// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2017 FUJITSU LIMITED. All rights reserved.
 * Copyright (c) Linux Test Project, 2017-2026
 * Author: Guangwen Feng <fenggw-fnst@cn.fujitsu.com>
 */

/*\
 * Regression test for a crash caused by memcg function reentrant on buggy
 * kernel.  When doing rmdir(), a pending signal can interrupt the execution and
 * lead to cgroup_clear_css_refs() being entered repeatedly, this results in a
 * BUG_ON().
 */

#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/mount.h>
#include "tst_test.h"
#include "tst_cgroup.h"

#define MIN_SIGCOUNT 25000

static volatile int sigcounter;
static struct tst_cg_group *test_cg;
static pid_t ppid;

static void sighandler(int sig LTP_ATTRIBUTE_UNUSED)
{
	sigcounter++;
}

static void do_child(void)
{
	while (getppid() == ppid)
		SAFE_KILL(ppid, SIGUSR1);

	exit(0);
}

static void do_test(void)
{
	pid_t cpid;

	SAFE_SIGNAL(SIGUSR1, sighandler);
	ppid = getpid();

	cpid = SAFE_FORK();
	if (cpid == 0)
		do_child();

	sigcounter = 0;

	while (sigcounter < 2 * MIN_SIGCOUNT) {
		if (!tst_remaining_runtime())
			break;

		test_cg = tst_cg_group_mk(tst_cg, "test");

		if (test_cg)
			test_cg = tst_cg_group_rm(test_cg);
	}

	if (sigcounter < MIN_SIGCOUNT)
		tst_res(TWARN, "Test exited too early");

	SAFE_KILL(cpid, SIGKILL);
	SAFE_WAIT(NULL);

	tst_res(TPASS, "Bug not reproduced");
}

static void setup(void)
{
	struct tst_cg_opts opts;

	memset(&opts, 0, sizeof(opts));

	tst_cg_require("memory", &opts);
	tst_cg_init();
	if (TST_CG_VER(tst_cg, "memory") != TST_CG_V1)
		SAFE_CG_PRINT(tst_cg, "cgroup.subtree_control", "+memory");
}

static void cleanup(void)
{
	if (test_cg)
		test_cg = tst_cg_group_rm(test_cg);

	tst_cg_cleanup();
}

static struct tst_test test = {
	.needs_root = 1,
	.forks_child = 1,
	.setup = setup,
	.cleanup = cleanup,
	.test_all = do_test,
	.min_cpus = 2,
	.runtime = 30,
};
