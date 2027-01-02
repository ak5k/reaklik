cmake_minimum_required(VERSION 4.2)

set(PROJECT_VENDOR "ak5k")
include(common/cmake/prepare.cmake)

project(
    reaklik
    VERSION ${_version}
    LANGUAGES
        C
        CXX
)

include(common/cmake/reaper-plugin.cmake)

if(APPLE)
    target_link_libraries(${PROJECT_NAME}_lib PUBLIC "-framework ApplicationServices")
elseif(NOT WIN32)
    target_link_libraries(${PROJECT_NAME}_lib PUBLIC ${CMAKE_DL_LIBS})
endif()
