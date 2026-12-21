zephyr_include_directories(include)

if(CONFIG_SPEKTRUM)
    zephyr_library_named(rcplane_spektrum)
    zephyr_library_sources(lib/spektrum/spektrum.c)
endif()

if(CONFIG_IMU)
    zephyr_library_named(rcplane_imu)
    zephyr_library_sources(lib/imu/imu.c)
endif()