#include <string.h>
#include "esp_log.h"
#include "esp_dsp.h" // Espressif DSP Library header
#include "eeg_dsp.h" // custom component header

static const char *TAG = "DSP";

/**************** Structure Definitions ****************/

// Biquad Coefficients [b0, b1, b2, a1, a2] and delay lines [z1, z2] per channel

// [b0, b1, b2, a1, a2]
static float s_notch_coefficients[5];
static float s_bandpassfilter_coefficients[5];

// [z1, z2]
static float s_notch_delay[ADS1299_NUM_CHANNELS][2];
static float s_bandpassfilter_delay[ADS1299_NUM_CHANNELS][2];

/**************** Function Implementations ****************/

void eeg_dsp_init(void) {
    memset(s_notch_delay, 0, sizeof(s_notch_delay));
    memset(s_bandpassfilter_delay, 0, sizeof(s_bandpassfilter_delay));

    // Normalize frequency f = f_hz / fs_hz (Fs = 250Hz)

    // 1. 60Hz Notch Filter (f = 60/250 = 0.24, Q = 15.0)
    dsps_biquad_gen_notch_f32(s_notch_coefficients, 60.0f / 250.0f, -40.0f, 15.0f);

    // 2. Bandpass filter centered around 10Hz (f = 10/250 = 0.04, Q = 0.707)
    dsps_biquad_gen_bpf_f32(s_bandpassfilter_coefficients, 10.0f / 250.0f, 0.707f);

    ESP_LOGI(TAG, "Biquad Filtering Initialized1!");
}

void eeg_dsp_process_sample_block(float ch_data[ADS1299_NUM_CHANNELS][150]) {
    float temp_buffer[150];
    for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
        // Stage 1: 60 Hz Notch (in-place or into temp_buffer)
        dsps_biquad_f32(ch_data[ch], temp_buffer, 150, s_notch_coefficients, s_notch_delay[ch]);

        // Stage 2: Bandpass Filter back into ch_data[ch]
        dsps_biquad_f32(temp_buffer, ch_data[ch], 150, s_bandpassfilter_coefficients, s_bandpassfilter_delay[ch]);
    }
}