idf_component_register(SRCS "egg_dsp.c"
                    INCLUDE_DIRS .
                    REQUIRES log ads1299_sim
                    PRIV_REQUIRES esp-dsp)