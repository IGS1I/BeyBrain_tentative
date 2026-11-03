// Pseudocode for Task Initialization in main/main.cpp
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

// Sample Struct Definition (36 bytes total)
typedef struct {
    uint8_t  seq_num;
    uint8_t  status[3];
    int32_t  channel_data[8];  // 24-bit ADC values sign-extended to 32-bit
} eeg_sample_t;

QueueHandle_t      eeg_queue;
SemaphoreHandle_t  drdy_semaphore;

void app_main(void) {
    // 1. Create Binary Semaphore for DRDY Interrupt
    drdy_semaphore = xSemaphoreCreateBinary();

    // 2. Create EEG Queue with depth of 128 samples (~500ms safety margin)
    eeg_queue = xQueueCreate(128, sizeof(eeg_sample_t));

    // 3. Pin ADS1299 High-Priority Sampler Task to CORE 0
    xTaskCreatePinnedToCore(
        ads1299_sampler_task,
        "ADS1299_Sampler",
        4096,               // Stack size
        NULL,
        24,                 // Highest Priority
        NULL,
        0                   // Core 0
    );

    // 4. Pin DSP & USB CDC Processing Task to CORE 1
    xTaskCreatePinnedToCore(
        processing_usb_task,
        "Processing_USB",
        8192,               // Stack size
        NULL,
        10,                 // Medium Priority
        NULL,
        1                   // Core 1
    );
}