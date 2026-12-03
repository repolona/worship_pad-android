cmake_minimum_required(VERSION 3.22.1)
project(worshippads)

include(FetchContent)
FetchContent_Declare(
    oboe
    GIT_REPOSITORY https://github.com/google/oboe.git
    GIT_TAG 1.7.0
)
FetchContent_MakeAvailable(oboe)

add_library(native-lib SHARED
        native-lib.cpp)

find_library(log-lib log)
find_library(android-lib android)

target_link_libraries(native-lib
        oboe
        ${log-lib}
        ${android-lib})
