# Opt-in generated-stock differential fixture for the profiled wait callers.
option(GA2D_SEMA_CALLERS_STOCK_PROOF "Compare native C05084/C05090 with generated stock" OFF)
if(GA2D_SEMA_CALLERS_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/sema-callers-stock")
        set(_binding "${_proof_dir}/ga2_stock_sema_callers.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_sema_callers_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_sema_callers_stock.py"
                "${GA2D_ROOT}/db/functions-${_disc}.tsv" "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated C05084/C05090 entry and continuation closures for ${_disc}"
            VERBATIM)
        set(_target "ga2d_sema_callers_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/tests/directed/sema_callers_stock_proof.cpp"
            "${GA2D_ROOT}/tests/sema_callers_stock_registry.cpp" "${_binding}"
            "${GA2D_ROOT}/src/sdk/w_semaphore_wait_callers.cpp"
            "${GA2D_ROOT}/src/sdk/w_semaphores.cpp"
            "${GA2D_ROOT}/src/sdk/n5k_intr.cpp"
            "${GA2D_ROOT}/src/sdk/w_t21_sce_sif.cpp"
            "${GA2D_ROOT}/src/sdk/n5k_dma.cpp"
            "${GA2D_ROOT}/src/common/n5a_small.cpp"
            "${GA2D_ROOT}/src/axl/n4a_gs.cpp")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(${_target} PRIVATE -O0 -fno-strict-aliasing -fwrapv -ffp-contract=off
                -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
            target_link_options(${_target} PRIVATE -Wl,--gc-sections)
        endif()
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
    endforeach()
endif()
