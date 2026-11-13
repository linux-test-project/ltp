/*
 *   Copyright (c) 2012 Fujitsu Ltd.
 *   Author: Wanlong Gao <gaowanlong@cn.fujitsu.com>
 *
 *   This program is free software;  you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY;  without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 *   the GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program;  if not, write to the Free Software
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "lapi/cpuset.h"

#include <stdlib.h>
#include <unistd.h>
#include "test.h"
#include "lapi/sched.h"
#include "tso_safe_macros.h"
#include "tso_safe_file_ops.h"
#include "tso_safe_stdio.h"

long tst_ncpus(void)
{
	long ncpus = -1;
#ifdef _SC_NPROCESSORS_ONLN
	ncpus = SAFE_SYSCONF(NULL, _SC_NPROCESSORS_ONLN);
#else
	tst_brkm(TBROK, NULL, "could not determine number of CPUs online");
#endif
	return ncpus;
}

long tst_ncpus_conf(void)
{
	long ncpus_conf = -1;
#ifdef _SC_NPROCESSORS_CONF
	ncpus_conf = SAFE_SYSCONF(NULL, _SC_NPROCESSORS_CONF);
#else
	tst_brkm(TBROK, NULL, "could not determine number of CPUs configured");
#endif
	return ncpus_conf;
}

#define KERNEL_MAX "/sys/devices/system/cpu/kernel_max"

long tst_ncpus_max(void)
{
	long ncpus_max = -1;
	struct stat buf;

	/* sched_getaffinity() and sched_setaffinity() cares about number of
	 * possible CPUs the OS or hardware can support, which can be larger
	 * than what sysconf(_SC_NPROCESSORS_CONF) currently provides
	 * (by enumarating /sys/devices/system/cpu/cpu* entries).
	 *
	 *  Use /sys/devices/system/cpu/kernel_max, if available. This
	 *  represents NR_CPUS-1, a compile time option which specifies
	 *  "maximum number of CPUs which this kernel will support".
	 *  This should provide cpu mask size large enough for any purposes. */
	if (stat(KERNEL_MAX, &buf) == 0) {
		SAFE_FILE_SCANF(NULL, KERNEL_MAX, "%ld", &ncpus_max);
		/* this is maximum CPU index allowed by the kernel
		 * configuration, so # of cpus allowed by config is +1 */
		ncpus_max++;
	} else {
		/* fall back to _SC_NPROCESSORS_CONF */
		ncpus_max = tst_ncpus_conf();
	}
	return ncpus_max;
}

long tst_ncpus_available(void)
{
#ifdef CPU_COUNT_S
	long ncpus = tst_ncpus_max();
	size_t cpusz = CPU_ALLOC_SIZE(ncpus);
	cpu_set_t *cpus = CPU_ALLOC(ncpus);

	if (!cpus)
		tst_brkm(TBROK | TERRNO, NULL, "CPU_ALLOC(%zu)", cpusz);

	if (sched_getaffinity(0, cpusz, cpus)) {
		tst_resm(TWARN | TERRNO, "sched_getaffinity(0, %zu, %zx)",
			cpusz, (size_t)cpus);
	} else {
		ncpus = CPU_COUNT_S(cpusz, cpus);
	}
	CPU_FREE(cpus);

	return ncpus;
#else
	return tst_ncpus();
#endif
}

long tst_ncpus_global(void)
{
	FILE *fp = SAFE_FOPEN(NULL, "/proc/stat", "r");
	char line[BUFSIZ];
	long count = 0;

	while (fgets(line, sizeof(line), fp)) {
		if (line[0] == 'c' && line[1] == 'p' && line[2] == 'u' &&
		    line[3] >= '0' && line[3] <= '9')
			count++;
	}

	if (ferror(fp))
		tst_brkm(TBROK | TERRNO, NULL, "fgets(/proc/stat)");

	SAFE_FCLOSE(NULL, fp);

	if (!count)
		tst_brkm(TBROK, NULL, "No online CPUs found in /proc/stat");

	return count;
}

const char *tst_cpu_vendor(void)
{
	static char cpu_vendor[16];
	int ret;

	if (cpu_vendor[0])
		return cpu_vendor;

	ret = FILE_LINES_SCANF(NULL, "/proc/cpuinfo", "vendor_id : %15s", cpu_vendor);
	if (ret)
		strcpy(cpu_vendor, "Unknown");

	tst_resm(TDEBUG, "CPU vendor '%s'", cpu_vendor);

	return cpu_vendor;
}

void tst_bind_to_cpu(int cpu)
{
	size_t mask_size;
	cpu_set_t *mask;

	tst_resm(TINFO, "Binding test process to CPU %d", cpu);

	mask = CPU_ALLOC(cpu + 1);
	if (!mask)
		tst_brkm(TBROK | TERRNO, NULL, "CPU_ALLOC() failed");

	mask_size = CPU_ALLOC_SIZE(cpu + 1);
	CPU_ZERO_S(mask_size, mask);
	CPU_SET_S(cpu, mask_size, mask);

	if (sched_setaffinity(0, mask_size, mask) < 0) {
		CPU_FREE(mask);
		tst_brkm(TBROK | TERRNO, NULL, "sched_setaffinity() failed");
	}

	CPU_FREE(mask);
}

void tst_bind_to_current_cpu(void)
{
	int cpu = sched_getcpu();

	if (cpu < 0)
		tst_brkm(TBROK | TERRNO, NULL, "sched_getcpu() failed");

	tst_bind_to_cpu(cpu);
}
