// Pseudocode for Task Initialization in main/main.cpp
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_task_wdt.h"
#include "ads1299.h"

// Sample Struct Definition (36 bytes total)
typedef struct {
    uint8_t  seq_num;
    uint8_t  status[3];
    int32_t  channel_data[8];  // 24-bit ADC values sign-extended to 32-bit
} eeg_sample_t;

QueueHandle_t      eeg_queue;
SemaphoreHandle_t  drdy_semaphore;

void app_main(void) {

    esp_task_wdt_init(); // Initialize Watchdog Timer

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

    // 5. Pin Button Polling Task to CORE 1
    xTaskCreatePinnedToCore(
        vTask_Button_Poll,
        "Button_Poll",
        2048,               // Stack size
        NULL,
        5,                  // Lower Priority
        NULL,
        1                   // Core 1
    );

    // 6. Pin LED Blinking Task to CORE 1
    xTaskCreatePinnedToCore(
        vTask_LED_Blink,
        "LED_Blink",
        1024,               // Stack size
        NULL,
        1,                  // Lowest Priority
        NULL,
        1                   // Core 1
    );

    // ML Inference Task (Optional, can be added later)
}