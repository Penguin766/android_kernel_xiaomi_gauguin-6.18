// SPDX-License-Identifier: GPL-2.0-only
/*
 * UFS_IOCTL_QUERY, the msm UFS SCSI ioctl that reads device descriptors,
 * attributes and flags. Read only.
 */

#include <linux/slab.h>
#include <linux/uaccess.h>
#include <scsi/scsi_device.h>
#include <scsi/scsi_host.h>
#include <uapi/scsi/ufs/ioctl.h>
#include <ufs/ufshcd.h>
#include "ufshcd-priv.h"

static int ufshcd_query_read_desc(struct ufs_hba *hba, u8 idn, u8 lun,
				  u8 *desc, int *len)
{
	u8 index;

	switch (idn) {
	case QUERY_DESC_IDN_DEVICE:
	case QUERY_DESC_IDN_CONFIGURATION:
	case QUERY_DESC_IDN_INTERCONNECT:
	case QUERY_DESC_IDN_GEOMETRY:
	case QUERY_DESC_IDN_POWER:
		index = 0;
		break;
	case QUERY_DESC_IDN_UNIT:
		if (!ufs_is_valid_unit_desc_lun(&hba->dev_info, lun))
			return -EINVAL;
		index = lun;
		break;
	default:
		return -EINVAL;
	}

	return ufshcd_query_descriptor_retry(hba, UPIU_QUERY_OPCODE_READ_DESC,
					     idn, index, 0, desc, len);
}

static int ufshcd_query_read_attr(struct ufs_hba *hba, u8 idn, u8 lun,
				  u32 *attr)
{
	u8 index;

	switch (idn) {
	case QUERY_ATTR_IDN_BOOT_LU_EN:
	case QUERY_ATTR_IDN_POWER_MODE:
	case QUERY_ATTR_IDN_ACTIVE_ICC_LVL:
	case QUERY_ATTR_IDN_OOO_DATA_EN:
	case QUERY_ATTR_IDN_BKOPS_STATUS:
	case QUERY_ATTR_IDN_PURGE_STATUS:
	case QUERY_ATTR_IDN_MAX_DATA_IN:
	case QUERY_ATTR_IDN_MAX_DATA_OUT:
	case QUERY_ATTR_IDN_REF_CLK_FREQ:
	case QUERY_ATTR_IDN_CONF_DESC_LOCK:
	case QUERY_ATTR_IDN_MAX_NUM_OF_RTT:
	case QUERY_ATTR_IDN_EE_CONTROL:
	case QUERY_ATTR_IDN_EE_STATUS:
	case QUERY_ATTR_IDN_SECONDS_PASSED:
		index = 0;
		break;
	case QUERY_ATTR_IDN_DYN_CAP_NEEDED:
	case QUERY_ATTR_IDN_CORR_PRG_BLK_NUM:
		index = lun;
		break;
	default:
		return -EINVAL;
	}

	return ufshcd_query_attr_retry(hba, UPIU_QUERY_OPCODE_READ_ATTR, idn,
				       index, 0, attr);
}

static int ufshcd_query_read_flag(struct ufs_hba *hba, u8 idn, bool *flag)
{
	switch (idn) {
	case QUERY_FLAG_IDN_FDEVICEINIT:
	case QUERY_FLAG_IDN_PERMANENT_WPE:
	case QUERY_FLAG_IDN_PWR_ON_WPE:
	case QUERY_FLAG_IDN_BKOPS_EN:
	case QUERY_FLAG_IDN_PURGE_ENABLE:
	case QUERY_FLAG_IDN_FPHYRESOURCEREMOVAL:
	case QUERY_FLAG_IDN_BUSY_RTC:
		break;
	default:
		return -EINVAL;
	}

	return ufshcd_query_flag_retry(hba, UPIU_QUERY_OPCODE_READ_FLAG, idn,
				       0, flag);
}

static int ufshcd_query_ioctl(struct ufs_hba *hba, u8 lun, void __user *arg)
{
	struct ufs_ioctl_query_data data;
	u8 *desc = NULL;
	void *out;
	bool flag;
	u32 attr;
	int len;
	int ret;

	if (copy_from_user(&data, arg, sizeof(data)))
		return -EFAULT;

	switch (data.opcode) {
	case UPIU_QUERY_OPCODE_READ_DESC:
		len = min_t(int, QUERY_DESC_MAX_SIZE, data.buf_size);
		desc = kzalloc(QUERY_DESC_MAX_SIZE, GFP_KERNEL);
		if (!desc)
			return -ENOMEM;
		ret = ufshcd_query_read_desc(hba, data.idn, lun, desc, &len);
		data.buf_size = min_t(int, data.buf_size, len);
		out = desc;
		break;
	case UPIU_QUERY_OPCODE_READ_ATTR:
		ret = ufshcd_query_read_attr(hba, data.idn, lun, &attr);
		data.buf_size = sizeof(attr);
		out = &attr;
		break;
	case UPIU_QUERY_OPCODE_READ_FLAG:
		ret = ufshcd_query_read_flag(hba, data.idn, &flag);
		data.buf_size = 1;
		out = &flag;
		break;
	default:
		return -EINVAL;
	}

	if (ret)
		goto out;

	if (copy_to_user(arg, &data, sizeof(data)) ||
	    copy_to_user(arg + sizeof(data), out, data.buf_size))
		ret = -EFAULT;
out:
	kfree(desc);
	return ret;
}

int ufshcd_ioctl(struct scsi_device *sdev, unsigned int cmd, void __user *arg)
{
	struct ufs_hba *hba = shost_priv(sdev->host);
	int ret;

	if (cmd != UFS_IOCTL_QUERY)
		return -ENOIOCTLCMD;
	if (!arg)
		return -EINVAL;

	ufshcd_rpm_get_sync(hba);
	ret = ufshcd_query_ioctl(hba, ufshcd_scsi_to_upiu_lun(sdev->lun), arg);
	ufshcd_rpm_put_sync(hba);

	return ret;
}
