option(GA2D_DERIVED_RTTI_STOCK_PROOF "Compare native RTTI wrappers with private generated stock" OFF)
if(GA2D_DERIVED_RTTI_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/derived-rtti-proof")
        set(_binding "${_proof_dir}/ga2_derived_rtti_stock.inc")
        add_custom_command(
            OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_derived_rtti_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_derived_rtti_stock.py" "${GA2D_ROOT}/db/names.tsv"
                "${GA2D_ROOT}/db/clusters.tsv" "${_reference}/register_functions.cpp"
                "${GA2D_ROOT}/src/common/w_derived_rtti_addresses.inc"
                "${GA2D_ROOT}/src/common/w_derived_rtti_wrappers.inc"
            COMMENT "ga2d: binding stock derived RTTI initializers for ${_disc}"
            VERBATIM)
        set(_target "ga2d_derived_rtti_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/derived_rtti_stock_proof.cpp"
            "${GA2D_ROOT}/src/common/w_derived_rtti.cpp"
            "${GA2D_ROOT}/src/axl/w_frontier_flag.cpp"
            "${GA2D_ROOT}/src/axl/w_frontier_selected_word.cpp"
            "${GA2D_ROOT}/src/common/w_frontier_words.cpp"
            "${GA2D_ROOT}/src/common/w_derived_rtti_parents.cpp"
            "${GA2D_ROOT}/src/lib/w_camera_rtti_init.cpp"
            "${GA2D_ROOT}/src/lib/w_t22_lib.cpp"
            "${_binding}" "${GA2D_GEN}/${_disc}/ga2gen.h")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference}"
            "${GA2D_ROOT}/include" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        target_compile_options(${_target} PRIVATE -msse4.1 -fwrapv -fno-strict-aliasing
            -ffp-contract=off -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
        target_link_options(${_target} PRIVATE -Wl,--gc-sections)
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
    endforeach()
endif()
