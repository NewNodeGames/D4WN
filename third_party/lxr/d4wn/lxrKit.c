/* D4WN ERROR KIT: an LXR-02 kit (.SND: 8 name bytes, then the firmware's 247 sound parameters, as
 * presetManager.c writes them) as the parameters of seven D4WN lanes: DRUM 1-3, SNARE, CYMBAL, CLOSED HAT,
 * OPEN HAT. Each lane is one voice; an LFO or velocity modulation goes to the lane of the voice it modulates.
 * Based on the LXR-02 firmware, Copyright (C) 2012-2026 Erica Synths, modified for D4WN (2026).
 * SPDX-License-Identifier: GPL-3.0-only (see NOTICE.md in this folder) */
#include "lxrKit.h"
#include "lxrModTargets.h"

/* the kit parameter of each LP_ for the six voices (-1: the voice has none) */
static const int16_t voicePar[6][LP_VOL + 1] = {
#define DRUMV(n, WAVE) { PAR_COARSE##n, PAR_FINE##n, WAVE, PAR_PWM_##n, PAR_VELOA##n, PAR_VELOD##n, PAR_VOL_SLOPE##n, -1, \
	PAR_MOD_EG##n, PAR_PITCH_SLOPE##n, PAR_MODAMNT##n, PAR_FMAMNT##n, PAR_FM_FREQ##n, PAR_MOD_WAVE_DRUM##n, PAR_MIX_MOD_##n, \
	-1, -1, -1, -1, -1, PAR_TRANS##n##_WAVE, PAR_TRANS##n##_VOL, PAR_TRANS##n##_FREQ, PAR_FILTER_FREQ_##n, PAR_RESO_##n, \
	PAR_FILTER_TYPE_##n, PAR_FILTER_DRIVE_##n, PAR_DRIVE##n, PAR_VOICE_DECIMATION##n, PAR_VOL##n }
	DRUMV (1, PAR_OSC_WAVE_DRUM1), DRUMV (2, PAR_OSC_WAVE_DRUM2), DRUMV (3, PAR_OSC_WAVE_DRUM3),
#undef DRUMV
	{ PAR_COARSE4, PAR_FINE4, PAR_OSC_WAVE_SNARE, PAR_PWM_4, PAR_VELOA4, PAR_VELOD4, PAR_VOL_SLOPE4, PAR_REPEAT4,
	  PAR_MOD_EG4, PAR_PITCH_SLOPE4, PAR_MODAMNT4, -1, -1, -1, -1, -1, -1, -1, PAR_NOISE_FREQ1, PAR_MIX1,
	  PAR_TRANS4_WAVE, PAR_TRANS4_VOL, PAR_TRANS4_FREQ, PAR_FILTER_FREQ_4, PAR_RESO_4, PAR_FILTER_TYPE_4, PAR_FILTER_DRIVE_4,
	  PAR_SNARE_DISTORTION, PAR_VOICE_DECIMATION4, PAR_VOL4 },
	{ PAR_COARSE5, PAR_FINE5, PAR_WAVE1_CYM, PAR_PWM_5, PAR_VELOA5, PAR_VELOD5, PAR_VOL_SLOPE5, PAR_REPEAT5,
	  -1, -1, -1, PAR_MOD_OSC_GAIN1_CYM, PAR_MOD_OSC_F1_CYM, PAR_WAVE2_CYM, -1, PAR_MOD_OSC_GAIN2_CYM, PAR_MOD_OSC_F2_CYM,
	  PAR_WAVE3_CYM, -1, -1, PAR_TRANS5_WAVE, PAR_TRANS5_VOL, PAR_TRANS5_FREQ, PAR_FILTER_FREQ_5, PAR_RESO_5, PAR_FILTER_TYPE_5,
	  PAR_FILTER_DRIVE_5, PAR_CYMBAL_DISTORTION, PAR_VOICE_DECIMATION5, PAR_VOL5 },
	{ PAR_COARSE6, PAR_FINE6, PAR_WAVE1_HH, PAR_PWM_6, PAR_VELOA6, PAR_VELOD6_CLOSED, PAR_VOL_SLOPE6, -1,
	  -1, -1, -1, PAR_MOD_OSC_GAIN1, PAR_MOD_OSC_F1, PAR_WAVE2_HH, -1, PAR_MOD_OSC_GAIN2, PAR_MOD_OSC_F2,
	  PAR_WAVE3_HH, -1, -1, PAR_TRANS6_WAVE, PAR_TRANS6_VOL, PAR_TRANS6_FREQ, PAR_FILTER_FREQ_6, PAR_RESO_6, PAR_FILTER_TYPE_6,
	  PAR_FILTER_DRIVE_6, PAR_HAT_DISTORTION, PAR_VOICE_DECIMATION6, PAR_VOL6 },
};

