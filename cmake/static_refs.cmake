# Optional directed execution against the real per-disc generated reference.
# The extracts stay private. No generated reference sources are copied into this tree.
option(GA2D_STATIC_REFERENCE_CHECK "Run directed static reference tests" OFF)
set(GA2D_MUGEN2_RETURN_SLICE "" CACHE FILEPATH "Mugen 2 executable bytes at [0x1bffe8, 0x1c0004)")
if(GA2D_STATIC_REFERENCE_CHECK AND TARGET ga2d_tests)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_test_dir "${GA2D_GEN}/${_disc}/static-proof")
        set(_test_include "${_test_dir}/ga2_static_references.inc")
        set(_split_args "")
        set(_split_dep "")
        if(_disc STREQUAL "mugen-2" AND GA2D_MUGEN2_RETURN_SLICE)
            add_executable(ga2d_emit_split EXCLUDE_FROM_ALL "${GA2D_ROOT}/tests/directed/emit_split_return.cpp")
            target_compile_features(ga2d_emit_split PRIVATE cxx_std_20)
            target_link_libraries(ga2d_emit_split PRIVATE ps2_recomp_lib)
            set(_split_dep "${_test_dir}/ga2_split_return.inc")
            add_custom_command(OUTPUT "${_split_dep}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${_test_dir}"
                COMMAND ga2d_emit_split "${GA2D_MUGEN2_RETURN_SLICE}" "${_split_dep}"
                DEPENDS ga2d_emit_split "${GA2D_MUGEN2_RETURN_SLICE}"
                VERBATIM)
            set(_split_args --split-slice "${GA2D_MUGEN2_RETURN_SLICE}")
        endif()
        add_custom_command(
            OUTPUT "${_test_include}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_static_refs.py"
                --thunks "${GA2D_GEN}/${_disc}/ga2gen.cpp" --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}"
                --disc "${_disc}" --out "${_test_include}" ${_split_args}
            DEPENDS ${_split_dep} "${GA2D_ROOT}/tools/gen_static_refs.py" "${GA2D_GEN}/${_disc}/ga2gen.cpp" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${GA2D_ROOT}/db/names.tsv"
                "${GA2D_ROOT}/db/clusters.tsv" "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding directed static references for ${_disc}"
            VERBATIM)
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_target ga2d_static_refs_${_id})
        add_library(${_target} OBJECT EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/static_reference_tests.cpp" "${_test_include}")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${GA2D_ROOT}/include" "${GA2D_ROOT}/tests"
            "${GA2D_GEN}/${_disc}" "${_test_dir}" "${_reference_dir}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
        add_dependencies(${_target} ga2d_${_id})
        target_sources(ga2d_tests PRIVATE $<TARGET_OBJECTS:${_target}>)
    endforeach()
endif()
