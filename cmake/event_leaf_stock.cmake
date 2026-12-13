option(GA2D_EVENT_LEAF_STOCK_PROOF "Compare event handlers with private generated stock" OFF)
if(GA2D_EVENT_LEAF_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/event-leaf-proof")
        set(_binding "${_proof_dir}/ga2_event_leaf_stock.inc")
        add_custom_command(
            OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_event_leaf_stock.py"
                --db "${GA2D_ROOT}/db" --thunks "${GA2D_GEN}/${_disc}/ga2gen.cpp" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_event_leaf_stock.py" "${GA2D_GEN}/${_disc}/ga2gen.cpp"
                "${GA2D_ROOT}/src/common/w_event_word_leaves.cpp" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${GA2D_ROOT}/db/names.tsv" "${GA2D_ROOT}/db/clusters.tsv" "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding stock event handlers for ${_disc}"
            VERBATIM)
        set(_target "ga2d_event_leaf_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/event_leaf_stock_proof.cpp"
            "${GA2D_ROOT}/src/common/w_event_word_leaves.cpp"
            "${_binding}" "${GA2D_GEN}/${_disc}/ga2gen.h")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        target_compile_options(${_target} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off
            -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i.86)$")
            target_compile_options(${_target} PRIVATE -msse4.1)
        endif()
        target_link_options(${_target} PRIVATE -Wl,--gc-sections)
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
    endforeach()
endif()
