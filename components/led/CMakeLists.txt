idf_component_register(
    SRCS "led.cpp"
    INCLUDE_DIRS "include"
    REQUIRES config state led_drivers esp_timer freertos
)
