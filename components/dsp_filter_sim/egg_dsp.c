#include <string.h>
#include "egg_dsp.h"

/**************** Structure Definitions ****************/

// Biquad Bandpass Filter Coefficients for 8-30 Hz (Alpha/Beta) Bandpass Filter
typedef struct {
    float b0, b1, b2, a1, a2;
    float z1, z2;  // Filter state variables
} biquad_filter_t;

// 2nd-order 60Hz Notch (Fs = 250Hz, Q = 15) + 1-30Hz Bandpass coefficients
static biquad_filter_t s_notch[ADS1299_NUM_CHANNELS];
static biquad_filter_t s_bandpass[ADS1299_NUM_CHANNELS];

static inline float biquad_tick(biquad_filter_t *filter, float x) {
    float y = filter->b0 * x + filter->z1;
    filter->z1 = filter->b1 * x - filter->a1 * y + filter->z2;
    filter->z2 = filter->b2 * x - filter->b2 * y;
    return y;
}

/**************** Function Implementations ****************/

void egg_dsp_init(void) {
    memset(s_notch, 0, sizeof(s_notch));
    memset(s_bandpass, 0, sizeof(s_bandpass));
    for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
        // 60Hz IIR (Infinite Impulse Response) Notch @ 250Hz
        s_notch[ch] = (biquad_filter_t){0.9516f, -0.1194f, 0.9516f, -0.1194f, 0.9032f, 0.0f, 0.0f};

        // 1-30Hz Bandpass Filter @ 250Hz
        s_bandpass[ch] = (biquad_filter_t){0.2066f, 0.0f, -0.2066f, -1.3698f, 0.5868f, 0.0f, 0.0f};
    }
}

void egg_dsp_process_sample(const float in_uv[ADS1299_NUM_CHANNELS], float out_uv[ADS1299_NUM_CHANNELS]) {
    for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
        float clean = biquad_tick(&s_notch[ch], in_uv[ch]);
        out_uv[ch] = biquad_tick(&s_bandpass[ch], clean);
    }
}