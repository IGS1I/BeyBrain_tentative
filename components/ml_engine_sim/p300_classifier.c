#include <math.h>
#include "p300_classifier.h"
#include "esp_timer.h"
#include "esp_dsp.h"

// Spatial weights emphasizing central/parietal channels (Cz, Pz, P3, P4)
static const float k_spatial_weights[ADS1299_NUM_CHANNELS] = {
    0.05f, 0.05f, 0.25f, 0.25f, 0.15f, 0.15f, 0.05f, 0.05f
};

/***************** Funtion Implementations **************/

void p300_classifier_init(void) {

}

p300_result_t p300_classifier_infer(const p300_epoch_t *epoch) {
    int64_t t0 = esp_timer_get_time();

    // Baseline correction using first 25 samples (0..100ms)
    float baseline[ADS1299_NUM_CHANNELS] = {0};
    for (int sample = 0; sample < 25; sample++) {
        for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
            baseline[ch] = epoch->samples[sample][ch];
        }
    }

    for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
        baseline[ch] /= 25.0f;
    }

    // Integrate P300 window (250ms to 400ms -> samples 62..100)
    float score = 0.0f;
    for (int sample = 62; sample < 100; sample++) {
        for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
            float val = epoch->samples[sample][ch] - baseline[ch];
            score += val * k_spatial_weights[ch];
        }
    }
    score /= 38.0f;

    // Logistic Sigmoid Activation (threshold ~6.0 uV post-filter)
    float logit = (score - 6.0f) * 0.65f;
    float probability = 1.0f / (1.0f + expf(-logit));

    int64_t t1 = esp_timer_get_time();

    p300_results_t result = {
        .stimulus_id = epoch->stimulus_id,
        .probability = probability,
        .predicted_p300 = (probability >= 0.65f),
        .inference_us = (t1 - t0)
    };
    return result;
}