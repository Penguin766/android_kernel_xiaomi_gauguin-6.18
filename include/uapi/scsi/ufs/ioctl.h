/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note */
#ifndef _UAPI_SCSI_UFS_IOCTL_H
#define _UAPI_SCSI_UFS_IOCTL_H

#include <linux/types.h>

/* SCSI ioctl on a UFS LU: query the device (struct ufs_ioctl_query_data) */
#define UFS_IOCTL_QUERY			0x5388

/**
 * struct ufs_ioctl_query_data - UFS_IOCTL_QUERY argument
 * @opcode: UPIU_QUERY_OPCODE_READ_{DESC,ATTR,FLAG}
 * @idn: descriptor, attribute or flag IDN
 * @buf_size: size of @buffer; set to the size read on return
 * @buffer: the data read
 */
struct ufs_ioctl_query_data {
	__u32 opcode;
	__u8 idn;
	__u16 buf_size;
	__u8 buffer[];
};

#endif /* _UAPI_SCSI_UFS_IOCTL_H */
