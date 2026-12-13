/*
 * sform.c -- sForm: a shapeable LFO / one-oscillator mono synth, MS-70CDR.
 *
 * Made as the key source for XDuck: put sForm right before XDuck, Out = XDuck,
 * XDuck Route = sForm (or sFPan). XDuck then takes the LFO value sample by
 * sample (no detector, no envelope), so it follows the wave at any rate.
 * With Out = Drone / DrnSt the same oscillator is heard as a tone.
 * 9 knobs (UI value = params[slot] * 100, see manifest_pedal.json):
 *   Wave   (params[5])  - Sine Tri SawUp SawDn Square S&H Drift
 *   Rate   (params[6])  - 0.1 .. 10.0 Hz in 0.1 Hz steps (pedal shows Hz),
 *                         then the 27 note values of the stock delays (1/16 ..
 *                         1/4 x20): one LFO A cycle = that note at sForm's
 *                         BPM; Mult does not apply to them
 *   Mult   (params[7])  - x.01 .02 .05 .1 .2 .5 1 2 5 10 20 50 100
 *   Skew   (params[8])  - symmetry; duty cycle of Square (50 = square)
 *   Curve  (params[9])  - log .. linear .. exp bend of the 0..1 shape
 *   Smooth (params[10]) - output one-pole, 0 .. ~200 ms
 *   Out    (params[11]) - Drone (R = the oscillator as audio, L untouched;
 *                         on a mono-in pedal the mix is written to BOTH
 *                         outputs), DrnSt (both outputs = the oscillator),
 *                         Mem (L and R untouched; the LFO and its 180-degree
 *                         copy go to a memory box in this effect's arena,
 *                         where XDuck finds it, see ../sflink.h),
 *                         Dr+M (Drone and Mem at once), DS+M (DrnSt and Mem
 *                         at once; the box then carries the wave at full
 *                         scale, Depth stays the synth mix). No Out=XDuck
 *                         R-channel crutch: link only via the memory box.
 *   Depth  (params[12]) - 0..1: LFO depth (XDuck); for Drone / DrnSt the
 *                         mix: 0 = guitar, 50 = guitar + synth both full,
 *                         100 = synth only
 *   Note   (params[13]) - Off (Rate x Mult), C0..B6 (that pitch),
 *                         in-48 in-36 in-24 in-12 in in+12 in+24: the pitch
 *                         tracked from IN L, shifted by octaves; the synth
 *                         is gated by the input (silent when it is),
 *                         a second tracker follows IN R all the time,
 *                         poly: LOW side of the chord from IN L (not always
 *                         the exact root), no octave shift, gated like "in",
 *                         inv: LFO A runs at Rate x Mult (or the Rate note)
 *                         on low E (82.4 Hz) and inversely to the IN L pitch
 *                         above it (an octave up = half as fast).
 *
 * sForm always runs: the footswitch / LED does not switch it off. A short
 * press of the footswitch (released within 0.8 s) with sForm under the cursor
 * is a tap, timed by the switch itself (the effect's own on/off flip is
 * ignored); a longer hold (tuner / tempo screen) is not and ends the run.
 * From the 3rd tap of a run (gaps < 2 s) the BPM = taps over the run's span
 * (up to 8 taps), rounded to whole BPM like the pedal's own, written into the
 * patch TEMPO (0xC009C06C, 40..250) and published in the memory box. While the
 * pedal's tempo screen is open (overlay 0xC009DFA0 bit 0, state 0xC009DFA8 =
 * 2 or 5) the pedal taps itself; sForm only takes over its TEMPO, as for any
 * change made elsewhere (knob-1 tap, menu, patch load).
 * While the footswitch is held with sForm under the cursor (play mode) the
 * LED is lit and the caterpillar shuts its eye; released, both go dark /
 * open again (the effect's own on/off flip is ignored). Firmware data used
 * (MIDISTOMP map + our disassembly): footswitch poll word 0xC009DF7C bit 0
 * (clear = down), cursor byte 0xC009C064 + row word 0xC009D8F8 -> slot word
 * at table + 24 x row + 4 x cursor, play
 * mode, LED GPIO pin 0 through the OS bank pointer (+28 lit, +24 dark), LED
 * task's "written" bit. Those last four MOVE between the two OSes that run
 * on our pedals: MS-70CDR 2.10 and MS-50G 3.10 (MS-60B cross-flash / DialUp
 * CFW). Init picks the set by which GPIO bank-pointer slot actually holds a
 * peripheral address (0x1181DEF0 on 70CDR, 0x1181DE70 on 50G/60B).
 *
 * Two LFOs: A (the one you hear in Drone/DrnSt and publish to the box) follows
 * IN L in the "in" modes (shifted by in-48 .. in+24); B always runs at the
 * pitch of IN R, never shifted -- or of IN L when IN R carries the same
 * signal or nothing (mono patch, no jack in R). Both go to the memory box
 * (Out = Mem / Dr+M / DS+M) for effects that can use two LFOs.
 *
 * The LFO is unipolar 0..1 (a gain-like control), scaled by Depth.
 *
 * Safe-DSP: no switch (float compares only), no math lib (bit-trick
 * log2/exp2, polynomial sine, Newton reciprocals instead of divides), no
 * static arrays, tiny state in the ctx[3] arena, ctx[11]/ctx[12] shuttle kept.
 */

#include <stdint.h>

#include "../include/zoom_params.h"
#include "../include/sflink.h"
#include "sform_params.h"

#ifndef SFORM_AUDIO_FUNC
#define SFORM_AUDIO_FUNC Fx_DYN_sForm
#endif

#define SF_DO_PRAGMA(x) _Pragma(#x)
#define SF_EXPAND_PRAGMA(x) SF_DO_PRAGMA(x)
#define SF_CODE_SECTION(f) SF_EXPAND_PRAGMA(CODE_SECTION(f, ".audio"))

SF_CODE_SECTION(SFORM_AUDIO_FUNC)

#define ZDL_PTR(type, word) ((type)(uintptr_t)(word))

#define SF_MAGIC   0x73466F31u   /* 'sFo1' */
#define SF_VERSION 17u

#define SF_INV_SR      0.0000226757f     /* 1 / 44100 */
#define SF_INC_MAX     0.45351474f       /* 20 kHz / 44100 */
#define SF_SEMI        0.08333333f       /* 1/12 octave */
#define SF_TWO31       2147483648.0f
#define SF_INV_TWO31   4.656612873e-10f
#define SF_LOG2E       1.44269504f
#define SF_SMTH_X0     0.04535147f       /* 1 / (0.5 ms * 44100) */
#define SF_SMTH_OCT    0.0862f           /* 0.5 ms * 2^8.62 = ~200 ms */
#define SF_TRK_LPK     11.785f           /* 2*pi*1.3*log2(e): tracker LP at 1.3 x f0 */
#define SF_TRK_POLY    300.0f            /* poly: fixed LP fper, cutoff ~1.3*147 Hz */
#define SF_TRK_GATE    0.003f            /* -50 dB: below this the pitch is held */
#define SF_ENV_DECAY   0.9995f           /* peak followers, ~45 ms */
#define SF_TWO_PI      6.28318530718f
#ifndef SF_TEMPO_ADDR
#define SF_TEMPO_ADDR  0xC009C06Cu       /* patch TEMPO, int BPM (MS-70CDR 2.10) */
#endif
#define SF_BPM_K       330750.0f         /* 60 * 44100 / 8: BPM from an interval in blocks */
#define SF_TPH_K       3.7792895e-7f     /* 1 / (60 * 44100): tempo LFO phase step per BPM */
#define SF_COVER_OFF   0x2000u           /* arena: copy of the cover picture (blink) */
#define SF_TAP_MAX     11025u            /* 2 s: a longer gap starts a new tap run */
#define SF_TAP_MIN     220u              /* 40 ms: switch bounce, ignored */
#define SF_HOLD_MAX    4410u             /* 0.8 s: a longer press is a hold, not a tap */
#ifndef SF_FSW_ADDR                      /* shared words, overridable for the PC test */
#define SF_FSW_ADDR         0xC009DF7Cu  /* footswitch poll word, bit 0 clear = held */
#define SF_CURSOR_ADDR      0xC009C064u  /* signed byte: cursor position (view 0) */
#define SF_OVL_MASK_ADDR    0xC009DFA0u  /* bit 0: overlay 0 (tempo box) shown */
#define SF_OVL_STATE_ADDR   0xC009DFA8u  /* overlay 0 state: 2 / 5 = tempo screen */
#define SF_ROW_ADDR         0xC009D8F8u  /* row of the cursor-slot table (1 = slot 5 - cursor) */
#endif
/* Per-OS words (resolved into the state at init). 70CDR 2.10 first,
 * MS-50G 3.10 / MS-60B second (ms70cdr-addresses.md). */
