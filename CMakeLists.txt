cmake_minimum_required(VERSION 3.20)
project(757LVNAVPlus VERSION 1.2.36 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep the Windows plugin self-contained.  X-Plane calls only C entry points,
# so a static CRT does not cross a C++ ABI boundary.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(XPLANE_SDK_DIR "" CACHE PATH "Path to the X-Plane SDK (xpsdk) checkout")

if(NOT XPLANE_SDK_DIR)
    include(FetchContent)
    FetchContent_Declare(
        xpsdk
        GIT_REPOSITORY https://github.com/X-Plane/xpsdk.git
        GIT_TAG master
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(xpsdk)
    set(XPLANE_SDK_DIR "${xpsdk_SOURCE_DIR}")
endif()

if(NOT EXISTS "${XPLANE_SDK_DIR}/CHeaders/XPLM/XPLMPlugin.h")
    message(FATAL_ERROR
        "X-Plane SDK not found at '${XPLANE_SDK_DIR}'. "
        "Set -DXPLANE_SDK_DIR=/path/to/xpsdk or let CMake fetch it from GitHub.")
endif()

set(XPLM_INCLUDE_DIRS
    "${XPLANE_SDK_DIR}/CHeaders/XPLM"
    "${XPLANE_SDK_DIR}/CHeaders/Widgets"
)

set(LVNV_SOURCES
    src/plugin.cpp
    src/config.cpp
    src/route_reader.cpp
    src/guidance.cpp
    src/cdu_parser.cpp
    src/cdu_reader.cpp
    src/nav_database.cpp
    src/cifp_parser.cpp
    src/procedure_parser.cpp
    src/procedure_route.cpp
    src/bank_controller.cpp
)

add_library(757LVNAVPlus MODULE ${LVNV_SOURCES})
target_include_directories(757LVNAVPlus PRIVATE
    ${XPLM_INCLUDE_DIRS}
    src
)
target_compile_definitions(757LVNAVPlus PRIVATE
    XPLM200=1
    XPLM210=1
    XPLM300=1
    XPLM301=1
    XPLM303=1
)

if(MSVC)
    target_compile_options(757LVNAVPlus PRIVATE /W4 /permissive-)
else()
    target_compile_options(757LVNAVPlus PRIVATE -Wall -Wextra)
endif()

# MinGW links libstdc++-6.dll and libgcc_s_seh-1.dll dynamically by default.
# X-Plane does not ship those DLLs, so a build that depends on them only loads
# on machines that happen to have a matching pair on PATH; elsewhere DllMain
# fails and X-Plane logs "Error Code = 1114" without ever calling
# XPluginStart.  Link the runtime statically to keep win.xpl self-contained.
if(MINGW)
    target_link_options(757LVNAVPlus PRIVATE
        -static -static-libgcc -static-libstdc++)
endif()

set(LVNV_PLATFORM_NAME "")
if(WIN32)
    set(LVNV_PLATFORM_NAME "win")
    target_compile_definitions(757LVNAVPlus PRIVATE IBM=1)
    target_link_libraries(757LVNAVPlus PRIVATE
        "${XPLANE_SDK_DIR}/Libraries/Win/XPLM_64.lib")
elseif(APPLE)
    set(LVNV_PLATFORM_NAME "mac")
    target_compile_definitions(757LVNAVPlus PRIVATE APL=1)
    set(CMAKE_FRAMEWORK_PATH "${XPLANE_SDK_DIR}/Libraries/Mac")
    target_link_libraries(757LVNAVPlus PRIVATE
        "-framework XPLM"
        "-framework XPWidgets")
    target_link_options(757LVNAVPlus PRIVATE
        "-F${XPLANE_SDK_DIR}/Libraries/Mac"
        "-Wl,-undefined,dynamic_lookup")
else()
    set(LVNV_PLATFORM_NAME "lin")
    target_compile_definitions(757LVNAVPlus PRIVATE LIN=1)
endif()

set_target_properties(757LVNAVPlus PROPERTIES
    PREFIX ""
    SUFFIX ".xpl"
    OUTPUT_NAME "${LVNV_PLATFORM_NAME}"
    # The $<0:> generator expression prevents multi-config generators from
    # appending a per-config subdirectory, so CI always finds the binary at
    # build/dist/64/<platform>.xpl.
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist/64/$<0:>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist/64/$<0:>"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(757lvnv_tests
        tests/guidance_tests.cpp
        src/guidance.cpp
        src/config.cpp
    )
    target_include_directories(757lvnv_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_guidance COMMAND 757lvnv_tests)

    add_executable(757lvnv_cdu_tests
        tests/cdu_tests.cpp
        src/cdu_parser.cpp
    )
    target_include_directories(757lvnv_cdu_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_cdu_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_cdu_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_cdu COMMAND 757lvnv_cdu_tests)

    add_executable(757lvnv_cifp_tests
        tests/cifp_tests.cpp
        src/cifp_parser.cpp
        src/nav_database.cpp
    )
    target_include_directories(757lvnv_cifp_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_cifp_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_cifp_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_cifp COMMAND 757lvnv_cifp_tests)

    add_executable(757lvnv_procedure_tests
        tests/procedure_tests.cpp
        src/procedure_parser.cpp
        src/nav_database.cpp
    )
    target_include_directories(757lvnv_procedure_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_procedure_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_procedure_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_procedure COMMAND 757lvnv_procedure_tests)

    add_executable(757lvnv_procedure_route_tests
        tests/procedure_route_tests.cpp
        src/procedure_route.cpp
        src/procedure_parser.cpp
        src/nav_database.cpp
    )
    target_include_directories(757lvnv_procedure_route_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_procedure_route_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_procedure_route_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_procedure_route COMMAND 757lvnv_procedure_route_tests)

    add_executable(757lvnv_bank_tests
        tests/bank_tests.cpp
        src/bank_controller.cpp
    )
    target_include_directories(757lvnv_bank_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_bank_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_bank_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_bank COMMAND 757lvnv_bank_tests)

    # Active-index sequencing helpers (sequencing.h), header-only and free of
    # XPLM.  cdu_reader.cpp itself still has no unit coverage; this covers the
    # gate logic every index source goes through.
    add_executable(757lvnv_sequencing_tests
        tests/sequencing_tests.cpp
    )
    target_include_directories(757lvnv_sequencing_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_sequencing_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_sequencing_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_sequencing COMMAND 757lvnv_sequencing_tests)

    # Rudder turn-coordination helpers (rudder_controller.h), header-only and
    # free of XPLM.  Covers the law signs, deadband, clamp/slew, roll-rate
    # filter and the additive trim-base recovery.
    add_executable(757lvnv_rudder_tests
        tests/rudder_tests.cpp
    )
    target_include_directories(757lvnv_rudder_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_rudder_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_rudder_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_rudder COMMAND 757lvnv_rudder_tests)

    # RF entry: a straight leg ending at an RF arc must not treat the arc's
    # exit-fix chord as a fly-by corner (ported regression from LR330 RF).
    add_executable(757lvnv_rf_entry_tests
        tests/rf_entry_test.cpp
        src/guidance.cpp
        src/config.cpp
    )
    target_include_directories(757lvnv_rf_entry_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_rf_entry_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_rf_entry_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_rf_entry COMMAND 757lvnv_rf_entry_tests)

    # Dedicated FF757 RF bank law + physical arc identity / exit bridge
    # (ported reference from LR330 RF, with FF757 slow-roll damping). Header-only.
    add_executable(757lvnv_rf_bank_tests
        tests/rf_bank_tests.cpp
    )
    target_include_directories(757lvnv_rf_bank_tests PRIVATE src)
    if(MSVC)
        target_compile_options(757lvnv_rf_bank_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_rf_bank_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_rf_bank COMMAND 757lvnv_rf_bank_tests)

    # Staged LR330 full-LNAV migration (1.2.102): pure decision kernels are
    # copied verbatim into src/lr330 and kept host-tested before wiring them
    # into the FF757 CDU/RouteTrack adapter.  They are not yet called by the
    # plugin; these targets protect the reference logic while it is ported.
    add_executable(757lvnv_lr330_rf_advance_tests
        tests/lr330_rf_advance_test.cpp
    )
    target_include_directories(757lvnv_lr330_rf_advance_tests PRIVATE src/lr330)
    if(MSVC)
        target_compile_options(757lvnv_lr330_rf_advance_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_rf_advance_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_rf_advance COMMAND 757lvnv_lr330_rf_advance_tests)

    add_executable(757lvnv_lr330_route_book_merge_tests
        tests/lr330_route_book_merge_test.cpp
    )
    target_include_directories(757lvnv_lr330_route_book_merge_tests PRIVATE src/lr330)
    if(MSVC)
        target_compile_options(757lvnv_lr330_route_book_merge_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_route_book_merge_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_route_book_merge COMMAND 757lvnv_lr330_route_book_merge_tests)

    add_executable(757lvnv_lr330_route_reanchor_tests
        tests/lr330_route_reanchor_test.cpp
    )
    target_include_directories(757lvnv_lr330_route_reanchor_tests PRIVATE src/lr330)
    if(MSVC)
        target_compile_options(757lvnv_lr330_route_reanchor_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_route_reanchor_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_route_reanchor COMMAND 757lvnv_lr330_route_reanchor_tests)

    add_executable(757lvnv_lr330_flyby_bank_tests
        tests/lr330_flyby_bank_test.cpp
    )
    target_include_directories(757lvnv_lr330_flyby_bank_tests PRIVATE src/lr330 src)
    if(MSVC)
        target_compile_options(757lvnv_lr330_flyby_bank_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_flyby_bank_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_flyby_bank COMMAND 757lvnv_lr330_flyby_bank_tests)

    add_executable(757lvnv_lr330_cifp_rf_tests
        tests/lr330_cifp_rf_test.cpp
        src/lr330/cifp_rf.cpp
    )
    target_include_directories(757lvnv_lr330_cifp_rf_tests PRIVATE src/lr330 src)
    if(MSVC)
        target_compile_options(757lvnv_lr330_cifp_rf_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_cifp_rf_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_cifp_rf COMMAND 757lvnv_lr330_cifp_rf_tests)

    add_executable(757lvnv_lr330_shadow_route_tests
        tests/lr330_shadow_route_test.cpp
    )
    target_include_directories(757lvnv_lr330_shadow_route_tests PRIVATE src/lr330 src)
    if(MSVC)
        target_compile_options(757lvnv_lr330_shadow_route_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_shadow_route_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_shadow_route COMMAND 757lvnv_lr330_shadow_route_tests)

    add_executable(757lvnv_lr330_cdu_book_adapter_tests
        tests/lr330_cdu_book_adapter_test.cpp
    )
    target_include_directories(757lvnv_lr330_cdu_book_adapter_tests PRIVATE src/lr330 src)
    if(MSVC)
        target_compile_options(757lvnv_lr330_cdu_book_adapter_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(757lvnv_lr330_cdu_book_adapter_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME 757lvnv_lr330_cdu_book_adapter COMMAND 757lvnv_lr330_cdu_book_adapter_tests)
endif()

install(TARGETS 757LVNAVPlus
    LIBRARY DESTINATION "64"
    RUNTIME DESTINATION "64"
)
install(FILES
    README.md
    LICENSE
    CHANGELOG.md
    THIRD_PARTY_NOTICES.md
    NOTICE.md
    DESTINATION "."
)
install(FILES
    docs/DATAREFS.md
    docs/CONFIG.md
    docs/AIRCRAFT_STRUCTURE.md
    docs/USAGE.md
    DESTINATION "docs"
)
install(FILES
    licenses/libcxx-LICENSE.txt
    DESTINATION "licenses"
)
