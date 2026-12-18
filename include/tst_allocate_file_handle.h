// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2020 Linaro Limited. All rights reserved.
 * Author: Viresh Kumar <viresh.kumar@linaro.org>
 */

#ifndef TST_ALLOCATE_FILE_HANDLE_H__
#define TST_ALLOCATE_FILE_HANDLE_H__

#define _GNU_SOURCE
#include "tst_test.h"
#include "lapi/fcntl.h"
#include "tst_buffers.h"

/* Returns a valid pointer on success, NULL on errors */
static inline struct file_handle *
tst_allocate_file_handle(int dfd, const char *pathname)
{
	long ret;
	struct file_handle fh = {}, *fhp;
	int mount_id;

	/*
	 * Make an initial call to name_to_handle_at() to discover the size
	 * required for the file handle.
	 */
	ret = name_to_handle_at(dfd, pathname, &fh, &mount_id, 0);
	if (ret != -1 || errno != EOVERFLOW) {
		tst_res(TFAIL | TERRNO,
			"name_to_handle_at() should fail with EOVERFLOW");
		return NULL;
	}

	/* Valid file handle */
	fhp = tst_alloc(sizeof(*fhp) + fh.handle_bytes);
	fhp->handle_type = fh.handle_type;
	fhp->handle_bytes = fh.handle_bytes;

	return fhp;
}

#endif /* TST_ALLOCATE_FILE_HANDLE_H__ */