#ifndef SF_GPIO_PTR_70
#define SF_GPIO_PTR_70      0x1181DEF0u  /* GPIO bank pointer slot (pin 0 = LED) */
#define SF_GPIO_PTR_50      0x1181DE70u
#define SF_CURSOR_SLOT_70   0xC00EE748u  /* word [24 x row + 4 x cursor]: slot under the cursor */
#define SF_CURSOR_SLOT_50   0xC00EECB0u
#define SF_MODE_70          0xC00EF888u  /* play mode = 0 (B14+320 / B14+328) */
#define SF_MODE_50          0xC00EFE08u
#define SF_LED_APPLIED_70   0xC00EEB10u  /* bit 0: LED state the LED task wrote last */
#define SF_LED_APPLIED_50   0xC00EF078u
#define SF_UI_EVENT_70      0xC00EF9D8u  /* the UI task's event */
#define SF_UI_EVENT_50      0xC00EFF64u
#define SF_EVENT_POST_70    0xC00CBF40u  /* Event_post(event, mask) */
#define SF_EVENT_POST_50    0xC00CC680u
#endif
#ifndef SF_GPIO_OK                       /* the bank pointer must be a peripheral address */
#define SF_GPIO_OK(g) (((g) & 3u) == 0u && (g) >= 0x01C00000u && (g) < 0x01F00000u)
#endif
#define SF_E2_SR       0.0018684807f     /* 82.4 / 44100: inv mode reference (low E) */
#define SF_INV_HZ_MIN  0.0000004535f     /* 0.02 Hz / 44100: inv clamp */
#define SF_INV_HZ_MAX  0.0036281179f     /* 160 Hz / 44100 */
#define SF_PI          3.14159265359f

/* One pitch tracker: DC block, low-pass at ~1.3 x the current pitch,
 * Schmitt trigger, period = samples between rising crossings. */
typedef struct SfTrk {
    float hx, hy;    /* input DC-block state */
    float l1, l2;    /* low-pass, two one-poles */
    float envF;      /* level of the filtered signal (hysteresis) */
    float envIn;     /* level of the input (gate, synth amplitude) */
    float cnt;       /* samples since the last rising crossing */
    float per;       /* smoothed period, samples */
    float cand;      /* candidate period for a note change */
    float high;      /* Schmitt trigger state */
    float envS;      /* slow level, for attack detection */
    float fper;      /* period that sets the low-pass */
    float lastP;     /* previous raw period */
    float sumP;      /* previous sum of two raw periods */
    float peak;      /* loudest level of the current note */
    float hold;      /* poly: samples left to keep this note vs strum */
} SfTrk;

/* One LFO: phase, random-wave values, output smoothing. */
typedef struct SfOsc {
    uint32_t phase;  /* 0..2^32 = one cycle (exact at 0.01 Hz too) */
    uint32_t rng;
    float held;      /* S&H value / Drift target */
    float prev;      /* Drift start value */
    float sm;        /* smoothed output */
    float sm2;       /* smoothed 180-degree copy */
    float ru, ru2;   /* lazy curve: u^bend / u, refreshed every 4th sample */
    float lu, lu2;   /* the raw values the ratios were taken at */
    uint32_t cc;     /* lazy curve sample counter */
} SfOsc;

typedef struct SFormState {
    uint32_t magic;
    uint32_t version;
    uint32_t initialized;
    uint32_t pad;
    SfOsc osc[2];    /* LFO A (heard, IN L pitch in the "in" modes) and
                        LFO B (memory box only, IN R pitch) */
    SfTrk trk[2];    /* trackers on IN L and IN R */
    float trkGate;   /* "in" modes: synth gate, 0..1, follows IN L */
    float dcX;       /* drone DC blocker */
    float dcY;
    float pubEnvL;   /* memory box: input level and gate per channel */
    float pubEnvR;
    float pubGateL;
    float pubGateR;
    float bpm;       /* sForm's tempo */
    uint32_t clk;    /* audio blocks since init (tap timing) */
    uint32_t pressT; /* block the current press started */
    uint32_t relT;   /* block of the last release */
    float fswDown;   /* our press in progress (sForm under the cursor) */
    uint32_t tt[8];  /* press times of the run's last taps, ring */
    uint32_t nRun;   /* taps in the current run */
    int32_t gSeen;   /* patch TEMPO seen last */
    int32_t gWritten;/* patch TEMPO we wrote last */
    uint32_t taps;   /* presses counted */
    float wasMine;   /* sForm was under the cursor last block (LED driven by us) */
    float picShown;  /* picture in place: 0 open eye, 1 shut, -1 unknown */
    float useR;      /* LFO B follows IN R (1) or IN L (0) */
    float selHold;   /* blocks IN R stays chosen after it last differed */
    float dEnv, lEnv, rEnv;  /* block levels of L-R, L and R, smoothed */
    /* OS-specific words, resolved once at init (70CDR vs 50G/60B). */
    uint32_t osCursorSlot;
    uint32_t osMode;
    uint32_t osGpioPtr;
    uint32_t osLedApplied;
    uint32_t osUiEvent;
    uint32_t osEventPost;
    /* poly: decimated-sample ring write index and half-rate skip. */
    uint32_t polyW;
    float polyHpX, polyHpY;
    float tph;      /* tempo LFO phase 0..1 */
    float tsm;      /* tempo LFO previous tri, 2-tap smooth */
    float os70;     /* 1 = MS-70CDR OS (Drone = R only); 0 = 50G/60B (Drone = both) */
    SFLNeedScan nsc; /* what the other effects ask for (sflink.h) */
} SFormState;

#ifdef SFORM_PIC_WORDS
/* Blink screens back to back at sForm_Frames (open eye, shut eye), each RLE
 * encoded and padded to SFORM_PIC_WORDS words; sForm_Pic is the effect's own
 * screen picture, overwritten on a change (proven by FrogHM5). */
extern const uint32_t sForm_Frames[];
extern uint32_t sForm_Pic[];
#endif

typedef union { float f; uint32_t u; } SfBits;

SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_ui))
static inline float sf_ui(float raw, float def_ui)
{
    if (!(raw >= 0.0f && raw <= 100.0f)) return def_ui;
    if (raw <= 1.0f) return raw * 100.0f;
    return raw;
}

SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_log2))
static inline float sf_log2(float x)
{
    SfBits v;
    v.f = x;
    float e = (float)((int32_t)((v.u >> 23) & 255u) - 127);
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;
    float m = v.f;
    return e + (-0.34484843f * m + 2.02466578f) * m - 1.67487759f;
}

