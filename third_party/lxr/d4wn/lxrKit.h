/* D4WN ERROR KIT: LXR-02 kits (.SND) as lane parameters.
 * Based on the LXR-02 firmware, Copyright (C) 2012-2026 Erica Synths, modified for D4WN (2026).
 * SPDX-License-Identifier: GPL-3.0-only (see NOTICE.md in this folder) */
#pragma once
#include "lxrVoice.h"
#ifdef __cplusplus
extern "C" {
#endif
#define LXR_KIT_PARAMS 247     /* after the 8 name bytes */
#define LXR_KIT_TRACKS 7       /* DRUM 1-3, SNARE, CYMBAL, CLOSED HAT, OPEN HAT */
int  lxr_kitTrackType (int track);
const char* lxr_kitTrackName (int track);
void lxr_kitTrack (const uint8_t* par, int track, int out[LP_NPARAM]);
#ifdef __cplusplus
}
#endif
