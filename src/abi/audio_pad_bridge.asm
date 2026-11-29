; SPDX-License-Identifier: GPL-2.0-only
.code
include scalar_bridge.inc
include audio_exports.inc
; Pad read imports preserve guest entry stack for optional UI tracing.
include pad_exports.inc
END
