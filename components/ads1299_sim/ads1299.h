#pragma once
#include <stdint.h>
#include <stdbool.h>

/********* ADS1299 Driver Definitions *********/

#define ADS1299_NUM_CHANNELS 8
#define ADS1299_SAMPLE_RATE_HZ 250  // Sample rate in Hz

typedef struct{
    uint32_t sample_index;  // 4 bytes
    uint8_t speller_stimulus_id;  // 1 byte - 0 = none, 1..6 = rows, 7..12 = columns
    bool is_target_flash; // 1 byte - Ground-truth flag for smoke-test verfication
    int32_t raw_data_counts[ADS1299_NUM_CHANNELS];  // 8 channels * 3 bytes each = 24 bytes
    float uv[ADS1299_NUM_CHANNELS];  // Converted microvolts (8 channels * 4 bytes each = 32 bytes)
} ads1299_sample_t;

/************ Function Prototypes ************/

void ads1299_sim_init(void);

void ads1299_sim_trigger_flash(uint8_t stimulus_id, bool is_target);

void ads1299_sim_read_frame(ads1299_sample_t *output_sample);

/** @brief Task to sample ADS1299 data */
void ads1299_sampler_task(void *pvParameters);