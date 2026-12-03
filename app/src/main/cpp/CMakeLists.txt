cmake_minimum_required(VERSION 3.22.1)
project(worshippads)

add_library(native-lib SHARED
        native-lib.cpp)

find_library(log-lib log)

# Oboe is included in the Android NDK as a static library for API 27+.
# For lower API levels, you can use the Oboe source directly.
find_library(oboe-lib oboe)

target_link_libraries(native-lib
        ${log-lib}
        ${oboe-lib})
