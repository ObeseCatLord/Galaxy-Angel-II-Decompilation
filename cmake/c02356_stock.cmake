# Optional generated-stock comparison for C02356 and its call-closed wrappers.
option(GA2D_C02356_STOCK_PROOF "Compare the projection natives with generated stock" OFF)
if(GA2D_C02356_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/c02356-stock")
        set(_binding "${_proof_dir}/ga2_stock_C02356.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c02356_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c02356_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding C02356 generated-stock call and continuation closures for ${_disc}"
            VERBATIM)
        add_executable(ga2d_c02356_stock_${_id} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/tests/directed/c02356_stock_proof.cpp"
            "${GA2D_ROOT}/tests/c02356_stock_registry.cpp" "${_binding}"
            "${GA2D_ROOT}/src/game/w_c02356_project.cpp"
            "${GA2D_ROOT}/src/game/w_c02225_c06926_project_wrappers.cpp"
            "${GA2D_ROOT}/src/game/w_t1_small.cpp")
        target_compile_features(ga2d_c02356_stock_${_id} PRIVATE cxx_std_20)
        target_compile_definitions(ga2d_c02356_stock_${_id} PRIVATE GA2D_C02356_STOCK_PROOF=1 GA2_DISC=${_disc_number})
        target_include_directories(ga2d_c02356_stock_${_id} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
        target_link_libraries(ga2d_c02356_stock_${_id} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(ga2d_c02356_stock_${_id} PRIVATE -O0 -fno-strict-aliasing -fwrapv
                -ffp-contract=off -fno-fast-math -fsigned-char -msse4.1 -ffunction-sections -fdata-sections)
            target_link_options(ga2d_c02356_stock_${_id} PRIVATE -Wl,--gc-sections)
        endif()
        set_target_properties(ga2d_c02356_stock_${_id} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
    endforeach()
endif()