/* 2^x for -60 <= x <= 60. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_exp2))
static inline float sf_exp2(float x)
{
    if (x < -60.0f) x = -60.0f;
    if (x > 60.0f) x = 60.0f;
    int32_t i = (int32_t)x;
    if ((float)i > x) i -= 1;
    float f = x - (float)i;
    float p = 1.0f + f * (0.69606564f + f * (0.22449433f + f * 0.07944023f));
    SfBits v;
    v.u = ((uint32_t)(i + 127)) << 23;
    return v.f * p;
}

/* 1/x for x in [0.01, 100]: bit-trick seed, two Newton steps. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_recip))
static inline float sf_recip(float x)
{
    float r = sf_exp2(-sf_log2(x));
    r = r * (2.0f - x * r);
    r = r * (2.0f - x * r);
    return r;
}

/* 1/x for any normal positive x (log2/exp2 seed, two Newton steps). */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_recip_any))
static inline float sf_recip_any(float x)
{
    float r = sf_exp2(-sf_log2(x));
    r = r * (2.0f - x * r);
    r = r * (2.0f - x * r);
    return r;
}

/* sin(x) for x in [-pi, pi]. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_sin))
static inline float sf_sin(float x)
{
    float ax = x < 0.0f ? -x : x;
    float y = 1.2732395447f * x - 0.4052847346f * x * ax;
    float ay = y < 0.0f ? -y : y;
    return y + 0.225f * (y * ay - y);
}

/* 0.5 - 0.5*cos(2*pi*q), q in [0,1): a raised cosine, 0 at q=0, 1 at q=0.5. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_rcos))
static inline float sf_rcos(float q)
{
    float a = SF_TWO_PI * (q + 0.25f);       /* cos(t) = sin(t + pi/2) */
    if (a > SF_PI) a -= SF_TWO_PI;
    if (a > SF_PI) a -= SF_TWO_PI;
    return 0.5f - 0.5f * sf_sin(a);
}

SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_rand))
static inline float sf_rand(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    SfBits v;
    v.u = (*s >> 9) | 0x3F800000u;           /* [1,2) */
    return v.f - 1.0f;
}

SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_shape))
static inline float sf_shape(float p, float waveUi, float skew, float invS,
                             float invS1, float bend)
{
    /* Skew-warped phase: the first half of the cycle spans 0..skew. */
    float q = (p < skew) ? 0.5f * p * invS : 0.5f + 0.5f * (p - skew) * invS1;
    float u;
    if      (waveUi < 0.5f) u = sf_rcos(q);                                 /* Sine */
    else if (waveUi < 1.5f) u = (p < skew) ? p * invS : (1.0f - p) * invS1; /* Tri */
    else if (waveUi < 2.5f) u = q;                                          /* SawUp */
    else if (waveUi < 3.5f) u = 1.0f - q;                                   /* SawDn */
    else                    u = (p < skew) ? 1.0f : 0.0f;                   /* Square, duty = Skew */
    if (u > 1.0f) u = 1.0f;
    (void)bend;
    return u;                                  /* the curve: sf_osc_step */
}

/* Curve u^bend; also gives u^bend / u for the lazy samples. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_curve))
static inline float sf_curve(float u, float bend, float *ratio)
{
    if (u > 0.000001f) {
        float c = sf_exp2(bend * sf_log2(u));
        *ratio = c * sf_recip_any(u);
        return c;
    }
    *ratio = 1.0f;
    return 0.0f;
}

SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_trk_init))
static inline void sf_trk_init(SfTrk *t)
{
    t->hx = 0.0f; t->hy = 0.0f; t->l1 = 0.0f; t->l2 = 0.0f;
    t->envF = 0.0f; t->envIn = 0.0f; t->cnt = 0.0f; t->per = 200.0f;
    t->cand = 0.0f; t->high = 0.0f; t->envS = 0.0f; t->fper = 200.0f;
    t->lastP = 0.0f; t->sumP = 0.0f; t->peak = 0.0f; t->hold = 0.0f;
}

/* One sample of the tracker (pitch is only re-measured while the note is
 * strong; downward moves need a strong note, see the comments inside).
 * poly > 0.5: tonic mode — prefer the lowest strong note (chords). */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_trk_step))
static inline void sf_trk_step(SfTrk *t, float x, float aTrk, float poly)
{
    float hx = t->hx, hy = t->hy, l1 = t->l1, l2 = t->l2;
    float envF = t->envF, envIn = t->envIn, cnt = t->cnt;
    float per = t->per, cand = t->cand, high = t->high;
    float envS = t->envS, fper = t->fper;
    float lastP = t->lastP, sumP = t->sumP, peak = t->peak;
    if (t->hold > 0.5f) t->hold -= 1.0f;            /* poly strum hold, samples */

    hy = 0.9955f * (hy + x - hx);                    /* ~65 Hz HP: 60B has more lows */
    hx = x;
    l1 += aTrk * (hy - l1);
    l2 += aTrk * (l1 - l2);
    float ay = l2 < 0.0f ? -l2 : l2;
    float ax = x < 0.0f ? -x : x;
    envF  = (ay > envF)  ? ay : envF  * SF_ENV_DECAY;
    envIn = (ax > envIn) ? ax : envIn * SF_ENV_DECAY;
    /* A pick attack opens the low-pass down to ~115 Hz, so a lower new
     * note is caught by its fundamental, not by a harmonic. */
    envS += 0.00008f * (envIn - envS);
    if (envIn > 1.5f * envS + SF_TRK_GATE) {
        if (poly < 0.5f) { fper = 500.0f; cand = 0.0f; }
        envS = envIn; peak = envIn;
    }
    if (envIn > peak) peak = envIn;
    cnt += 1.0f;
    if (cnt > 4000.0f) cnt = 4000.0f;
    float hyst = 0.25f * envF;
    if (high < 0.5f && l2 > hyst) {
        high = 1.0f;
        float P = cnt;
        cnt = 0.0f;
        /* Pitch is only re-measured while the note is strong: in its tail
         * (below ~-18 dB of its peak, or near the gate) the last pitch is
         * held, so a dying note does not drag the synth down. */
        if (envIn > 0.006f && envIn > 0.12f * peak && P >= 18.0f && P <= 1400.0f) {
            float d = P - per;
            float ad = d < 0.0f ? -d : d;
            float dd = P - cand;
            float add = dd < 0.0f ? -dd : dd;
            float ds = P + lastP - sumP;
            float ads = ds < 0.0f ? -ds : ds;
            /* Upward moves are followed freely (hammer-ons, bends, up to a
             * fourth per step, an octave via the candidate). Downward moves
             * need a strong note: a string let go from the fret rings on
             * open, quieter, and must not pull the synth down (a right-hand
             * mute just stops it). In a weak tail only ~3 % down (vibrato). */
            float strong = (envIn > 0.35f * peak) ? 1.0f : 0.0f;
            float up = (P < per) ? 1.0f : 0.0f;
            float sp = P + lastP;
            if (poly > 0.5f && t->hold > 0.5f && up > 0.5f && ad > 0.08f * per) {
                cand = P;   /* strum hold: do not steal the bass note */
            } else if (ad < 0.03f * per || ((strong > 0.5f || up > 0.5f) && ad < 0.25f * per)) {
                per += 0.3f * d; cand = 0.0f; fper = per;                   /* same note */
            }
            else if (strong < 0.5f && up < 0.5f) { }                        /* weak, down: hold */
            else if (add < 0.15f * cand && (strong > 0.5f || P < per)) {
                per = P; cand = 0.0f; fper = per;                           /* new note, seen twice */
                if (poly > 0.5f) t->hold = 22050.0f;
            }
            else if (ads < 0.1f * sumP && sp <= 1400.0f && (strong > 0.5f || sp < per)) {
                per = sp; cand = 0.0f; fper = per;                          /* two crossings per period */
            }
            else cand = P;
            sumP = P + lastP;
            lastP = P;
        }
    } else if (high > 0.5f && l2 < -hyst) {
        high = 0.0f;
    }

    t->hx = hx; t->hy = hy; t->l1 = l1; t->l2 = l2;
    t->envF = envF; t->envIn = envIn; t->cnt = cnt;
    t->per = per; t->cand = cand; t->high = high;
    t->envS = envS; t->fper = fper;
    t->lastP = lastP; t->sumP = sumP; t->peak = peak;
}

