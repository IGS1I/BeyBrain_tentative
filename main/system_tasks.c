#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define PIN_POWER_BTN   GPIO_NUM_0    // Or your preferred button pin
#define ADS_SDATAC_CMD  0x11
#define ADS_STOP_CMD    0x0A
#define ADS_START_CMD   0x08
#define ADS_RDATAC_CMD  0x10

static const char *TAG = "BCI_STATE";
volatile bool g_acq_running = false; // State flag

// 1. Task that handles toggling acquisition on button press
void vTask_Button_Poll(void *pvParameters) {
    gpio_config_t btn_config = {
        .pin_bit_mask = (1ULL << PIN_POWER_BTN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&btn_config);

    bool last_button_state = true;

    while (1) {
        bool current_state = gpio_get_level(PIN_POWER_BTN);

        // Detect falling edge (Button Pressed) with 50ms software debounce
        if (last_button_state && !current_state) {
            vTaskDelay(pdMS_TO_TICKS(50)); // Debounce
            if (gpio_get_level(PIN_POWER_BTN) == 0) {
                // Toggle state
                g_acq_running = !g_acq_running;

                if (!g_acq_running) {
                    ESP_LOGI(TAG, "PAUSING Acquisition: Stopping ADS1299...");
                    // Send SPI Opcodes to halt ADS1299 DRDY pulses
                    // ads1299_spi_write_byte(ADS_SDATAC_CMD);
                    // ads1299_spi_write_byte(ADS_STOP_CMD);
                } else {
                    ESP_LOGI(TAG, "STARTING Acquisition: Waking ADS1299...");
                    // Send SPI Opcodes to resume ADS1299 DRDY pulses
                    // ads1299_spi_write_byte(ADS_START_CMD);
                    // ads1299_spi_write_byte(ADS_RDATAC_CMD);
                }
            }
        }
        last_button_state = current_state;
        vTaskDelay(pdMS_TO_TICKS(20)); // Poll every 20ms
    }
}