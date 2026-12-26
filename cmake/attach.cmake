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

# The header split: ga2gen.h holds only the names rows of a base revision, byte for byte what that revision generates,
# and ga2gen_slice.h the rows added since. Files that are new since the base get ga2gen_slice.h force-included; files that
# existed then compile exactly as in the base's build and hit the compiler cache, whatever is added later. An old file that
# is edited to use a newer name includes "ga2gen_slice.h" itself (it is always generated, empty without a split).
# GA2D_SLICE_BASE is a revision, empty (no split: every row in ga2gen.h), or "auto" (the default): the revision recorded in
# cmake/header_base.txt when this repository has it, else no split. The recorded base moves forward every few waves, after
# a build without the split (docs/MILESTONES.md, "Header base").
set(GA2D_SLICE_BASE "auto" CACHE STRING "base revision for the ga2gen.h / ga2gen_slice.h split (auto, a revision, or empty)")
set(_ga2d_base_rev "")
if(GA2D_SLICE_BASE STREQUAL "auto")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${GA2D_ROOT}/cmake/header_base.txt")
    if(EXISTS "${GA2D_ROOT}/cmake/header_base.txt")
        file(STRINGS "${GA2D_ROOT}/cmake/header_base.txt" _ga2d_base_rev REGEX "^[0-9a-f]+$" LIMIT_COUNT 1)
        execute_process(COMMAND git -C "${GA2D_ROOT}" cat-file -e "${_ga2d_base_rev}^{commit}"
                        OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc)
        if(NOT _rc EQUAL 0)
            set(_ga2d_base_rev "") # a snapshot without this history (the public export)
        endif()
    endif()
elseif(GA2D_SLICE_BASE)
    execute_process(COMMAND git -C "${GA2D_ROOT}" rev-parse --verify "${GA2D_SLICE_BASE}^{commit}"
                    OUTPUT_VARIABLE _ga2d_base_rev OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "ga2d: GA2D_SLICE_BASE ${GA2D_SLICE_BASE} is not a commit")
    endif()
endif()
set(_ga2d_base_args "")
set(_ga2d_base_dep "")
set(_ga2d_base_files "")
if(_ga2d_base_rev)
    file(MAKE_DIRECTORY "${GA2D_GEN}")
    set(_ga2d_base_names "${GA2D_GEN}/base-names.tsv")
    execute_process(COMMAND git -C "${GA2D_ROOT}" show "${_ga2d_base_rev}:db/names.tsv"
                    OUTPUT_FILE "${_ga2d_base_names}.new" RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "ga2d: cannot read db/names.tsv at ${_ga2d_base_rev}")
    endif()
    file(COPY_FILE "${_ga2d_base_names}.new" "${_ga2d_base_names}" ONLY_IF_DIFFERENT)
    execute_process(COMMAND git -C "${GA2D_ROOT}" ls-tree -r --name-only "${_ga2d_base_rev}" -- src tests
                    OUTPUT_VARIABLE _ga2d_base_files OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REPLACE "\n" ";" _ga2d_base_files "${_ga2d_base_files}")
    string(SUBSTRING "${_ga2d_base_rev}" 0 10 _ga2d_base_short)
    set(_ga2d_base_args --base "${_ga2d_base_names}" --base-label "${_ga2d_base_short}")
    set(_ga2d_base_dep "${_ga2d_base_names}")
    message(STATUS "ga2d: slice header split against ${_ga2d_base_short}")
