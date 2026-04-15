idf_component_register(
    SRCS "effects.cpp"
    INCLUDE_DIRS "include"
    REQUIRES config state led_drivers led esp_timer
)
