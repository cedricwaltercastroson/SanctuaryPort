; SPDX-License-Identifier: GPL-2.0-only
.code
include scalar_bridge.inc
SANC_SCALAR_BRIDGE sanc_guest_atexit, sanc_host_atexit, 1
SANC_SCALAR_BRIDGE sanc_guest_cxa_atexit, sanc_host_cxa_atexit, 3
SANC_SCALAR_BRIDGE sanc_guest_finalize, sanc_host_finalize, 1
SANC_SCALAR_BRIDGE sanc_guest_stack_fail, sanc_host_stack_fail, 0
SANC_SCALAR_BRIDGE sanc_guest_libc_exit, sanc_host_libc_exit, 1
END
