# Optional actual-generated C03414 oracle for the three discs carrying this body.
option(GA2D_C03414_STOCK_PROOF "Compare C03414 native and generated stock execution" OFF)
if(GA2D_C03414_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN ITEMS mugen-1 eigou-1 eigou-2)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_discs "${_disc}" _disc_index)
        if(_disc_index LESS 0)
            continue()
        endif()
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/c03414-stock")
        set(_binding "${_proof_dir}/ga2_stock_C03414.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c03414_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c03414_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated C03414 fragments for ${_disc}"
            VERBATIM)
        set(_target "ga2d_c03414_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL "${GA2D_ROOT}/tests/directed/c03414_stock_proof.cpp"
            "${GA2D_ROOT}/tests/c03414_stock_registry.cpp" "${_binding}" $<TARGET_OBJECTS:ga2d_${_id}>)
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2D_C03414_STOCK_PROOF=1 GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(${_target} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char)
        endif()
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
        add_dependencies(${_target} ga2d_${_id})
    endforeach()
endif()
