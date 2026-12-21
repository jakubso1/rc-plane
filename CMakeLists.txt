zephyr_include_directories(include)

if(CONFIG_SPEKTRUM)
    zephyr_library()
    zephyr_library_sources(lib/spektrum/spektrum.c)
endif()