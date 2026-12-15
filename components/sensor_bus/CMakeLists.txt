idf_component_register(
    SRCS "sensor_bus.c" "sensor_i2c_espidf.c"
    INCLUDE_DIRS "include"
    REQUIRES driver 
)