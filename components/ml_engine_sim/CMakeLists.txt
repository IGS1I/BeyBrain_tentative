idf_component_register(SRCS "p300_classifier.c"
                    INCLUDE_DIRS "." "model_weights"
                    PRIV_REQUIRES ads1299_sim log esp-dsp esp_timer)