/* One sample of an LFO; returns 1 when a new cycle started.
 * need2: compute the 180-degree copy (sm2). sym: Sine/Tri/Square at Skew 50
 * and Curve 50, where the copy is exactly 1 - u. lazy: slow LFO (< 100 Hz):
 * the curve u^bend is evaluated every 4th sample and its ratio u^bend/u is
 * reused in between. */
SF_DO_PRAGMA(FUNC_ALWAYS_INLINE(sf_osc_step))
static inline uint32_t sf_osc_step(SfOsc *o, uint32_t inc, float waveUi, float skew,
                                   float invS, float invS1, float bend, float aSm,
                                   float need2, float sym, float lazy)
{
    uint32_t wrapped = 0u;
    uint32_t last = o->phase;
    o->phase += inc;
    if (o->phase < last) {                       /* wrapped: new cycle */
        wrapped = 1u;
        o->prev = o->held;
        o->held = sf_rand(&o->rng);
    }
    float p = (float)(int32_t)(o->phase >> 1) * SF_INV_TWO31;
    if (p >= 1.0f) p = 0.99999994f;
    float u, u2 = 0.0f;
    float det = (waveUi < 4.5f) ? 1.0f : 0.0f;
    if (det > 0.5f) {
        /* one copy of the shape code: pass 0 = u, pass 1 = u2 (half a cycle on) */
        int j, nj = (need2 > 0.5f && sym < 0.5f) ? 2 : 1;
        float pp = p;
        u = 0.0f;
        SF_DO_PRAGMA(UNROLL(1))
        for (j = 0; j < nj; j++) {
            float x = sf_shape(pp, waveUi, skew, invS, invS1, bend);
            if (j) u2 = x; else u = x;
            pp = p + 0.5f;
            if (pp >= 1.0f) pp -= 1.0f;
        }
        if (need2 > 0.5f && sym > 0.5f) u2 = 1.0f - u;
    } else {
        if (waveUi < 5.5f) u = o->held;                                     /* S&H */
        else {                                                              /* Drift */
            float sd = p * p * (3.0f - 2.0f * p);
            u = o->prev + sd * (o->held - o->prev);
        }
        if (u > 1.0f) u = 1.0f;
        if (!(u > 0.0f)) u = 0.0f;
    }
    if (bend != 1.0f) {
        /* one copy of the curve code for u and (if wanted) u2 */
        float hold = (lazy > 0.5f && (o->cc & 3u) != 0u) ? 1.0f : 0.0f;
        int j, nj = (det > 0.5f && need2 > 0.5f) ? 2 : 1;
        SF_DO_PRAGMA(UNROLL(1))
        for (j = 0; j < nj; j++) {
            float x = j ? u2 : u;
            float r = j ? o->ru2 : o->ru;
            float l = j ? o->lu2 : o->lu;
            float dx = x - l;
            if (dx < 0.0f) dx = -dx;
            if (hold > 0.5f && dx < 0.01f * x) { x *= r; if (x > 1.0f) x = 1.0f; }
            else { l = x; x = sf_curve(x, bend, &r); }   /* also on any jump (saw, square, S&H) */
            if (j) { u2 = x; o->ru2 = r; o->lu2 = l; } else { u = x; o->ru = r; o->lu = l; }
        }
        o->cc += 1u;
    }
    if (det < 0.5f) u2 = 1.0f - u;               /* random waves: mirror image */
    o->sm += aSm * (u - o->sm);
    if (need2 > 0.5f) o->sm2 += aSm * (u2 - o->sm2);
    return wrapped;
}

