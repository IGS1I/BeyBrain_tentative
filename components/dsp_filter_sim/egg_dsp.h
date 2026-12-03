#pragma once
#include "ads1299.h"

/**** EGG DSP Function Prototypes ****/

/** @brief Initialize the EGG DSP module
 */
void egg_dsp_init(void);

/** @brief Process a single sample of EEG data through the DSP pipeline
 *  @param in_uv Input array of microvolt values for each channel (size: ADS1299_NUM_CHANNELS)
 *  @param out_uv Output array to store the processed microvolt values for each channel (size: ADS1299_NUM_CHANNELS)
 */
void egg_dsp_process_sample(const float in_uv[ADS1299_NUM_CHANNELS], float out_uv[ADS1299_NUM_CHANNELS]);