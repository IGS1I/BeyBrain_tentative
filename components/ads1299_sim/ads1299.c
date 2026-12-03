// components/ads1299_sim/ads1299.c
// Handles creating smoke data for ML model to classify, including te 24-bit stream
// from brain waves and the signal from P300 speller keyboard, and more.

#include <math.h>
#include <string.h>
#include "esp_log.h"
#include "ads1299.h"


static const char *TAG = "ads1299";

/********* ADS1299 Driver Definitions *********/

// ADS1299 conversion factor: Vref = 4.5V, Gain = 24 -> ~0.02235 uV per LSB (Least Significant Bit)
#define UV_PER_COUNT (4500000.0f / (24.0f * 8388607.0f))

static uint32_t s_sample_counter = 0;  // Global sample index for tracking the number of samples taken
static volatile uint8_t s_active_stimulus = 0;  // Global flag for tracking the active stimulus
static volatile bool s_active_is_target = false;  // Global flag for tracking if the active stimulus is a target
static volatile int32_t s_samples_since_flash = -1;  // Global counter for tracking the number of samples since the last flash

/********* Function Implementations *********/

void ads_1299_sim_init(void) {
    s_sample_counter = 0;
    s_samples_since_flash = -1;
    ESP_LOGI(TAG, "ADS Sim values Initialized!");
}

void ads1299_sim_trigger_flash(uint8_t stimulus_id, bool is_target) {
    s_active_stimulus = stimulus_id;
    s_active_is_target = is_target;
    s_samples_since_flash = 0;  // Reset the counter when a flash is triggered
    ESP_LOGI(TAG, "Flash Triggered!");
}

void ads1299_sim_read_frame(ads1299_frame_t *output_sample) {
    // Simulate reading a frame of data from the ADS1299

    float t = (float)s_sample_counter / (float)ADS1299_SAMPLE_RATE_HZ;  // Time in seconds based on sample index and sample rate
    output_sample->sample_index = s_sample_counter;
    output_sample->speller_stimulus_id = (s_samples_since_flash == 0) ? s_active_stimulus : 0;
    output_sample->is_target_flash = (s_samples_since_flash == 0) ? s_active_is_target : false;

    // Synthetic P300 ERP (Event-Related Potential) peaking at 300ms (75 samples @ 250Hz), sigma = 40ms (10 samples)
    float p300_uv = 0.0f;
    if (s_active_is_target && s_samples_since_flash >= 0 && s_samples_since_flash < 150) {
        float dt = ((float)s_samples_since_flash - 75.0f) / 10.0f;
        p300_uv = 22.0f * expf(-0.5f * dt * dt);  // Gaussian function for P300 ERP
    }

    // Simulate raw data counts for each channel (for testing purposes)
    for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
        // Stashed/synthesized background EEG: 10Hz alpha + 60Hz mains hum + channel phase offsets
        float alpha = 8.0f * sinf(2.0f * M_PI * 10.0f * t + ch * 0.4f);
        float noise_60hz = 12.0f * sinf(2.0f * M_PI * 60.0f * t);

        // Stronger P300 weight on central/parietal channels (indices 2..5)
        float ch_gain = (ch >= 2 && ch <= 5) ? 1.0f : 0.35f;

        float total_uv = alpha + noise_60hz + (p300_uv * ch_gain);
        output_sample->uv[ch] = total_uv;  // Store the simulated microvolt value
        output_sample->raw_data_counts[ch] = (int32_t)(total_uv / UV_PER_COUNT);
    }

    // Update the sample counter and flash tracking
    if (s_samples_since_flash >= 0) {
        s_samples_since_flash++;
        if (s_samples_since_flash > 150) {  // Reset after 150 samples (~600ms)
            s_samples_since_flash = -1;
            s_active_is_target = false;
        }
    }
    s_sample_counter++;  // Increment the global sample counter
}