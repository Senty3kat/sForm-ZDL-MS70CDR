/* Generated from manifest.json. Do not edit by hand. */
#ifndef SFORM_PARAMS_H
#define SFORM_PARAMS_H

#define SFORM_PARAM_COUNT 9

#define SFORM_WAVE_INDEX 0
#define SFORM_WAVE_SLOT 5
#define SFORM_WAVE_TYPE_KNOB 1
#define SFORM_WAVE_UI_MIN 0
#define SFORM_WAVE_UI_MAX 6
#define SFORM_WAVE_UI_DEFAULT 0
#define SFORM_WAVE_AUDIO_MIN 0.0f
#define SFORM_WAVE_AUDIO_MAX 1.0f
#define SFORM_WAVE_DEFAULT_NORM 0.0f

#define SFORM_RATE_INDEX 1
#define SFORM_RATE_SLOT 6
#define SFORM_RATE_TYPE_KNOB 1
#define SFORM_RATE_UI_MIN 0
#define SFORM_RATE_UI_MAX 126
#define SFORM_RATE_UI_DEFAULT 9
#define SFORM_RATE_AUDIO_MIN 0.0f
#define SFORM_RATE_AUDIO_MAX 1.0f
#define SFORM_RATE_DEFAULT_NORM 0.0714285714f

#define SFORM_MULT_INDEX 2
#define SFORM_MULT_SLOT 7
#define SFORM_MULT_TYPE_KNOB 1
#define SFORM_MULT_UI_MIN 0
#define SFORM_MULT_UI_MAX 12
#define SFORM_MULT_UI_DEFAULT 6
#define SFORM_MULT_AUDIO_MIN 0.0f
#define SFORM_MULT_AUDIO_MAX 1.0f
#define SFORM_MULT_DEFAULT_NORM 0.5f

#define SFORM_SKEW_INDEX 3
#define SFORM_SKEW_SLOT 8
#define SFORM_SKEW_TYPE_KNOB 1
#define SFORM_SKEW_UI_MIN 0
#define SFORM_SKEW_UI_MAX 100
#define SFORM_SKEW_UI_DEFAULT 50
#define SFORM_SKEW_AUDIO_MIN 0.0f
#define SFORM_SKEW_AUDIO_MAX 1.0f
#define SFORM_SKEW_DEFAULT_NORM 0.5f

#define SFORM_CURVE_INDEX 4
#define SFORM_CURVE_SLOT 9
#define SFORM_CURVE_TYPE_KNOB 1
#define SFORM_CURVE_UI_MIN 0
#define SFORM_CURVE_UI_MAX 100
#define SFORM_CURVE_UI_DEFAULT 50
#define SFORM_CURVE_AUDIO_MIN 0.0f
#define SFORM_CURVE_AUDIO_MAX 1.0f
#define SFORM_CURVE_DEFAULT_NORM 0.5f

#define SFORM_SMOOTH_INDEX 5
#define SFORM_SMOOTH_SLOT 10
#define SFORM_SMOOTH_TYPE_KNOB 1
#define SFORM_SMOOTH_UI_MIN 0
#define SFORM_SMOOTH_UI_MAX 100
#define SFORM_SMOOTH_UI_DEFAULT 0
#define SFORM_SMOOTH_AUDIO_MIN 0.0f
#define SFORM_SMOOTH_AUDIO_MAX 1.0f
#define SFORM_SMOOTH_DEFAULT_NORM 0.0f

#define SFORM_OUT_INDEX 6
#define SFORM_OUT_SLOT 11
#define SFORM_OUT_TYPE_KNOB 1
#define SFORM_OUT_UI_MIN 0
#define SFORM_OUT_UI_MAX 4
#define SFORM_OUT_UI_DEFAULT 0
#define SFORM_OUT_AUDIO_MIN 0.0f
#define SFORM_OUT_AUDIO_MAX 1.0f
#define SFORM_OUT_DEFAULT_NORM 0.0f

#define SFORM_DEPTH_INDEX 7
#define SFORM_DEPTH_SLOT 12
#define SFORM_DEPTH_TYPE_KNOB 1
#define SFORM_DEPTH_UI_MIN 0
#define SFORM_DEPTH_UI_MAX 100
#define SFORM_DEPTH_UI_DEFAULT 100
#define SFORM_DEPTH_AUDIO_MIN 0.0f
#define SFORM_DEPTH_AUDIO_MAX 1.0f
#define SFORM_DEPTH_DEFAULT_NORM 1.0f

#define SFORM_NOTE_INDEX 8
#define SFORM_NOTE_SLOT 13
#define SFORM_NOTE_TYPE_KNOB 1
#define SFORM_NOTE_UI_MIN 0
#define SFORM_NOTE_UI_MAX 100
#define SFORM_NOTE_UI_DEFAULT 0
#define SFORM_NOTE_AUDIO_MIN 0.0f
#define SFORM_NOTE_AUDIO_MAX 1.0f
#define SFORM_NOTE_DEFAULT_NORM 0.0f
int ZDL_GetLabel_0(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "Sine";
    else if (value <= 1u) s = "Tri";
    else if (value <= 2u) s = "SawUp";
    else if (value <= 3u) s = "SawDn";
    else if (value <= 4u) s = "Squar";
    else if (value <= 5u) s = "S&H";
    else s = "Drift";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}
int ZDL_GetLabel_2(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "x.01";
    else if (value <= 1u) s = "x.02";
    else if (value <= 2u) s = "x.05";
    else if (value <= 3u) s = "x0.1";
    else if (value <= 4u) s = "x0.2";
    else if (value <= 5u) s = "x0.5";
    else if (value <= 6u) s = "x1";
    else if (value <= 7u) s = "x2";
    else if (value <= 8u) s = "x5";
    else if (value <= 9u) s = "x10";
    else if (value <= 10u) s = "x20";
    else if (value <= 11u) s = "x50";
    else s = "x100";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}
int ZDL_GetLabel_6(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "Drone";
    else if (value <= 1u) s = "DrnSt";
    else if (value <= 2u) s = "Mem";
    else if (value <= 3u) s = "Dr+M";
    else s = "DS+M";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}

#endif /* SFORM_PARAMS_H */
