# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2009, Cisco Systems Inc.
# Ngie Cooper, July 2009

top_srcdir		?= ../../../../..

LTPLIBS = hugetlb
LTPLDLIBS = -lltphugetlb

hugefallocate03: CFLAGS+=-pthread

include $(top_srcdir)/include/mk/testcases.mk
include $(top_srcdir)/include/mk/generic_leaf_target.mk

