// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2015 Cui Bixuan <cuibixuan@huawei.com>
 * Copyright (c) Linux Test Project, 2016-2022
 */

#ifndef LAPI_SCHED_H__
#define LAPI_SCHED_H__

#include <sched.h>
#include <unistd.h>
#include <stdint.h>
#include <inttypes.h>
#include "config.h"
#include "lapi/syscalls.h"

#ifndef SCHED_ATTR_SIZE_VER0
# ifndef HAVE_STRUCT_SCHED_ATTR
struct sched_attr {
	uint32_t size;

	uint32_t sched_policy;
	uint64_t sched_flags;

	/* SCHED_NORMAL, SCHED_BATCH */
	int32_t sched_nice;

	/* SCHED_FIFO, SCHED_RR */
	uint32_t sched_priority;

	/* SCHED_DEADLINE (nsec) */
	uint64_t sched_runtime;
	uint64_t sched_deadline;
	uint64_t sched_period;
};
# endif
# define SCHED_ATTR_SIZE_VER0 48	/* sizeof first published struct */
#endif

#ifndef HAVE_SCHED_SETATTR
static inline int sched_setattr(pid_t pid, struct sched_attr *attr,
				unsigned int flags)
{
	return syscall(__NR_sched_setattr, pid, attr, flags);
}
#endif

#ifndef HAVE_SCHED_GETATTR
static inline int sched_getattr(pid_t pid, struct sched_attr *attr,
				unsigned int size, unsigned int flags)
{
	return syscall(__NR_sched_getattr, pid, attr, size, flags);
}
#endif

struct clone_args_minimal {
	uint64_t __attribute__((aligned(8))) flags;
	uint64_t __attribute__((aligned(8))) pidfd;
	uint64_t __attribute__((aligned(8))) child_tid;
	uint64_t __attribute__((aligned(8))) parent_tid;
	uint64_t __attribute__((aligned(8))) exit_signal;
	uint64_t __attribute__((aligned(8))) stack;
	uint64_t __attribute__((aligned(8))) stack_size;
	uint64_t __attribute__((aligned(8))) tls;
};

#ifndef HAVE_STRUCT_CLONE_ARGS
struct clone_args {
	uint64_t __attribute__((aligned(8))) flags;
	uint64_t __attribute__((aligned(8))) pidfd;
	uint64_t __attribute__((aligned(8))) child_tid;
	uint64_t __attribute__((aligned(8))) parent_tid;
	uint64_t __attribute__((aligned(8))) exit_signal;
	uint64_t __attribute__((aligned(8))) stack;
	uint64_t __attribute__((aligned(8))) stack_size;
	uint64_t __attribute__((aligned(8))) tls;
	uint64_t __attribute__((aligned(8))) set_tid;
	uint64_t __attribute__((aligned(8))) set_tid_size;
	uint64_t __attribute__((aligned(8))) cgroup;
};
#endif

static inline int ltp_clone3_raw(struct clone_args *args, size_t size)
{
	return tst_syscall(__NR_clone3, args, size);
}

#ifdef HAVE_CLONE3
static inline int ltp_clone3(struct clone_args *cl_args, size_t size,
               int (*fn)(void *), void *arg) {
	return clone3(cl_args, size, fn, arg);
}
#else
static inline int ltp_clone3(struct clone_args *cl_args LTP_ATTRIBUTE_UNUSED,
                             size_t size LTP_ATTRIBUTE_UNUSED,
                             int (*fn)(void *) LTP_ATTRIBUTE_UNUSED,
                             void *arg LTP_ATTRIBUTE_UNUSED)
{
	return -1;
}
#endif

static inline void clone3_supported_by_kernel(void)
{
	if ((tst_kvercmp(5, 3, 0)) < 0) {
		/* Check if the syscall is backported on an older kernel */
		tst_syscall(__NR_clone3, NULL, 0);
	}
}

#ifndef HAVE_GETCPU
static inline int getcpu(unsigned *cpu, unsigned *node)
{
	return tst_syscall(__NR_getcpu, cpu, node, NULL);
}
#endif

#ifndef HAVE_SCHED_GETCPU
static inline int sched_getcpu(void)
{
	unsigned int cpu;
	int ret = getcpu(&cpu, NULL);

	return ret == 0 ? (int)cpu : ret;
}
#endif

#ifndef SCHED_DEADLINE
# define SCHED_DEADLINE	6
#endif

#ifndef CLONE_VM
# define CLONE_VM	0x00000100
#endif

#ifndef CLONE_FS
# define CLONE_FS	0x00000200
#endif

#ifndef CLONE_PIDFD
# define CLONE_PIDFD	0x00001000
#endif

#ifndef CLONE_NEWNS
# define CLONE_NEWNS	0x00020000
#endif

#ifndef CLONE_SYSVSEM
# define CLONE_SYSVSEM	0x00040000
#endif

#ifndef CLONE_NEWCGROUP
# define CLONE_NEWCGROUP	0x02000000
#endif

#ifndef CLONE_NEWUTS
# define CLONE_NEWUTS		0x04000000
#endif

#ifndef CLONE_NEWIPC
#  define CLONE_NEWIPC		0x08000000
#endif

#ifndef CLONE_NEWUSER
#  define CLONE_NEWUSER		0x10000000
#endif

#ifndef CLONE_NEWPID
#  define CLONE_NEWPID		0x20000000
#endif

#ifndef CLONE_NEWNET
# define CLONE_NEWNET		0x40000000
#endif

#ifndef CLONE_IO
# define CLONE_IO		0x80000000
#endif

#ifndef CLONE_NEWTIME
# define CLONE_NEWTIME		0x00000080
#endif

#ifndef CLONE_INTO_CGROUP
# define CLONE_INTO_CGROUP 0x200000000ULL
#endif

static inline int safe_sched_setattr(const char *file, const int lineno,
				     pid_t pid, struct sched_attr *attr,
				     unsigned int flags)
{
	int ret;

	ret = tst_syscall(__NR_sched_setattr, pid, attr, flags);

	if (ret == -1) {
		if (attr) {
			tst_brk_(file, lineno, TBROK | TERRNO,
				"sched_setattr(%i, {size=%u, policy=%u}, %u) failed",
				pid, attr->size, attr->sched_policy, flags);
		} else {
			tst_brk_(file, lineno, TBROK | TERRNO,
				"sched_setattr(%i, NULL, %u) failed", pid, flags);
		}
	}

	return ret;
}

/**
 * SAFE_SCHED_SETATTR() - Safe wrapper for sched_setattr().
 * @pid: Target process or thread ID (0 for caller).
 * @attr: Pointer to a sched_attr structure.
 * @flags: Flags modifying the scheduling behavior.
 *
 * Calls sched_setattr() via tst_syscall(). Reports TCONF if unavailable,
 * otherwise breaks the test with TBROK | TERRNO on failure.
 *
 * Return: Zero on success.
 */
#define SAFE_SCHED_SETATTR(pid, attr, flags)\
	safe_sched_setattr(__FILE__, __LINE__, (pid), (attr), (flags))

#endif /* LAPI_SCHED_H__ */
