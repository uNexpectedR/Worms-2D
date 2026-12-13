cmake_minimum_required(VERSION 3.14)
project(WormsCoreModule LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Every C++ source. nix build '.#lgx-portable' uses metadata.json extra_sources
# plus CMakeLists logos_module SOURCES. gk/ DeliveryNode is module-only (needs Logos SDK).
# Module names: metadata name worms_core; UI module worms.
set(WORMS_HOST_SOURCES
    src/worms.cpp
    src/worms_host.cpp
    src/worms_room.cpp
)
set(WORMS_MODULE_HEADERS
    src/worms.h
    src/worms_host.h
    src/worms_room.h
    src/worms_core_impl.h
)
set(WORMS_GLUE_SOURCES
    src/worms_core_impl.cpp
)
set(WORMS_GK_SOURCES
    gk/delivery_node.h
    gk/delivery_node.cpp
    gk/delivery_health.h
    gk/delivery_transport.hpp
    gk/segment_compat.hpp
    gk/rln_claim.h
    gk/claimer.h
    gk/b64.h
    gk/b64.cpp
)
set(WORMS_TEST_SOURCES
    test/host_smoke.cpp
    test/stub/logos_module_context.h
)

set(LOGOS_MODULE_CMAKE "")
if(DEFINED ENV{LOGOS_MODULE_BUILDER_ROOT})
    set(LOGOS_MODULE_CMAKE "$ENV{LOGOS_MODULE_BUILDER_ROOT}/cmake/LogosModule.cmake")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LogosModule.cmake")
    set(LOGOS_MODULE_CMAKE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LogosModule.cmake")
endif()

if(LOGOS_MODULE_CMAKE)
    include(${LOGOS_MODULE_CMAKE})
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/metadata.json" METADATA_JSON)
    string(JSON MODULE_NAME GET ${METADATA_JSON} name)
    logos_module(
        NAME ${MODULE_NAME}
        SOURCES
            ${WORMS_MODULE_HEADERS}
            ${WORMS_HOST_SOURCES}
            ${WORMS_GLUE_SOURCES}
            ${WORMS_GK_SOURCES}
        INCLUDE_DIRS src gk
    )
    find_path(SODIUM_INCLUDE_DIR sodium.h REQUIRED)
    find_library(SODIUM_LIBRARY NAMES sodium libsodium REQUIRED)
    target_include_directories(${MODULE_NAME}_module_plugin PRIVATE ${SODIUM_INCLUDE_DIR} gk)
    target_link_libraries(${MODULE_NAME}_module_plugin PRIVATE ${SODIUM_LIBRARY})
    find_package(CURL REQUIRED)
    target_link_libraries(${MODULE_NAME}_module_plugin PRIVATE CURL::libcurl)
endif()

# Standalone Host (no Logos SDK): GameShell contract smoke + PPM.
add_library(worms_host STATIC ${WORMS_HOST_SOURCES} ${WORMS_MODULE_HEADERS})
target_include_directories(worms_host PUBLIC src)
add_executable(worms_host_smoke test/host_smoke.cpp)
target_link_libraries(worms_host_smoke PRIVATE worms_host)
target_include_directories(worms_host_smoke PRIVATE src)
# Keep test sources in the file list so the standalone harness matches the module.
source_group(tests FILES ${WORMS_TEST_SOURCES})

# Glue compiles without the builder: stub LogosModuleContext, not a Qt plugin.
add_library(worms_core_impl_check STATIC ${WORMS_GLUE_SOURCES})
target_include_directories(worms_core_impl_check PRIVATE src test/stub)
target_link_libraries(worms_core_impl_check PRIVATE worms_host)
