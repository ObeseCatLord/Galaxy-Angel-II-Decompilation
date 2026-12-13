# Standalone generated/native proof with only the SetT2 slice.
option(GA2D_TIMER_SET_T2_STOCK_PROOF "Build the generated SetT2 and tail-wrapper stock oracle" OFF)
if(GA2D_TIMER_SET_T2_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/timer-set-t2-stock")
        set(_binding "${_proof_dir}/ga2_stock_timer_set_t2.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_timer_set_t2_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_timer_set_t2_stock.py"
                "${GA2D_ROOT}/db/functions-${_disc}.tsv" "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated SetT2 stock entries for ${_disc}"
            VERBATIM)
        set(_target "ga2d_timer_set_t2_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/src/sdk/w_timer_set_t2.cpp"
            "${GA2D_ROOT}/src/sdk/w_timer_set_next_compare.cpp"
            "${GA2D_ROOT}/src/sdk/w_timer_system_time_control.cpp"
            "${GA2D_ROOT}/src/sdk/w_t27_timer.cpp"
            "${GA2D_ROOT}/src/sdk/n5k_intr.cpp"
            "${GA2D_ROOT}/tests/directed/timer_set_t2_stock.cpp"
            "${GA2D_ROOT}/tests/timer_set_t2_stock_registry.cpp" "${_binding}")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(${_target} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off
                -fno-fast-math -fsigned-char)
        endif()
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
    endforeach()
endif()
