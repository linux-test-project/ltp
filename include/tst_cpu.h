/* SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (c) 2015-2016 Cyril Hrubis <chrubis@suse.cz>
 */

#ifndef TST_CPU_H__
#define TST_CPU_H__

long tst_ncpus(void);
long tst_ncpus_conf(void);
long tst_ncpus_max(void);
long tst_ncpus_available(void);

/**
 * tst_ncpus_global() - Returns the global online CPU count.
 *
 * Return: The global online CPU count reported by /proc/stat, independent of
 * the calling thread's affinity.
 */
long tst_ncpus_global(void);

/**
 * tst_cpu_vendor() - Returns CPU vendor.
 *
 * Return: A CPU vendor e.g. "GenuineIntel" or "AuthenticAMD".
 */
const char *tst_cpu_vendor(void);

#define VIRT_ANY	0	/* catch-all argument for tst_is_virt() */
#define VIRT_XEN	1	/* xen dom0/domU */
#define VIRT_KVM	2	/* only default virtual CPU */
#define VIRT_IBMZ	3	/* ibm system z */
#define VIRT_IBMZ_LPAR	4	/* ibm system z lpar */
#define VIRT_IBMZ_ZVM	5	/* ibm system z zvm */
#define VIRT_HYPERV	6	/* Microsoft Hyper-V */
#define VIRT_OTHER	0xffff	/* unrecognized hypervisor */

int tst_is_virt(int virt_type);

/**
 * tst_bind_to_cpu() - Pin calling process to the specified CPU.
 * @cpu: CPU index to bind to.
 */
void tst_bind_to_cpu(int cpu);

/**
 * tst_bind_to_current_cpu() - Pin calling process to the current CPU.
 */
void tst_bind_to_current_cpu(void);

#endif	/* TST_CPU_H__ */
