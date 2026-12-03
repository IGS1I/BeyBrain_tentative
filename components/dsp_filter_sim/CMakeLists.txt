idf_component_register(SRCS "eeg_dsp.c"
                    INCLUDE_DIRS "."
                    REQUIRES log ads1299_sim
                    PRIV_REQUIRES esp-dsp)