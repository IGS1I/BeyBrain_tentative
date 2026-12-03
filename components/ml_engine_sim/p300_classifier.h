#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "ads1299.h"

/******************** Definitions *******************/

#define EPOCH_SAMPLES 150 // 600ms @ 250Hz

typedef struct {
    uint8_t stimulus_id;
    bool ground_truth_target;
    float samples[EPOCH_SAMPLES][ADS1299_NUM_CHANNELS];
} p300_epoch_t;

typedef struct {
    uint8_t stimulus_id;
    float probability;
    bool predicted_p300;
    int64_t inference_us;
} p300_result_t;

/******************* Function Prototypes ***************/

/** @brief Initializing p300 classifying ML model
 * 
 */
void p300_classifier_init(void);

/** @brief Inferencing ML model for definitive letter focused on
 * 
 * @param epoch one time of brain wave data tied to p300 speller time
 */
p300_result_t p300_classifier_infer(const p300_epoch_t *epoch);