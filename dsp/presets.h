/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
/* The factory programs (made by tools/make_presets.py): INIT and ten of our own. */
#pragma once
#include "dr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name, *category; } dr_preset_t;
extern const dr_preset_t DR_PRESETS[];
extern const int DR_NPRESETS;                 /* INIT PATCH + three SIGNATURE sounds */
extern const dr_preset_t DR_LEGACY[];                /* the old bank (Legacy folder, MPC, tests) */
extern const int DR_NLEGACY;
void dr_legacy_values(int i, float *v);
void dr_preset_values(int i, float *v);   /* all DR_NPARAM values of program i (INIT's for what it does not set) */

#ifdef __cplusplus
}
#endif
