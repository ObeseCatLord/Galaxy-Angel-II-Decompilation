# Attaches the decompiled game sources to the per-disc engine targets (ga2_<disc>) of the port's native build.
# Included from native/CMakeLists.txt when GA2_EXTRA_CMAKE points here; the engine targets exist by then.
#
#   tools/configure_runtime.sh -DGA2_EXTRA_CMAKE=<this file>
#
# For every disc in GA2_DISC_IDS: tools/thunkgen.py generates (at build time, into the build directory) the declarations
# and the registration table from db/names.tsv; src/**/*.cpp and the generated table are compiled once for that disc
# (-DGA2_DISC=<n>, namespace ga2d_<disc>) in an object library of their own and linked into ga2_<disc>. They are not
# part of the engine target's unity batches or precompiled header, so the flags below reach only this code.
#
# Only CMAKE_CURRENT_LIST_DIR is used to find files: nothing here depends on where the tree or the build live.
get_filename_component(GA2D_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(GA2D_GEN "${CMAKE_BINARY_DIR}/ga2d")

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Same order as GA2_DISC_IDS' canonical list (include/ga2/disc.h numbers them).
set(_ga2d_all_discs zettai mugen-1 mugen-2 eigou-1 eigou-2)
set(_ga2d_discs "")
foreach(_d IN LISTS GA2_DISC_IDS)
    string(REPLACE "-" "_" _id "${_d}")
    if(TARGET ga2_${_id})
        list(APPEND _ga2d_discs "${_d}")
    endif()
endforeach()

file(GLOB_RECURSE _ga2d_sources CONFIGURE_DEPENDS "${GA2D_ROOT}/src/*.cpp")
# src/snd is host sound code (libsd shim, later the SCREAM port): built once into ga2d_snd below, not once per disc.
list(FILTER _ga2d_sources EXCLUDE REGEX "/src/snd/")

# The program file name and entry of each disc come from the port's own list of verified builds.
set(_ga2d_builds_args "")
if(DEFINED _ga2_builds_json AND EXISTS "${_ga2_builds_json}")
    set(_ga2d_builds_args --builds "${_ga2_builds_json}")
endif()

# the thunks' inclusive charge (thunkgen import-inclusive), when recorded
set(_ga2d_inclusive "")
if(EXISTS "${GA2D_ROOT}/db/cycles_inclusive.tsv")
    set(_ga2d_inclusive "${GA2D_ROOT}/db/cycles_inclusive.tsv")
endif()

if(_ga2d_discs)
    string(REPLACE ";" "," _ga2d_disc_csv "${_ga2d_discs}")
    set(_ga2d_outputs "")
    foreach(_d IN LISTS _ga2d_discs)
        list(APPEND _ga2d_outputs "${GA2D_GEN}/${_d}/ga2gen.h" "${GA2D_GEN}/${_d}/ga2gen.cpp")
    endforeach()
    add_custom_command(
        OUTPUT ${_ga2d_outputs}
        COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/thunkgen.py" generate
                --db "${GA2D_ROOT}/db" --src "${GA2D_ROOT}/src" --out "${GA2D_GEN}"
                --discs "${_ga2d_disc_csv}" ${_ga2d_builds_args}
        DEPENDS "${GA2D_ROOT}/tools/thunkgen.py" "${GA2D_ROOT}/db/names.tsv" "${GA2D_ROOT}/db/clusters.tsv"
                "${GA2D_ROOT}/db/cycles.tsv" ${_ga2d_inclusive} ${_ga2d_sources}
        COMMENT "ga2d: generating thunks and registration tables"
        VERBATIM)
endif()

foreach(_d IN LISTS _ga2d_discs)
    string(REPLACE "-" "_" _id "${_d}")
    list(FIND _ga2d_all_discs "${_d}" _n)
    if(_n LESS 0)
        message(FATAL_ERROR "ga2d: unknown disc ${_d}")
    endif()
    add_library(ga2d_${_id} OBJECT "${GA2D_GEN}/${_d}/ga2gen.cpp" ${_ga2d_sources})
    target_compile_features(ga2d_${_id} PRIVATE cxx_std_20)
    target_compile_definitions(ga2d_${_id} PRIVATE GA2_DISC=${_n})
    target_include_directories(ga2d_${_id} PRIVATE "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_GEN}/${_d}")
    target_link_libraries(ga2d_${_id} PRIVATE ps2_runtime)
    # The semantic flags of the decompiled code (layouts and float behaviour must equal the reference's).
    if(MSVC)
        target_compile_options(ga2d_${_id} PRIVATE /fp:precise /J /Zc:__cplusplus)
    else()
        target_compile_options(ga2d_${_id} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i.86)$")
            target_compile_options(ga2d_${_id} PRIVATE -msse4.1)
        endif()
    endif()
    set_target_properties(ga2d_${_id} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
    target_sources(ga2_${_id} PRIVATE $<TARGET_OBJECTS:ga2d_${_id}>)
    add_dependencies(ga2_${_id} ga2d_${_id})
endforeach()

# The fixture checker (ga2_fixture_check, a target of the runtime tree) replays recorded calls against the same objects.
if(TARGET ga2_fixture_check)
    foreach(_d IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_d}")
        target_sources(ga2_fixture_check PRIVATE $<TARGET_OBJECTS:ga2d_${_id}>)
        add_dependencies(ga2_fixture_check ga2d_${_id})
    endforeach()
endif()

# The art-free tests of this tree (tests/*.cpp): disc_tests.cpp is compiled once per disc, with that disc's data addresses
# and its own copy of every native function; main.cpp runs them all. Built on request:  ninja ga2d_tests
file(GLOB _ga2d_test_sources CONFIGURE_DEPENDS "${GA2D_ROOT}/tests/disc_tests.cpp" "${GA2D_ROOT}/tests/n1_tests.cpp" "${GA2D_ROOT}/tests/n4_*.cpp" "${GA2D_ROOT}/tests/n5_*.cpp" "${GA2D_ROOT}/tests/n6_*.cpp" "${GA2D_ROOT}/tests/w_*.cpp")
if(_ga2d_test_sources AND _ga2d_discs AND TARGET ps2_runtime)
    set(_ga2d_test_objs "")
    foreach(_d IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_d}")
        list(FIND _ga2d_all_discs "${_d}" _n)
        add_library(ga2d_tests_${_id} OBJECT EXCLUDE_FROM_ALL ${_ga2d_test_sources})
        target_compile_features(ga2d_tests_${_id} PRIVATE cxx_std_20)
        target_compile_definitions(ga2d_tests_${_id} PRIVATE GA2_DISC=${_n})
        target_include_directories(ga2d_tests_${_id} PRIVATE "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_d}")
        target_link_libraries(ga2d_tests_${_id} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(ga2d_tests_${_id} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char)
        endif()
        set_target_properties(ga2d_tests_${_id} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
        add_dependencies(ga2d_tests_${_id} ga2d_${_id})
        list(APPEND _ga2d_test_objs $<TARGET_OBJECTS:ga2d_tests_${_id}> $<TARGET_OBJECTS:ga2d_${_id}>)
    endforeach()
    add_executable(ga2d_tests EXCLUDE_FROM_ALL "${GA2D_ROOT}/tests/main.cpp" ${_ga2d_test_objs})
    target_include_directories(ga2d_tests PRIVATE "${GA2D_ROOT}/include" "${GA2D_ROOT}/tests")
    target_compile_features(ga2d_tests PRIVATE cxx_std_20)
    target_link_libraries(ga2d_tests PRIVATE ps2_runtime)
endif()

# ga2d_arz_check <disc> < records: the native ARZ decoder of a disc over blocks fed by a private producer (tests/arz_offline.cpp).
if(_ga2d_discs AND TARGET ps2_runtime)
    set(_ga2d_arz_objs "")
    foreach(_d IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_d}")
        list(APPEND _ga2d_arz_objs $<TARGET_OBJECTS:ga2d_${_id}>)
    endforeach()
    add_executable(ga2d_arz_check EXCLUDE_FROM_ALL "${GA2D_ROOT}/tests/arz_offline.cpp" ${_ga2d_arz_objs})
    target_include_directories(ga2d_arz_check PRIVATE "${GA2D_ROOT}/include")
    target_compile_features(ga2d_arz_check PRIVATE cxx_std_20)
    target_link_libraries(ga2d_arz_check PRIVATE ps2_runtime)
    foreach(_d IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_d}")
        add_dependencies(ga2d_arz_check ga2d_${_id})
    endforeach()
endif()

# Host sound code (src/snd/**, include/ga2/snd): one static library, off the default build. The software SPU2 it drives
# is the runtime tree's ga2_spu_device_core. Tests: tests/snd/*.cpp, one executable each (ga2d_snd_<name>).
#   ninja ga2d_snd_libsd_tests
file(GLOB_RECURSE _ga2d_snd_sources CONFIGURE_DEPENDS "${GA2D_ROOT}/src/snd/*.cpp")
# snd_host_register.cpp registers the host sound driver with SndSystem at start-up: it is linked into the game as an object file (below), never from the archive.
list(FILTER _ga2d_snd_sources EXCLUDE REGEX "/src/snd/snd_host_register\\.cpp$")
if(_ga2d_snd_sources AND TARGET ga2_spu_device_core)
    add_library(ga2d_snd STATIC EXCLUDE_FROM_ALL ${_ga2d_snd_sources})
    target_compile_features(ga2d_snd PUBLIC cxx_std_20)
    target_include_directories(ga2d_snd PUBLIC "${GA2D_ROOT}/include")
    target_link_libraries(ga2d_snd PUBLIC ga2_spu_device_core)
    # The host sound system (task A6, src/snd/snd_host.cpp, tests/snd/play.cpp, host_tests.cpp) runs inside the runtime's SndSystem (ps2xIOP).
    if(TARGET ps2_iop)
        target_link_libraries(ga2d_snd PUBLIC ps2_iop)
    endif()
    set_target_properties(ga2d_snd PROPERTIES POSITION_INDEPENDENT_CODE ON)
    # the engine (task A3b) uses the module's structures through pointers into the arena, as the original does: the project's float and aliasing rules
    target_compile_options(ga2d_snd PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char)
    file(GLOB _ga2d_snd_tests CONFIGURE_DEPENDS "${GA2D_ROOT}/tests/snd/*.cpp")
    foreach(_t IN LISTS _ga2d_snd_tests)
        get_filename_component(_n "${_t}" NAME_WE)
        add_executable(ga2d_snd_${_n} EXCLUDE_FROM_ALL "${_t}")
        target_link_libraries(ga2d_snd_${_n} PRIVATE ga2d_snd)
    endforeach()
endif()

# GA2_SND=host (task A6): the game executables carry the host sound driver (the archive above plus the registration object).
if(_ga2d_snd_sources AND TARGET ga2_spu_device_core AND TARGET ps2_iop)
    add_library(ga2d_snd_register OBJECT "${GA2D_ROOT}/src/snd/snd_host_register.cpp")
    target_link_libraries(ga2d_snd_register PRIVATE ga2d_snd)
    set_target_properties(ga2d_snd_register PROPERTIES POSITION_INDEPENDENT_CODE ON UNITY_BUILD OFF)
    foreach(_d IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_d}")
        target_sources(ga2_${_id} PRIVATE $<TARGET_OBJECTS:ga2d_snd_register>)
        target_link_libraries(ga2_${_id} PRIVATE $<LINK_ONLY:ga2d_snd>)   # LINK_ONLY: no include or define reaches the game code, which would rebuild all of it
    endforeach()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/default_event_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/event_leaf_stock.cmake")

include("${CMAKE_CURRENT_LIST_DIR}/return_leaf_refs.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/derived_rtti_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/rpc_packet_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/init_event_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/special_event_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/heap_lock_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/c05801_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/copy_refs.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/c03414_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/geometry_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/early_refs.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/static_refs.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/c00975_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/c02356_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/c04409_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/link_order_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/sema_callers_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/timer_set_t2_stock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/w7_leaf_stock.cmake")
