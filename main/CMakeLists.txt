idf_component_register(
    SRCS "main.c"
    "../drivers/bmp280_driver/bmp280_driver.c"
    "../drivers/aht20_driver/aht20_driver.c"
    INCLUDE_DIRS 
    "."
    "../drivers/bmp280_driver"
    "../drivers/aht20_driver"
    REQUIRES sensor_bus
)