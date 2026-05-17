idf_component_register(SRC_DIRS "."
                       INCLUDE_DIRS "."
                       REQUIRES veml7700 esp_driver_i2c unity)

target_link_libraries(${COMPONENT_LIB} INTERFACE 
    "-Wl,--wrap=calloc"
    "-Wl,--wrap=i2c_master_bus_add_device"
    "-Wl,--wrap=i2c_master_transmit"
    "-Wl,--wrap=i2c_master_transmit_receive"
)
