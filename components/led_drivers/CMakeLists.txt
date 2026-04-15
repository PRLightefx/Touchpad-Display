idf_component_register(
    SRCS "ws2811.cpp" "tm1814.cpp" "dmx.cpp"
    INCLUDE_DIRS "include"
    REQUIRES config driver esp_timer freertos
    PRIV_REQUIRES led_strip
)
