/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _CAM_LEGACY_UAPI_H_
#define _CAM_LEGACY_UAPI_H_

#include <linux/types.h>
#include <media/cam_defs.h>

#define CAM_LEGACY_COMMON_OPCODE_MAX	(CAM_COMMON_OPCODE_BASE + 0x9)
#define CAM_LEGACY_REQ_MGR_OPCODE_LAST	(CAM_LEGACY_COMMON_OPCODE_MAX + 0xf)
#define CAM_LEGACY_ISP_HW_MAX		5
#define CAM_LEGACY_FLASH_MAX_LED_TRIGGERS	3

#define CAM_SENSOR_OP_MODE_PORTRAIT	0x8002
#define CAM_SENSOR_OP_MODE_FACEUNLOCK	0x8006

struct cam_legacy_csiphy_info {
	__u16 lane_mask;
	__u16 lane_assign;
	__u8  csiphy_3phase;
	__u8  combo_mode;
	__u8  lane_cnt;
	__u8  secure_mode;
	__u64 settle_time;
	__u64 data_rate;
	__u32 mipi_flags;
	__u32 reserved;
} __packed;

struct cam_legacy_sensor_acquire_dev {
	__u32 session_handle;
	__u32 device_handle;
	__u32 handle_type;
	__u32 reserved;
	__u64 info_handle;
	__u32 operation_mode;
} __packed;

struct cam_legacy_flash_query_cap_info {
	__u32 slot_info;
	__u32 max_current_flash[CAM_LEGACY_FLASH_MAX_LED_TRIGGERS];
	__u32 max_duration_flash[CAM_LEGACY_FLASH_MAX_LED_TRIGGERS];
	__u32 max_current_torch[CAM_LEGACY_FLASH_MAX_LED_TRIGGERS];
} __packed;

struct cam_legacy_flash_set_on_off {
	__u32 count;
	__u8  opcode;
	__u8  cmd_type;
	__u16 reserved;
	__u32 led_current_ma[CAM_LEGACY_FLASH_MAX_LED_TRIGGERS];
} __packed;

struct cam_legacy_flash_set_rer {
	__u32 count;
	__u8  opcode;
	__u8  cmd_type;
	__u16 num_iteration;
	__u32 led_on_delay_ms;
	__u32 led_off_delay_ms;
	__u32 led_current_ma[CAM_LEGACY_FLASH_MAX_LED_TRIGGERS];
} __packed;

/* Opcodes defined past CAM_COMMON_OPCODE_MAX moved up by one with CAM_QUERY_CAP_V2. */
static inline __u32 cam_legacy_req_mgr_opcode(__u32 op)
{
	if (IS_ENABLED(CONFIG_SPECTRA_LEGACY_UAPI) &&
	    op > CAM_LEGACY_COMMON_OPCODE_MAX &&
	    op <= CAM_LEGACY_REQ_MGR_OPCODE_LAST)
		return op + 1;
	return op;
}

static inline __u32 cam_legacy_sensor_opcode(__u32 op)
{
	if (IS_ENABLED(CONFIG_SPECTRA_LEGACY_UAPI) &&
	    op == CAM_LEGACY_COMMON_OPCODE_MAX + 1)
		return op + 1;
	return op;
}

#endif /* _CAM_LEGACY_UAPI_H_ */
