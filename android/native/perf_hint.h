// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
/* Report the CPU time of one game-thread frame (excluding time blocked on vsync/GPU) and the frame budget. Both in ns.
 * Creates the ADPF session on the calling thread at the first call; does nothing where the API does not exist. */
void NZP_PerfHint_Frame(int64_t work_ns,int64_t target_ns);
int NZP_PerfHint_Active(void);