endif()
# An optional second cutoff keeps the original slice and its compile flags stable.
set(GA2D_BATCH_BASE "" CACHE STRING "Revision freezing ga2gen_slice.h (empty disables ga2gen_batch.h)")
if(NOT GA2D_BATCH_BASE STREQUAL "")
    if(NOT _ga2d_base_rev OR MSVC)
        message(FATAL_ERROR "GA2D_BATCH_BASE requires a resolved slice base and -include support")
    endif()
    execute_process(COMMAND git -C "${GA2D_ROOT}" rev-parse --verify --end-of-options "${GA2D_BATCH_BASE}^{commit}"
                    OUTPUT_VARIABLE _ga2d_batch_rev OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "ga2d: GA2D_BATCH_BASE ${GA2D_BATCH_BASE} is not a commit")
    endif()
    execute_process(COMMAND git -C "${GA2D_ROOT}" merge-base --is-ancestor "${_ga2d_base_rev}" "${_ga2d_batch_rev}"
                    RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "ga2d: GA2D_BATCH_BASE must descend from the slice base")
    endif()
    set(_ga2d_batch_db "${GA2D_GEN}/batch-base")
    file(MAKE_DIRECTORY "${_ga2d_batch_db}")
    foreach(_table IN ITEMS names.tsv clusters.tsv)
        set(_snapshot "${_ga2d_batch_db}/${_table}")
        execute_process(COMMAND git -C "${GA2D_ROOT}" show "${_ga2d_batch_rev}:db/${_table}"
                        OUTPUT_FILE "${_snapshot}.new" COMMAND_ERROR_IS_FATAL ANY)
        file(COPY_FILE "${_snapshot}.new" "${_snapshot}" ONLY_IF_DIFFERENT)
        list(APPEND _ga2d_base_dep "${_snapshot}")
    endforeach()
    execute_process(COMMAND git -C "${GA2D_ROOT}" ls-tree -r --name-only "${_ga2d_batch_rev}" -- src tests
                    OUTPUT_VARIABLE _ga2d_batch_files OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    string(REPLACE "\n" ";" _ga2d_batch_files "${_ga2d_batch_files}")
    string(SUBSTRING "${_ga2d_batch_rev}" 0 10 _ga2d_batch_short)
    list(APPEND _ga2d_base_args --batch-base "${_ga2d_batch_db}" --batch-label "${_ga2d_batch_short}")
    message(STATUS "ga2d: batch header split against ${_ga2d_batch_short}")
endif()

# Force-include the appropriate header into sources added after the slice base.
function(_ga2d_force_slice_header)
    if(NOT _ga2d_base_rev OR MSVC)
        return()
    endif()
    foreach(_f IN LISTS ARGN)
        file(RELATIVE_PATH _rel "${GA2D_ROOT}" "${_f}")
        if(NOT _rel IN_LIST _ga2d_base_files)
            set(_header ga2gen_slice.h)
            if(NOT GA2D_BATCH_BASE STREQUAL "" AND NOT _rel IN_LIST _ga2d_batch_files)
                set(_header ga2gen_batch.h)
            endif()
            set_property(SOURCE "${_f}" APPEND PROPERTY COMPILE_OPTIONS "-include" "${_header}")
        endif()
    endforeach()
endfunction()

# the thunks' inclusive charge (thunkgen import-inclusive), when recorded
set(_ga2d_inclusive "")
if(EXISTS "${GA2D_ROOT}/db/cycles_inclusive.tsv")
    set(_ga2d_inclusive "${GA2D_ROOT}/db/cycles_inclusive.tsv")
endif()

if(_ga2d_discs)
    string(REPLACE ";" "," _ga2d_disc_csv "${_ga2d_discs}")
    set(_ga2d_outputs "")
    foreach(_d IN LISTS _ga2d_discs)
        list(APPEND _ga2d_outputs "${GA2D_GEN}/${_d}/ga2gen.h" "${GA2D_GEN}/${_d}/ga2gen_slice.h" "${GA2D_GEN}/${_d}/ga2gen.cpp")
        if(NOT GA2D_BATCH_BASE STREQUAL "")
            list(APPEND _ga2d_outputs "${GA2D_GEN}/${_d}/ga2gen_batch.h")
        endif()
    endforeach()
    add_custom_command(
        OUTPUT ${_ga2d_outputs}
        COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/thunkgen.py" generate
                --db "${GA2D_ROOT}/db" --src "${GA2D_ROOT}/src" --out "${GA2D_GEN}"
                --discs "${_ga2d_disc_csv}" ${_ga2d_builds_args} ${_ga2d_base_args}
        DEPENDS "${GA2D_ROOT}/tools/thunkgen.py" "${GA2D_ROOT}/db/names.tsv" "${GA2D_ROOT}/db/clusters.tsv" ${_ga2d_base_dep}
                "${GA2D_ROOT}/db/cycles.tsv" ${_ga2d_inclusive} ${_ga2d_sources}
        COMMENT "ga2d: generating thunks and registration tables"
        VERBATIM)
endif()

_ga2d_force_slice_header(${_ga2d_sources})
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
    # A function table for the opaque functions (without one no fixture of a disc that has any can be checked).
    if(EXISTS "${GA2D_ROOT}/tests/w_t80_table.cpp")
        add_library(ga2d_check_table OBJECT "${GA2D_ROOT}/tests/w_t80_table.cpp")
        target_compile_definitions(ga2d_check_table PRIVATE GA2_DISC=0)
        target_link_libraries(ga2d_check_table PRIVATE ps2_runtime)
        target_sources(ga2_fixture_check PRIVATE $<TARGET_OBJECTS:ga2d_check_table>)
    endif()
endif()

# The art-free tests of this tree (tests/*.cpp): disc_tests.cpp is compiled once per disc, with that disc's data addresses
# and its own copy of every native function; main.cpp runs them all. Built on request:  ninja ga2d_tests
file(GLOB _ga2d_test_sources CONFIGURE_DEPENDS "${GA2D_ROOT}/tests/disc_tests.cpp" "${GA2D_ROOT}/tests/n1_tests.cpp" "${GA2D_ROOT}/tests/n4_*.cpp" "${GA2D_ROOT}/tests/n5_*.cpp" "${GA2D_ROOT}/tests/n6_*.cpp" "${GA2D_ROOT}/tests/w_*.cpp")
if(_ga2d_test_sources AND _ga2d_discs AND TARGET ps2_runtime)
    _ga2d_force_slice_header(${_ga2d_test_sources})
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
