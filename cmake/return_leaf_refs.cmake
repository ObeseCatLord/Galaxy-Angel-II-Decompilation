# Optional directed execution against the real per-disc generated reference.
# The extracts stay private. No generated reference sources are copied into this tree.
option(GA2D_RETURN_LEAF_REFERENCE_CHECK "Run directed return-leaf reference tests" OFF)
if(GA2D_RETURN_LEAF_REFERENCE_CHECK AND TARGET ga2d_tests)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_test_dir "${GA2D_GEN}/${_disc}/return-proof")
        set(_test_include "${_test_dir}/ga2_return_references.inc")
        add_custom_command(
            OUTPUT "${_test_include}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_return_leaf_refs.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}"
                --disc "${_disc}" --out "${_test_include}"
            DEPENDS "${GA2D_ROOT}/tools/gen_return_leaf_refs.py" "${GA2D_ROOT}/tools/thunkgen.py"
                "${GA2D_ROOT}/db/names.tsv"
                "${GA2D_ROOT}/db/clusters.tsv" "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding directed return-leaf references for ${_disc}"
            VERBATIM)
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_target ga2d_return_leaf_refs_${_id})
        add_library(${_target} OBJECT EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/return_leaf_reference_tests.cpp" "${_test_include}")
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