int lxr_kitTrackType (int track) { return track < 3 ? LXR_DRUM : track == 3 ? LXR_SNARE : track == 4 ? LXR_CYMBAL : LXR_HAT; }
const char* lxr_kitTrackName (int track)
{
	static const char* n[LXR_KIT_TRACKS] = { "DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYMBAL", "CL HAT", "OP HAT" };
	return (track >= 0 && track < LXR_KIT_TRACKS) ? n[track] : "";
}

/* a kit parameter as (voice, LP_); 0 if no voice parameter of ours */
static int findPar (int par, int* voice, int* lp)
{
	if (par == PAR_VELOD6_OPEN) { *voice = 5; *lp = LP_DECAY; return 1; }
	for (int v = 0; v < 6; ++v)
		for (int l = 0; l <= LP_VOL; ++l)
			if (voicePar[v][l] == par) { *voice = v; *lp = l; return 1; }
	return 0;
}

static int get (const uint8_t* par, int i) { return (i >= 0 && i < LXR_KIT_PARAMS) ? (par[i] & 0x7f) : 0; }

void lxr_kitTrack (const uint8_t* par, int track, int out[LP_NPARAM])
{
	const int voice = track < 6 ? track : 5;
	for (int l = 0; l < LP_NPARAM; ++l) out[l] = -1;
	for (int l = 0; l <= LP_VOL; ++l) if (voicePar[voice][l] >= 0) out[l] = get (par, voicePar[voice][l]);
	if (track == 6) out[LP_DECAY] = get (par, PAR_VELOD6_OPEN);
	if (out[LP_DECIM] == 0 && get (par, PAR_VOICE_DECIMATION_ALL) == 0) out[LP_DECIM] = 127;   /* an old kit without the value */
	out[LP_VELOVOL] = get (par, PAR_VOLUME_MOD_ON_OFF1 + voice);
	out[LP_LFODEST] = 0;
	out[LP_VELDEST] = 0;

	/* velocity modulation: this voice's, if it aims at one of its own parameters */
	{
		const int t = get (par, PAR_VEL_DEST_1 + voice);
		int tv, lp;
		if (t > 0 && t < LXR_NMODTARGETS && findPar (lxrModTargets[t], &tv, &lp) && tv == voice
		    && ! (voice == 5 && lp == LP_DECAY && lxrModTargets[t] != (track == 6 ? PAR_VELOD6_OPEN : PAR_VELOD6_CLOSED)))
		{
			out[LP_VELDEST] = lp + 1;
			out[LP_VELAMT] = get (par, PAR_VELO_MOD_AMT_1 + voice);
		}
	}
	/* the LFO that modulates this voice (its own first, else another voice's aimed here) */
	for (int pass = 0; pass < 2 && out[LP_LFODEST] == 0; ++pass)
		for (int l = 0; l < 6; ++l)
		{
			if ((pass == 0) != (l == voice)) continue;
			const int t = get (par, PAR_TARGET_LFO1 + l);
			int tv, lp;
			if (t <= 0 || t >= LXR_NMODTARGETS || ! findPar (lxrModTargets[t], &tv, &lp) || tv != voice) continue;
			if (get (par, PAR_AMOUNT_LFO1 + l) == 0) continue;
			out[LP_LFODEST] = lp + 1;
			out[LP_LFOAMT] = get (par, PAR_AMOUNT_LFO1 + l);
			out[LP_LFOFREQ] = get (par, PAR_FREQ_LFO1 + l);
			out[LP_LFOWAVE] = get (par, PAR_WAVE_LFO1 + l);
			out[LP_LFOSYNC] = get (par, PAR_SYNC_LFO1 + l);
			out[LP_LFORETRIG] = get (par, PAR_RETRIGGER_LFO1 + l) != 0;
			out[LP_LFOOFFSET] = get (par, PAR_OFFSET_LFO1 + l);
			break;
		}
}