void SFORM_AUDIO_FUNC(unsigned int *ctx)
{
    float *params = ZDL_PTR(float *, ctx[1]);
    float *fxBuf  = ZDL_PTR(float *, ctx[5]);

    unsigned int *magicSrc = ZDL_PTR(unsigned int *, ctx[12]);
    unsigned int *magicDst = ZDL_PTR(unsigned int *, *(unsigned int *)ZDL_PTR(unsigned int *, ctx[11]));
    *magicDst = *magicSrc;

    volatile unsigned int *desc = ZDL_PTR(volatile unsigned int *, ctx[3]);
    if (!desc) return;
    uintptr_t base = (uintptr_t)desc[0];
    uintptr_t end  = (uintptr_t)desc[1];
    if (base == 0u || end <= base) return;
    if ((base & 3u) != 0u) return;
    if (end - base < SFL_OFFSET + (uintptr_t)sizeof(SFLink)) return;
    SFLink *box = (SFLink *)sfl_own(base);

    SFormState *st = (SFormState *)base;
    if (st->magic != SF_MAGIC || st->version != SF_VERSION || !st->initialized) {
        st->magic = SF_MAGIC;
        st->version = SF_VERSION;
        st->osc[0].phase = 0u; st->osc[0].rng = 0x2545F491u;
        st->osc[0].held = 0.5f; st->osc[0].prev = 0.5f;
        st->osc[0].sm = 0.0f; st->osc[0].sm2 = 0.0f;
        st->osc[1].phase = 0u; st->osc[1].rng = 0x6C8E9CF5u;
        st->osc[1].held = 0.5f; st->osc[1].prev = 0.5f;
        st->osc[1].sm = 0.0f; st->osc[1].sm2 = 0.0f;
        sf_trk_init(&st->trk[0]);
        sf_trk_init(&st->trk[1]);
        st->trkGate = 0.0f;
        st->dcX = 0.0f; st->dcY = 0.0f;
        st->pubEnvL = 0.0f; st->pubEnvR = 0.0f;
        st->pubGateL = 0.0f; st->pubGateR = 0.0f;
        {
            int32_t g0 = *(volatile int32_t *)(uintptr_t)SF_TEMPO_ADDR;
            st->bpm = (g0 >= 40 && g0 <= 250) ? (float)g0 : 120.0f;
            st->gSeen = g0;
        }
        st->gWritten = -1;
        st->clk = 0u; st->pressT = 0u; st->relT = 0u;
        st->fswDown = 0.0f;
        st->nRun = 0u;
        st->taps = 0u;
        st->wasMine = 0.0f;
        st->picShown = -1.0f;
        st->useR = 0.0f; st->selHold = 0.0f;
        st->dEnv = 0.0f; st->lEnv = 0.0f; st->rEnv = 0.0f;
        st->polyW = 0u; 
        st->polyHpX = 0.0f; st->polyHpY = 0.0f; st->tph = 0.0f; st->tsm = 0.0f;
        /* Which OS? The GPIO bank pointer lives in L2 BSS, which the 70CDR
         * audio code pushes +0x80. Exactly one of the two slots holds a
         * peripheral address; prefer 70CDR if both somehow look valid. */
        {
            uint32_t g70 = *(volatile uint32_t *)(uintptr_t)SF_GPIO_PTR_70;
            uint32_t g50 = *(volatile uint32_t *)(uintptr_t)SF_GPIO_PTR_50;
            float ok70 = SF_GPIO_OK(g70) ? 1.0f : 0.0f;
            float ok50 = SF_GPIO_OK(g50) ? 1.0f : 0.0f;
            float use70 = 1.0f;
            if (ok70 < 0.5f && ok50 > 0.5f) use70 = 0.0f;
            st->os70 = use70;
            if (use70 > 0.5f) {
                st->osGpioPtr    = SF_GPIO_PTR_70;
                st->osLedApplied = SF_LED_APPLIED_70;
                st->osCursorSlot = SF_CURSOR_SLOT_70;
                st->osMode       = SF_MODE_70;
                st->osUiEvent    = SF_UI_EVENT_70;
                st->osEventPost  = SF_EVENT_POST_70;
            } else {
                st->osGpioPtr    = SF_GPIO_PTR_50;
                st->osLedApplied = SF_LED_APPLIED_50;
                st->osCursorSlot = SF_CURSOR_SLOT_50;
                st->osMode       = SF_MODE_50;
                st->osUiEvent    = SF_UI_EVENT_50;
                st->osEventPost  = SF_EVENT_POST_50;
            }
        }
#ifdef SFORM_PIC_WORDS
        {   /* keep the cover (the open-eye picture) for the blink */
            uint32_t *cv = (uint32_t *)(base + SF_COVER_OFF);
            uint32_t w;
            SF_DO_PRAGMA(UNROLL(1))
            for (w = 0u; w < (uint32_t)SFORM_COVER_WORDS; w++) cv[w] = sForm_Pic[w];
        }
#endif
        st->initialized = 1u;
    }

    /* ---- tempo: the patch TEMPO, changed elsewhere, is taken over */
    volatile int32_t *gTempo = (volatile int32_t *)(uintptr_t)SF_TEMPO_ADDR;
    int32_t gNow = *gTempo;
    float gValid = (gNow >= 40 && gNow <= 250) ? 1.0f : 0.0f;
    if (gValid > 0.5f && gNow != st->gSeen) {
        st->gSeen = gNow;
        if (gNow != st->gWritten) st->bpm = (float)gNow;
    }
    /* ---- footswitch held + sForm under the cursor: LED lit, eye shut */
    {
        uint32_t fsw = *(volatile uint32_t *)(uintptr_t)SF_FSW_ADDR;
        float held = ((fsw & 1u) == 0u) ? 1.0f : 0.0f;
        int32_t cur = (int32_t)*(volatile signed char *)(uintptr_t)SF_CURSOR_ADDR;
        float mine = 0.0f;
        {
            /* the footswitch's own lookup (70CDR 0xC00ACAC8, 50G 0xC00ACBE8):
             * slot = word[table + 24 x row + 4 x cursor]. Only the detected
             * OS's table: the other one holds unrelated words there. */
            uint32_t row = *(volatile uint32_t *)(uintptr_t)SF_ROW_ADDR;
            if (cur >= 0 && cur < 6 && row < 2u) {
                uint32_t slot = *(volatile uint32_t *)(uintptr_t)(st->osCursorSlot + 24u * row + 4u * (uint32_t)cur);
                if (slot == (uint32_t)ctx[0]) mine = 1.0f;
            }
        }
        /* the pedal's tempo screen: it taps and blinks the LED itself */
        uint32_t ovl = *(volatile uint32_t *)(uintptr_t)SF_OVL_STATE_ADDR;
        float tempoScr = ((*(volatile uint32_t *)(uintptr_t)SF_OVL_MASK_ADDR & 1u) != 0u
                          && (ovl == 2u || ovl == 5u)) ? 1.0f : 0.0f;
        mine = mine * (1.0f - tempoScr);

        /* ---- taps: a short press of our footswitch */
        uint32_t now = st->clk + 1u;
        st->clk = now;
        float down = mine * held;
        if (down > 0.5f && st->fswDown < 0.5f && now - st->relT > SF_TAP_MIN) {
            st->pressT = now;                                    /* press starts */
            st->fswDown = 1.0f;
        } else if (st->fswDown > 0.5f && held < 0.5f) {
            st->fswDown = 0.0f;                                  /* released */
            st->relT = now;
            if (mine > 0.5f && now - st->pressT < SF_HOLD_MAX) {
                uint32_t t = st->pressT;
                uint32_t last = st->tt[(st->nRun - 1u) & 7u];
                if (st->nRun == 0u || t - last > SF_TAP_MAX) st->nRun = 0u;   /* new run */
                st->tt[st->nRun & 7u] = t;
                st->nRun += 1u;
                st->taps += 1u;
                if (st->nRun >= 3u) {
                    uint32_t n = (st->nRun > 8u) ? 8u : st->nRun;
                    uint32_t first = st->tt[(st->nRun - n) & 7u];
                    float bpm = SF_BPM_K * (float)(n - 1u) * sf_recip_any((float)(t - first));
                    if (bpm < 40.0f) bpm = 40.0f;
                    if (bpm > 250.0f) bpm = 250.0f;
                    int32_t bi = (int32_t)(bpm + 0.5f);
                    st->bpm = (float)bi;                         /* whole BPM, as the pedal */
                    /* tempo LFO on the beat: the press was (now - t) blocks ago */
                    st->tph = (float)(now - t) * 8.0f * SF_TPH_K * (float)bi;
                    if (st->tph >= 1.0f) st->tph = 0.0f;
                    volatile int32_t *gT = (volatile int32_t *)(uintptr_t)SF_TEMPO_ADDR;
                    int32_t gOld = *gT;
                    if (gOld >= 40 && gOld <= 250) {
                        *gT = bi;
                        st->gWritten = bi;
                        st->gSeen = bi;
                    }
                }
            } else {
                st->nRun = 0u;                                   /* a hold ends the run */
            }
        } else if (st->fswDown > 0.5f && mine < 0.5f) {
            st->fswDown = 0.0f;                                  /* screen / cursor changed */
            st->nRun = 0u;
        }

        uint32_t gpio = *(volatile uint32_t *)(uintptr_t)st->osGpioPtr;
        if (SF_GPIO_OK(gpio)) {
            if (mine > 0.5f) {
                /* every block while we own the LED: 28 = on, 24 = off */
                *(volatile uint32_t *)(uintptr_t)(gpio + ((held > 0.5f) ? 28u : 24u)) = 1u;
            } else if (st->wasMine > 0.5f) {
                /* cursor left: turn LED off, then hand back to the firmware */
                *(volatile uint32_t *)(uintptr_t)(gpio + 24u) = 1u;
                *(volatile uint32_t *)(uintptr_t)st->osLedApplied ^= 1u;
            }
        }
        st->wasMine = mine;
#ifdef SFORM_PIC_WORDS
        float shut = mine * held;
        if (shut != st->picShown) {
            /* picShown < 0 = first block: leave the cover alone (it is frame 0).
             * Copying here used to shift the normal picture. */
            if (st->picShown >= 0.0f) {
            /* shut: the one frame in .const ([len][RLE]); open: the cover,
             * copied into the arena at init (saves a second copy in the ZDL) */
            const uint32_t *src = (const uint32_t *)(base + SF_COVER_OFF);
            uint32_t nwords = SFORM_COVER_WORDS, w;
            if (shut > 0.5f) { src = sForm_Frames + 1u; nwords = (sForm_Frames[0] + 3u) >> 2; }
            if (nwords > SFORM_PIC_WORDS) nwords = SFORM_PIC_WORDS;
            SF_DO_PRAGMA(UNROLL(1))
            for (w = 0u; w < nwords; w++) sForm_Pic[w] = src[w];
            }
#ifdef SFORM_REDRAW
            /* released: nothing in the firmware redraws on a release, so ask
             * the UI task for a redraw (as MIDISTOMP's poll does) */
            if (shut < 0.5f && st->picShown > 0.5f) {
                uint32_t ev = *(volatile uint32_t *)(uintptr_t)st->osUiEvent;
                if (ev != 0u) ((void (*)(uint32_t, uint32_t))(uintptr_t)st->osEventPost)(ev, 0x40u);
            }
#endif
            st->picShown = shut;
        }
#endif
    }

    /* What the other effects read (sflink.h requests); sForm's own sound
     * needs LFO A in the Drone outputs and the L tracker in in/poly/inv. */
    uint32_t need = sfl_need_scan(ctx, &st->nsc);

    /* Rate: 0..99 = 0.1..10.0 Hz, 100..126 = note values (UI > 100 arrive
     * as UI*0.01 > 1, so read raw*100 below 1.5). */
    float rateRaw = params[SFORM_RATE_SLOT];
    float rateUi;
    if (!(rateRaw >= 0.0f && rateRaw <= 200.0f)) rateUi = (float)SFORM_RATE_UI_DEFAULT;
    else if (rateRaw < 1.5f)                     rateUi = rateRaw * 100.0f;
    else                                         rateUi = rateRaw;
    float multUi  = sf_ui(params[SFORM_MULT_SLOT],   (float)SFORM_MULT_UI_DEFAULT);
    float waveUi  = sf_ui(params[SFORM_WAVE_SLOT],   (float)SFORM_WAVE_UI_DEFAULT);
    float skewUi  = sf_ui(params[SFORM_SKEW_SLOT],   (float)SFORM_SKEW_UI_DEFAULT);
    float curveUi = sf_ui(params[SFORM_CURVE_SLOT],  (float)SFORM_CURVE_UI_DEFAULT);
    float smthUi  = sf_ui(params[SFORM_SMOOTH_SLOT], (float)SFORM_SMOOTH_UI_DEFAULT);
    float depth   = sf_ui(params[SFORM_DEPTH_SLOT],  (float)SFORM_DEPTH_UI_DEFAULT) * 0.01f;
    /* Note: 0 Off, 1..84 C0..B6, 85..91 in-48..in+24 (LFO A from IN L),
     * 92 poly (tonic of a chord), 93 inv. (Up to 1.4m: 102 positions; 101
     * arrived as 1.01, hence the raw*100 reading.) */
    float noteRaw = params[SFORM_NOTE_SLOT];
    float noteUi;
    if (!(noteRaw >= 0.0f && noteRaw <= 200.0f)) noteUi = (float)SFORM_NOTE_UI_DEFAULT;
    else if (noteRaw < 1.5f)                     noteUi = noteRaw * 100.0f;
    else                                         noteUi = noteRaw;
    float outUi   = sf_ui(params[SFORM_OUT_SLOT],    (float)SFORM_OUT_UI_DEFAULT);

    if (rateUi > 126.0f) rateUi = 126.0f;
    if (depth > 1.0f) depth = 1.0f;
    if (noteUi > 100.0f) noteUi = 100.0f;
    /* Integer knob steps arrive as UI*0.01 floats: round to the step. */
    rateUi = (float)(int32_t)(rateUi + 0.5f);
    noteUi = (float)(int32_t)(noteUi + 0.5f);

    /* Multiplier ladder (if/else on floats, never a switch). */
    float mult;
    if      (multUi < 0.5f)  mult = 0.01f;
    else if (multUi < 1.5f)  mult = 0.02f;
    else if (multUi < 2.5f)  mult = 0.05f;
    else if (multUi < 3.5f)  mult = 0.1f;
    else if (multUi < 4.5f)  mult = 0.2f;
    else if (multUi < 5.5f)  mult = 0.5f;
    else if (multUi < 6.5f)  mult = 1.0f;
    else if (multUi < 7.5f)  mult = 2.0f;
    else if (multUi < 8.5f)  mult = 5.0f;
    else if (multUi < 9.5f)  mult = 10.0f;
    else if (multUi < 10.5f) mult = 20.0f;
    else if (multUi < 11.5f) mult = 50.0f;
    else                     mult = 100.0f;

    float hz = 0.1f * (rateUi + 1.0f) * mult;
    if (rateUi > 99.5f) {
        /* Note values as in the stock delays; one cycle = the note at BPM.
         * 1/16, 1/8T, 1/16., 1/8, 1/4T, 1/8., 1/4, 1/4., then 1/4 x2 .. x20. */
        float kq = rateUi - 100.0f, perQ;                       /* cycles per quarter */
        if      (kq < 0.5f) perQ = 4.0f;
        else if (kq < 1.5f) perQ = 3.0f;
        else if (kq < 2.5f) perQ = 2.6666667f;
        else if (kq < 3.5f) perQ = 2.0f;
        else if (kq < 4.5f) perQ = 1.5f;
        else if (kq < 5.5f) perQ = 1.3333334f;
        else if (kq < 6.5f) perQ = 1.0f;
        else if (kq < 7.5f) perQ = 0.6666667f;
        else                perQ = sf_recip_any(kq - 6.0f);
        hz = st->bpm * 0.016666668f * perQ;
    }
    /* Note n (1 = C0 = MIDI 12): 440 * 2^((n + 11 - 69) / 12). */
    if (noteUi > 0.5f && noteUi < 84.5f) hz = 440.0f * sf_exp2((noteUi - 58.0f) * SF_SEMI);
    float track = (noteUi > 84.5f && noteUi < 91.5f) ? 1.0f : 0.0f;
    float poly  = (noteUi > 91.5f && noteUi < 97.5f) ? 1.0f : 0.0f;   /* p-48 .. p+12 */
    float nSlw = (noteUi > 97.5f && noteUi < 98.5f) ? 1.0f : 0.0f;
    float nMid = (noteUi > 98.5f && noteUi < 99.5f) ? 1.0f : 0.0f;
    float nFst = (noteUi > 99.5f) ? 1.0f : 0.0f;
    float inv   = (nSlw > 0.5f || nMid > 0.5f || nFst > 0.5f) ? 1.0f : 0.0f;
    float follow = (track > 0.5f || poly > 0.5f) ? 1.0f : 0.0f;

    /* Trackers (both run all the time; their periods give the rates of
     * LFO A and LFO B in the "in" / poly modes). */
    SfTrk *tL = &st->trk[0];
    SfTrk *tR = &st->trk[1];
    float aTrkL = 1.0f - sf_exp2(-SF_TRK_LPK * sf_recip_any(tL->fper));
    float aTrkR = 1.0f - sf_exp2(-SF_TRK_LPK * sf_recip_any(tR->fper));
    if (poly > 0.5f) {
        /* mild low emphasis: LP a bit under 1.3*f0 so the root wins the zero-crossing */
        aTrkL = 1.0f - sf_exp2(-0.75f * SF_TRK_LPK * sf_recip_any(tL->fper));
    }

    float oct = sf_exp2(noteUi - 89.0f);                      /* in-48 .. in+24 */
    if (poly > 0.5f) oct = sf_exp2(noteUi - 96.0f);           /* p-48 .. p+24 */

    float incF = hz * SF_INV_SR;
    if (follow > 0.5f) incF = sf_recip_any(tL->per) * oct;
    else if (inv > 0.5f) {
        /* inv: LFO = invHz * 82.4 / pitch.  invHz = (2..40 Hz) * Mult at low E.
         * Thick E -> invHz, thin E -> invHz/4. */
        float invHz = 2.0f + 0.38f * rateUi;
        if (nMid > 0.5f) invHz = invHz * 4.0f;
        if (nFst > 0.5f) invHz = invHz * 16.0f;
        incF = invHz * SF_INV_SR * tL->per * SF_E2_SR;
        if (incF < SF_INV_HZ_MIN) incF = SF_INV_HZ_MIN;
        if (incF > SF_INV_HZ_MAX) incF = SF_INV_HZ_MAX;
    }
    /* LFO B: the pitch of IN R, or of IN L when R is the same or silent. */
    float incFB = sf_recip_any((st->useR > 0.5f) ? tR->per : tL->per);
    if (incF > SF_INC_MAX) incF = SF_INC_MAX;
    if (incFB > SF_INC_MAX) incFB = SF_INC_MAX;
    /* Fixed-point phase step; int32 conversions only (no RTS helpers). */
    uint32_t inc  = ((uint32_t)(int32_t)(incF * SF_TWO31)) << 1;
    uint32_t incB = ((uint32_t)(int32_t)(incFB * SF_TWO31)) << 1;

    float skew = 0.02f + skewUi * 0.0096f;               /* 0.02 .. 0.98 */
    float invS  = sf_recip(skew);
    float invS1 = sf_recip(1.0f - skew);
    float bend = sf_exp2((curveUi - 50.0f) * 0.06f);      /* x1/8 .. x8 */
    float aSm = 1.0f;
    if (smthUi > 0.5f) {
        float x = SF_SMTH_X0 * sf_exp2(-SF_SMTH_OCT * smthUi);
        aSm = 1.0f - sf_exp2(-x * SF_LOG2E);
    }

    SfOsc *oA = &st->osc[0];
    SfOsc *oB = &st->osc[1];
    /* On-request work (one flag per block). */
    float outSyn = (outUi < 1.5f || outUi > 2.5f) ? 1.0f : 0.0f;   /* Drone, DrnSt, Dr+M, DS+M */
    float nA   = (outSyn > 0.5f || (need & (SFL_NEED_A | SFL_NEED_A180)) != 0u) ? 1.0f : 0.0f;
    float nA2  = ((need & SFL_NEED_A180) != 0u) ? 1.0f : 0.0f;
    float nBhz = ((need & (SFL_NEED_B_HZ | SFL_NEED_B | SFL_NEED_B180)) != 0u) ? 1.0f : 0.0f;
    float nB   = ((need & (SFL_NEED_B | SFL_NEED_B180)) != 0u) ? 1.0f : 0.0f;
    float nB2  = ((need & SFL_NEED_B180) != 0u) ? 1.0f : 0.0f;
    float nT   = ((need & SFL_NEED_T) != 0u) ? 1.0f : 0.0f;
    float nEnv = ((need & SFL_NEED_ENV) != 0u) ? 1.0f : 0.0f;
    float nPit = ((need & SFL_NEED_PITCH) != 0u) ? 1.0f : 0.0f;
    float nTL  = (follow > 0.5f || inv > 0.5f || nPit > 0.5f || (nBhz > 0.5f && st->useR < 0.5f)) ? 1.0f : 0.0f;
    float nTR  = (nPit > 0.5f || (nBhz > 0.5f && st->useR > 0.5f)) ? 1.0f : 0.0f;
    float sym  = (bend == 1.0f && skew > 0.4999f && skew < 0.5001f
                  && (waveUi < 1.5f || (waveUi > 3.5f && waveUi < 4.5f))) ? 1.0f : 0.0f;
    float lazyA = (incF < 0.00045351f) ? 1.0f : 0.0f;                /* < 20 Hz */
    float lazyB = (incFB < 0.00045351f) ? 1.0f : 0.0f;

    float dcX = st->dcX, dcY = st->dcY;
    float gate = st->trkGate;
    /* Drone mix: Depth 0..50 brings the synth in over the full guitar,
     * 50..100 takes the guitar out (100 = synth only). */
    float synG = 2.0f * depth;
    float dryG = 2.0f - 2.0f * depth;
    if (synG > 1.0f) synG = 1.0f;
    if (dryG > 1.0f) dryG = 1.0f;
    /* Out: 0 Drone, 1 DrnSt, 2 Mem, 3 Dr+M, 4 DS+M. */
    /* The box is always written: tempo LFO + LFO A/B stay available
     * (Out only picks what you hear and how a[] is scaled). */
    float pub   = 1.0f;
    float oDrone = (outUi < 0.5f || (outUi > 2.5f && outUi < 3.5f)) ? 1.0f : 0.0f;
    float oDrnSt = ((outUi > 0.5f && outUi < 1.5f) || outUi > 3.5f) ? 1.0f : 0.0f;
    float modK  = (outUi < 2.5f) ? depth : 1.0f;                 /* Mem: Depth; Dr+M/DS+M: full */
    /* MS-60B / 50G OS: one output jack (L). Drone writes only R, which is
     * inaudible there — write the mix to both. On MS-70CDR OS keep the
     * original stereo split: L = guitar, R = synth mix. */
    float monoOut = (st->os70 > 0.5f) ? 0.0f : 1.0f;
    uint32_t cyc = box->cycles, cycB = box->cyclesB;
    float pEnvL = st->pubEnvL, pEnvR = st->pubEnvR;
    float pGateL = st->pubGateL, pGateR = st->pubGateR;
    float sDiff = 0.0f, sL = 0.0f, sR = 0.0f;
    int i, k;
    for (i = 0; i < 8; i++) {
        float inL = fxBuf[i];
        float inR = fxBuf[i + 8];
        float dLR = inL - inR;
        sDiff += dLR < 0.0f ? -dLR : dLR;
        box->inL[i] = inL;
        box->inR[i] = inR;
        /* memory box: level and gate of each input channel */
        float pxL = inL < 0.0f ? -inL : inL;
        float pxR = inR < 0.0f ? -inR : inR;
        sL += pxL;
        sR += pxR;
        if (nEnv > 0.5f) {
            pEnvL = (pxL > pEnvL) ? pxL : pEnvL * SF_ENV_DECAY;
            pEnvR = (pxR > pEnvR) ? pxR : pEnvR * SF_ENV_DECAY;
            float poL = (pEnvL > 0.006f) ? 1.0f : ((pEnvL < 0.003f) ? 0.0f : ((pGateL > 0.5f) ? 1.0f : 0.0f));
            float poR = (pEnvR > 0.006f) ? 1.0f : ((pEnvR < 0.003f) ? 0.0f : ((pGateR > 0.5f) ? 1.0f : 0.0f));
            pGateL += ((poL > pGateL) ? 0.01f : 0.0003f) * (poL - pGateL);
            pGateR += ((poR > pGateR) ? 0.01f : 0.0003f) * (poR - pGateR);
        }

        /* ---- pitch trackers */
        /* (loops, not two calls: one copy of the code keeps the ZDL small) */
        SF_DO_PRAGMA(UNROLL(1))
        for (k = 0; k < 2; k++)
            if ((k ? nTR : nTL) > 0.5f)
                sf_trk_step(&st->trk[k], k ? inR : inL, k ? aTrkR : aTrkL, poly);


        /* ---- LFO A and LFO B */
        SF_DO_PRAGMA(UNROLL(1))
        for (k = 0; k < 2; k++) {
            if ((k ? nB : nA) > 0.5f) {
                uint32_t w = sf_osc_step(&st->osc[k], k ? incB : inc, waveUi, skew, invS, invS1, bend, aSm,
                                         k ? nB2 : nA2, sym, k ? lazyB : lazyA);
                if (k) cycB += w; else cyc += w;
            }
        }
        float sm = oA->sm, sm2 = oA->sm2;

        /* Drone: bipolar, DC-blocked (Square with Skew != 50 has DC), steady
         * level; in the "in" modes IN L sets only its pitch (held between
         * notes). */
        float bip = 2.0f * sm - 1.0f;
        dcY = 0.9986f * (dcY + bip - dcX);
        dcX = bip;
        /* "in" modes: the synth sounds only while the guitar does (gate with
         * hysteresis, ~2 ms open / ~75 ms close); fixed-pitch modes drone on. */
        float envIn = tL->envIn;
        float gOpen = (envIn > 0.006f) ? 1.0f : ((envIn < 0.003f) ? 0.0f : ((gate > 0.5f) ? 1.0f : 0.0f));
        gate += ((gOpen > gate) ? 0.01f : 0.0003f) * (gOpen - gate);
        /* Synth at a fixed ~-30 dBFS, set by ear against a clean DI guitar
         * (full scale, right for the XDuck link, screamed as a sound); in the
         * "in" modes it is gated by the guitar. */
        float amp = 0.03f * (1.0f + follow * (gate - 1.0f));
        float drone = dryG * inL + synG * amp * dcY;

        if (oDrnSt > 0.5f) {                                                    /* DrnSt, DS+M */
            fxBuf[i]     = drone;
            fxBuf[i + 8] = drone;
        } else if (oDrone > 0.5f) {                                             /* Drone, Dr+M */
            if (monoOut > 0.5f) {
                fxBuf[i]     = drone;
                fxBuf[i + 8] = drone;
            } else {
                fxBuf[i + 8] = drone;
            }
        }
        if (nT > 0.5f) {   /* tempo LFO: 1/beat, tri softened one tap toward sine */
            float tph = st->tph + st->bpm * SF_TPH_K;
            if (tph >= 1.0f) tph -= 1.0f;
            st->tph = tph;
            float tri = (tph < 0.5f) ? (tph + tph) : (2.0f - tph - tph);
            box->t[i] = 0.82f * tri + 0.18f * st->tsm;
            st->tsm = tri;
        }
        /* plain stores (cheaper than testing): values not computed stay put */
        box->a[i] = modK * sm;
        box->u[i] = sm;
        box->b[i] = modK * sm2;
        box->aB[i] = modK * oB->sm;
        box->uB[i] = oB->sm;
        box->bB[i] = modK * oB->sm2;
    }

    if (nA < 0.5f) { uint32_t o0 = oA->phase; oA->phase += inc << 3; if (oA->phase < o0) cyc += 1u; }
    if (nB < 0.5f) { uint32_t o1 = oB->phase; oB->phase += incB << 3; if (oB->phase < o1) cycB += 1u; }
    if (nT < 0.5f) {
        float tph = st->tph + 8.0f * st->bpm * SF_TPH_K;
        if (tph >= 1.0f) tph -= 1.0f;
        st->tph = tph;
        st->tsm = (tph < 0.5f) ? (tph + tph) : (2.0f - tph - tph);   /* smooth restart */
    }

    /* IN R counts as its own input when it has signal and differs from IN L
     * (> 10 % of the louder one); kept for 0.5 s after it last did. */
    st->dEnv += 0.05f * (sDiff - st->dEnv);
    st->lEnv += 0.05f * (sL - st->lEnv);
    st->rEnv += 0.05f * (sR - st->rEnv);
    {
        float big = (st->lEnv > st->rEnv) ? st->lEnv : st->rEnv;
        if (st->rEnv > 0.016f && st->dEnv > 0.1f * big) { st->useR = 1.0f; st->selHold = 2756.0f; }
        else if (st->selHold > 0.5f) st->selHold -= 1.0f;
        else st->useR = 0.0f;
    }

    /* poly: tracker path (same as in-*), see follow/oct above. */

    if (pub > 0.5f) {
        box->ver = SFL_VER;
        box->bpm = st->bpm;
        box->taps = st->taps;
        box->bSrc = st->useR;
        box->cycles = cyc;
        box->phase = (float)(int32_t)(oA->phase >> 1) * SF_INV_TWO31;
        box->hz = incF * 44100.0f;
        box->depth = depth;
        box->wave = waveUi;
        box->pitch = 44100.0f * sf_recip_any(tL->per);
        box->gate = pGateL;
        box->env = pEnvL;
        box->envR = pEnvR;
        box->gateR = pGateR;
        box->trkCh = 0.0f;
        box->pitchR = 44100.0f * sf_recip_any(tR->per);
        box->hzB = incFB * 44100.0f;
        box->phaseB = (float)(int32_t)(oB->phase >> 1) * SF_INV_TWO31;
        box->cyclesB = cycB;
        box->magic0 = SFL_MAGIC0;
        box->magic1 = SFL_MAGIC1;
        box->on = 1u;
        box->beat += 1u;
    }

    st->dcX = dcX; st->dcY = dcY;
    st->trkGate = gate;
    st->pubEnvL = pEnvL; st->pubEnvR = pEnvR;
    st->pubGateL = pGateL; st->pubGateR = pGateR;
}

