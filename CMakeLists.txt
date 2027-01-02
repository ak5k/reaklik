cmake_minimum_required(VERSION 4.2)

set(PROJECT_VENDOR "ak5k")
set(USE_GIT_HOOKS ON)
set(INSTALL_AFTER_BUILD ON)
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
