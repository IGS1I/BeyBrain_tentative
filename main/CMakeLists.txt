idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES ads1299_sim dsp_filter_sim ml_engine_sim trie_prediction esp_driver_usb_serial_jtag
                    )