/* Value labels computed instead of if-chains (selector_metadata keeps the same
 * strings in SFORM_LABELS). Stock GetString ABI: value, destination -> length.
 * No divides: digits and octaves by repeated subtraction. */
int ZDL_GetLabel_1(unsigned int value, char *out)          /* Rate: 0.1 .. 10.0, note values */
{
    unsigned int v = value + 1u, tens = 0u, n = 0u;        /* tenths of Hz */
    if (value >= 100u) {
        /* The stock delays' strings: pedal font note glyphs 0x17 (1/16),
         * 0x18 (1/8), 0x19 (1/4), 0x1A (1/2), " 3" triplet, "." dotted. */
        unsigned int k = value - 100u;
        if (k > 26u) k = 26u;
        if (k < 8u) {
            /* glyph low nibbles 7 9 7 8 A 8 9 9 and suffixes (0 none, 1 " 3",
             * 2 ".") packed into two constants -- no table in memory */
            uint32_t sfx = (0x8924u >> (2u * k)) & 3u;
            out[n++] = (char)(0x10u + ((0x998A8797u >> (4u * k)) & 15u));
            if (sfx == 1u) { out[n++] = ' '; out[n++] = '3'; }
            else if (sfx == 2u) out[n++] = '.';
        }
        else {
            unsigned int m = k - 6u, t = 0u;                /* x2 .. x20 */
            out[n++] = (char)0x19; out[n++] = 'x';
            while (m >= 10u) { m -= 10u; t++; }
            if (t) out[n++] = (char)('0' + t);
            out[n++] = (char)('0' + m);
        }
        out[n] = 0;
        return (int)n;
    }
    if (v > 100u) v = 100u;
    if (v == 100u) { out[0] = '1'; out[1] = '0'; out[2] = '.'; out[3] = '0'; out[4] = 0; return 4; }
    while (v >= 10u) { v -= 10u; tens++; }
    out[n++] = (char)('0' + tens);
    out[n++] = '.';
    out[n++] = (char)('0' + v);
    out[n] = 0;
    return (int)n;
}

