// SPDX-License-Identifier: GPL-2.0-only
/* Scalar guest ABI signatures; host aliases never enter the import table. */
#define pad_init sanc_host_pad_pad_init
#define pad_open sanc_host_pad_pad_open
#define pad_close sanc_host_pad_pad_close
#define pad_read_state sanc_host_pad_pad_read_state
#define pad_read sanc_host_pad_pad_read
#define pad_info sanc_host_pad_pad_info
#define pad_vibration sanc_host_pad_pad_vibration
#define pad_ok_handle sanc_host_pad_pad_ok_handle
#define pad_ok_handle_flag sanc_host_pad_pad_ok_handle_flag
#define pad_light_bar sanc_host_pad_pad_light_bar
