// Main Glue of simulation
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "ads1299.h"
#include "eeg_dsp.h"
#include "p300_classifier.h"
#include "trie_engine.h"

static const char *TAG = "BEYBRAIN_DEMO";

/*********************** Definitions *********************/

typedef struct {
    uint8_t  stimulation_id;
    bool is_target;
} flash_command_t;

static QueueHandle_t s_flash_queue = NULL;
static QueueHandle_t s_epoch_queue = NULL;

#define CORE0 0
#define CORE1 1

// ********************** Tasks ************************


/**
 * @brief ## Listen for "F,<stim_id>,<is_target>\n" from host_tools/p300_speller_gui.py
 *
 * @param pvParameters
*/
static void host_cmd_task(void *pvParameters) {
    (void)pvParameters;
    char line[64];
    int position = 0;

    while (1) {
        uint8_t ch;
        int length = usb_serial_jtag_read_bytes(&ch, 1, pdMS_TO_TICKS(20));
        if (length > 0) {
            if (ch == '\n' || ch == '\r') {
                line[position] = '\0';
                int stim = 0, target = 0;
                if (sscanf(line, "F,%d,%d", &stim, &target) == 2 && stim >= 1 && stim <= 12) {
                    flash_command_t command = { .stimulation_id = (uint8_t)stim, .is_target = (target != 0) };
                    xQueueSend(s_flash_queue, &command, 0);
                }
                position = 0;
            }
            else if (position < (int)sizeof(line) - 1) {
                line[position++] = (char)ch;
            }
        }
    }
}

/**
 * @brief Deterministic 250Hz (4ms) ADS1299 Replay + Epoch Window Collector (Core 1)
 *
 * @param pvParameters
 */
static void ads_acquisition_task(void *pvParameters) {
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(4); //250Hz

    bool capturing = false;
    int capture_index = 0;
    static p300_epoch_t current_epoch;

    while (1) {
        vTaskDelayUntil(&last_wake, period);

        flash_command_t command;
        if (!capturing && xQueueReceive(s_flash_queue, &command, 0) == pdTRUE) {
            ads1299_sim_trigger_flash(command.stimulation_id, command.is_target);
            capturing = true;
            capture_index = 0;
            current_epoch.stimulus_id = command.stimulation_id;
            current_epoch.ground_truth_target = command.is_target;
        }

        ads1299_frame_t frame;
        ads1299_sim_read_frame(&frame);

        if (capturing) {
            for (int ch = 0; ch < ADS1299_NUM_CHANNELS; ch++) {
                current_epoch.samples[ch][capture_index] = frame.uv[ch];
            }
            capture_index++;
            if (capture_index >= EPOCH_SAMPLES) {
                capturing = false;
                xQueueSend(s_epoch_queue, &current_epoch, 0);
            }
        }
    }
}

/**
 * @brief esp-dsp filtering + Classifier Inference + JSON Response to Host (Core 0)
 *
 * @param pvParameters
 */
static void dsp_ml_task(void *pvParameters) {
    (void)pvParameters;
    static p300_epoch_t epoch;

    while (1) {
        if (xQueueReceive(s_epoch_queue, &epoch, portMAX_DELAY) == pdTRUE) {

            // 1. Run SIMD Biquad 60Hz notch + bandpass filter via esp-dsp
            eeg_dsp_process_sample_block(epoch.samples);

            // 2. Run P300 Inference
            p300_result_t result = p300_classifier_infer(&epoch);

            // 3. Emit JSON line expected by host_tools/p300_speller_gui.py
            printf("{\"stim\":%u,\"prob\":n%.3f,\"p300\":%d,\"lat_us\":%lld}\n",
            result.stimulus_id, result.probability, result.predicted_p300 ? 1 : 0, result.inference_us);
            fflush(stdout);
        }
    }
}

void app_main(void) {

    usb_serial_jtag_driver_config_t usb_cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    usb_serial_jtag_driver_install(&usb_cfg);

    ads1299_sim_init();
    eeg_dsp_init();
    p300_classifier_init();
    trie_init();

    s_flash_queue = xQueueCreate(8, sizeof(flash_command_t));
    s_epoch_queue = xQueueCreate(2, sizeof(p300_epoch_t));

    xTaskCreatePinnedToCore(ads_acquisition_task, "ads_250hz", 4096, NULL, 5, NULL, CORE1);
    xTaskCreatePinnedToCore(dsp_ml_task, "dsp_ml", 8192, NULL, 4, NULL, CORE0);
    xTaskCreatePinnedToCore(host_cmd_task, "host_cmd", 3072, NULL, 3, NULL, 0);

    ESP_LOGI(TAG, "BeyBrain Smoke Demo Ready (250Hz HIL + esp-dsp)");
}