int ZDL_GetLabel_8(unsigned int value, char *out)          /* Note: Off, C0..B6, in-*, poly, inv */
{
    unsigned int k, oct = 0u, n = 0u;
    char c;
    int sharp;
    if (value == 98u) { out[0]='i'; out[1]='n'; out[2]='v'; out[3]='S'; out[4]=0; return 4; }
    if (value == 99u) { out[0]='i'; out[1]='n'; out[2]='v'; out[3]='M'; out[4]=0; return 4; }
    if (value == 100u) { out[0]='i'; out[1]='n'; out[2]='v'; out[3]='F'; out[4]=0; return 4; }
    if (value >= 92u && value <= 97u) {
        /* p-48 p-36 p-24 p-12 poly p+12 p+24 (<= 5 chars) */
        int k2 = (int)value - 92;
        if (k2 == 4) { out[0]='p'; out[1]='o'; out[2]='l'; out[3]='y'; out[4]=0; return 4; }
        out[0] = 'p';
        out[1] = (k2 < 4) ? '-' : '+';
        if (k2 == 0)      { out[2]='4'; out[3]='8'; }
        else if (k2 == 1) { out[2]='3'; out[3]='6'; }
        else if (k2 == 2) { out[2]='2'; out[3]='4'; }
        else if (k2 == 3) { out[2]='1'; out[3]='2'; }
        else              { out[2]='1'; out[3]='2'; }  /* p+12 */
        out[4] = 0; return 4;
    }
    if (value >= 85u && value <= 91u) {
        k = value - 85u;
        out[n++] = 'i'; out[n++] = 'n';
        if (k == 4u) { out[n] = 0; return (int)n; }
        out[n++] = (k < 4u) ? '-' : '+';
        if      (k == 0u)              { out[n++] = '4'; out[n++] = '8'; }
        else if (k == 1u)              { out[n++] = '3'; out[n++] = '6'; }
        else if (k == 2u || k == 6u)   { out[n++] = '2'; out[n++] = '4'; }
        else                           { out[n++] = '1'; out[n++] = '2'; }
        out[n] = 0;
        return (int)n;
    }
    if (value == 0u || value > 91u) {
        out[0] = 'O'; out[1] = 'f'; out[2] = 'f';
        out[3] = 0;
        return 3;
    }
    k = value - 1u;
    while (k >= 12u) { k -= 12u; oct++; }
    sharp = (k == 1u || k == 3u || k == 6u || k == 8u || k == 10u);
    if (sharp) k -= 1u;
    if      (k == 0u)  c = 'C';
    else if (k == 2u)  c = 'D';
    else if (k == 4u)  c = 'E';
    else if (k == 5u)  c = 'F';
    else if (k == 7u)  c = 'G';
    else if (k == 9u)  c = 'A';
    else               c = 'B';
    out[n++] = c;
    if (sharp) out[n++] = '#';
    out[n++] = (char)('0' + oct);
    out[n] = 0;
    return (int)n;
}
