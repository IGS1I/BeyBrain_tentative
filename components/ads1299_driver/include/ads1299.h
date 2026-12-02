#pragma once


typedef struct ads1299_sample_t {
    int32_t channel_data[8];  // 8 channels * 3 bytes each = 24 bytes
    uint32_t timestamp;  // 4 bytes
} ads1299_sample_t;

/** @brief Task to sample ADS1299 data */
void ads1299_sampler_task(void *pvParameters);