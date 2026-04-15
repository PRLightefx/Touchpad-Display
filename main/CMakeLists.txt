idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES state led effects controller ui freertos esp_timer
)
