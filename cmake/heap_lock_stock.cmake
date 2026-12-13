# Optional blocked-wait differential runner for the actual generated C05644/C05645 call tree.
option(GA2D_HEAP_LOCK_STOCK_PROOF "Compare native heap-lock waits with generated stock" OFF)
if(GA2D_HEAP_LOCK_STOCK_PROOF)
    if(NOT TARGET ps2_runtime)
        message(FATAL_ERROR "GA2D_HEAP_LOCK_STOCK_PROOF requires ps2_runtime")
    endif()
    if(NOT GA2_GENERATED_ROOT)
        message(FATAL_ERROR "Set GA2_GENERATED_ROOT to the private generated52 root for stock comparison")
    endif()
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "The heap-lock scheduler proof requires Linux EE fibers")
    endif()
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        if(NOT EXISTS "${_reference_dir}/register_functions.cpp")
            message(FATAL_ERROR "Missing private generated references: ${_reference_dir}/register_functions.cpp")
        endif()
        set(_proof_dir "${GA2D_GEN}/${_disc}/heap-lock-stock")
        set(_binding "${_proof_dir}/ga2_heap_lock_stock.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_heap_lock_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_heap_lock_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated heap-lock call tree for ${_disc}"
            VERBATIM)
        set(_target "ga2d_heap_lock_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/heap_lock_stock_proof.cpp"
            "${GA2D_ROOT}/src/lib/w_heap_lock.cpp"
            "${GA2D_ROOT}/src/sdk/w_get_thread_id.cpp"
            "${GA2D_ROOT}/src/sdk/w_semaphores.cpp"
            "${GA2D_ROOT}/src/sdk/w_crt0_semaphores.cpp"
            "${GA2D_ROOT}/src/sdk/w_kernel_syscall_table.cpp"
            "${_binding}" "${GA2D_GEN}/${_disc}/ga2gen.h")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2D_HEAP_LOCK_STOCK_PROOF=1 GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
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
