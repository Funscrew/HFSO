cmake_minimum_required(VERSION 4.2)


if(CMAKE_GENERATOR MATCHES "Visual Studio")
    set(CMAKE_GENERATOR_TOOLSET "v143" CACHE STRING "Platform Toolset" FORCE)
endif()

project(HFSO LANGUAGES CXX)
project(HFSO VERSION 0.0.1)

if(MSVC AND NOT CMAKE_VS_PLATFORM_TOOLSET STREQUAL "v143")
    message(FATAL_ERROR "This project requires MSVC platform toolset v143.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HFSO_SOURCES
    src/CEventDriver.h
    src/CHFSOClient.h
    src/CHFSOClient.cpp
    src/IClockSource.hpp
    src/Platform.h
    src/CHFSOEndpoint.h
    src/CHFSOEndpoint.cpp
    src/CMsg.h
    src/CThunk.h
    src/CUdpBlaster.cpp
    src/EZQ.hpp
)


add_library(HFSO_static STATIC
    ${HFSO_SOURCES}
)

add_library(HFSO_shared SHARED
    ${HFSO_SOURCES}
)

target_include_directories(HFSO_static PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_include_directories(HFSO_shared PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set (EXAMPLE_SOURCES
    src/toml.hpp
    src/drewCo.Logging.hpp
    src/drewCo.CLI.hpp
    src/CSimUdpBlaster.h
    src/CSimUdpBlaster.cpp
    src/CUdpBlaster.h
    src/CUdpBlaster.cpp
    src/CTestEndpoint.h
    src/example-app/NetworkTests.h
    src/example-app/NetworkTests.cpp
    src/example-app/Check.hpp
    src/example-app/CTestContext.h
    src/example-app/CTestContext.cpp
    src/example-app/CSimHFSOEndpoint.h
    src/example-app/CSimHFSOEndpoint.cpp
)

add_executable(example-app
    ${EXAMPLE_SOURCES}
    src/example-app/main.cpp
    src/example-app/main.h
)

target_link_libraries(example-app PRIVATE
    HFSO_static
)

# Windows specific linking....
if(WIN32)
    set(WIN32_LIBS
        ws2_32
        winmm
    )
    target_link_libraries(HFSO_static PRIVATE
        ${WIN32_LIBS}
    )
    target_link_libraries(HFSO_shared PRIVATE
        ${WIN32_LIBS}
    )
    target_link_libraries(example-app PRIVATE
        ${WIN32_LIBS}
    )
endif()
