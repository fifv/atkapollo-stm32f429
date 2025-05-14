cmake_minimum_required(VERSION 3.31)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()
# Set the project name
set(CMAKE_PROJECT_NAME KY-21-304)

# Include toolchain file
include("cmake/gcc-arm-none-eabi.cmake")

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# add_compile_options(-fdata-sections -ffunction-sections)
# add_link_options(-Wl,--gc-sections)

include(CheckIPOSupported)
check_ipo_supported(RESULT supported OUTPUT error)
message(CheckIPOSupported: ${supported})
if(supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

# include_directories(Core/Inc)

##### lvgl #####
set(LV_CONF_BUILD_DISABLE_DEMOS OFF)
set(LV_CONF_BUILD_DISABLE_EXAMPLES ON)
add_subdirectory(Drivers/lvgl)
target_include_directories(lvgl PUBLIC
    Core/Inc # lv_conf.h
    Drivers/STM32F4xx_HAL_Driver/Inc # stm32f4xx_hal.h
    Drivers/CMSIS/Device/ST/STM32F4xx/Include # stm32f4xx.h
    Drivers/CMSIS/Include # core_cm4.h
)
target_compile_definitions(lvgl PUBLIC STM32F429xx)
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)
# target_compile_options(lvgl PUBLIC -fdata-sections -ffunction-sections)
# target_compile_options(lvgl_demos PUBLIC -fdata-sections -ffunction-sections)
# target_compile_options(lvgl_examples PUBLIC -fdata-sections -ffunction-sections -flto)

##### lwip #####
set(LWIP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/lwip)
set(LWIP_CONTRIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/lwip/contrib)
set(LWIP_INCLUDE_DIRS
    "${LWIP_DIR}/src/include"
    "${LWIP_DIR}/contrib"
    # "${LWIP_DIR}/contrib/ports/unix/port/include"
    Core/Inc/lwip
    # "${LWIP_DIR}/contrib/examples/example_app"
)
# add_subdirectory(Drivers/lwip)
include(Drivers/lwip/src/Filelists.cmake)
# include(Drivers/lwip/contrib/Filelists.cmake)
##### lwip #####


# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    Core/Src/gui.cpp
    Core/Src/ltdc_driver.c
    Core/Src/ad9959.c
    Core/Src/fonts/lantingyuan_24.c
    Core/Src/fonts/lantingyuan_14.c
    # Core/Src/touch_driver.c
    Drivers/ALIENTEK/gt9271.c
    Drivers/ALIENTEK/ctiic.c
    # Drivers/ALIENTEK/touch.c
    # Drivers/ALIENTEK/24cxx.c
    # Drivers/ALIENTEK/myiic.c
    # Drivers/ALIENTEK/lcd.c
    # Drivers/ALIENTEK/ltdc.c
    # Drivers/ALIENTEK/sdram.c
    # Drivers/ALIENTEK/sys.c
    # Drivers/ALIENTEK/delay.c
    # Drivers/ALIENTEK/usart.c
    # Core/Src/lwip/sys_arch.c

)


# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    Drivers
    Drivers/ALIENTEK
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
    lvgl::lvgl
    # lvgl::examples
    lvgl::demos

    # # lwipcontribapps
    lwipallapps
    lwipcore
)

# target_compile_features(${CMAKE_PROJECT_NAME} PUBLIC
#     c_std_23
# )

# target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
#      -Wl,--gc-sections
# )
add_custom_command(TARGET ${CMAKE_PROJECT_NAME}
    POST_BUILD
    COMMAND sed -i "s/D:\\//d:\\//g" "compile_commands.json"
    # COMMAND pwsh -c pwd
)
## Things to be done at the very end of configure phase
## as if they would be at bottom of CMakelists.txt
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL _my_hook_end_of_configure ())
function(_my_hook_end_of_configure)
    message("Hello end of configure!")
    # replace_in_file("build/compile_commands.json" "D:/" "d:/")
endfunction(_my_hook_end_of_configure)

function(replace_in_file filename find_text replace_text)
    file(READ "${filename}" contents)
    string(REPLACE "${find_text}" "${replace_text}" new_contents "${contents}")
    file(WRITE "${filename}" "${new_contents}")
    message("Replaced in ${filename}")
endfunction()


# replace_in_file("build/compile_commands.json" "D:/" "d:/")
