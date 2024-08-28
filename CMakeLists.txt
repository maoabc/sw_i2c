cmake_minimum_required(VERSION 3.22)
project(sw_i2c)





set(SW_I2C_SRC sw_i2c.c)
set(INCLUDE_DIRS .)

add_library(sw_i2c STATIC
        ${SW_I2C_SRC}
        )

target_include_directories(sw_i2c PUBLIC ${INCLUDE_DIRS})
target_link_libraries(sw_i2c)


