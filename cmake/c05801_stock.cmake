# Optional all-disc comparison against generated52's registered C05801 call tree.
option(GA2D_C05801_STOCK_PROOF "Compare native C05801 with generated stock" OFF)
if(GA2D_C05801_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/c05801-stock")
        set(_binding "${_proof_dir}/ga2_stock_C05801.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c05801_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c05801_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated C05801 call and continuation closures for ${_disc}"
            VERBATIM)
        set(_target "ga2d_reentrant_sbrk_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/tests/directed/c05801_stock_proof.cpp"
            "${GA2D_ROOT}/tests/c05801_stock_registry.cpp" "${_binding}"
            "${GA2D_ROOT}/src/lib/w_sbrk.cpp"
            "${GA2D_ROOT}/src/sdk/w_end_of_heap.cpp"
            "${GA2D_ROOT}/src/common/w_frontier_words.cpp")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2D_C05801_STOCK_PROOF=1 GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(${_target} PRIVATE -O0 -fno-strict-aliasing -fwrapv -ffp-contract=off
                -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
            target_link_options(${_target} PRIVATE -Wl,--gc-sections)
        endif()
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
        set(_umod_binding "${_proof_dir}/ga2_stock_umod.inc")
        add_custom_command(OUTPUT "${_umod_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c05801_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}"
                --umod --out "${_umod_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c05801_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated C06056 unsigned remainder for ${_disc}"
            VERBATIM)
        set(_umod_target "ga2d_umod_stock_${_id}")
        add_executable(${_umod_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h" "${_umod_binding}"
            "${GA2D_ROOT}/tests/directed/umoddi3_stock_proof.cpp"
            "${GA2D_ROOT}/tests/c05801_stock_registry.cpp"
            "${GA2D_ROOT}/src/lib/w_umoddi3_guest.cpp")
        target_compile_features(${_umod_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_umod_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_umod_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_umod_target} PRIVATE ps2_runtime)
        set_target_properties(${_umod_target} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
        set(_file_binding "${_proof_dir}/ga2_stock_file_stubs.inc")
        add_custom_command(OUTPUT "${_file_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c05801_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}"
                --file-stubs --out "${_file_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c05801_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated stdio file entries for ${_disc}"
            VERBATIM)
        foreach(_file_suite IN ITEMS io_ring io_read_v2 terminal_init terminal_send terminal_write terminal_file_write terminal_callback terminal_receive terminal_diagnostic)
            if(_file_suite STREQUAL "io_read_v2")
                set(_file_test io_read)
                set(_file_sources "${GA2D_ROOT}/src/common/w_t32_small.cpp" "${GA2D_ROOT}/src/lib/w_terminal_read.cpp")
            elseif(_file_suite STREQUAL "terminal_init" OR _file_suite STREQUAL "terminal_send" OR _file_suite STREQUAL "terminal_write" OR _file_suite STREQUAL "terminal_file_write" OR _file_suite STREQUAL "terminal_callback" OR _file_suite STREQUAL "terminal_receive" OR _file_suite STREQUAL "terminal_diagnostic")
                set(_file_test ${_file_suite})
                if(_file_suite STREQUAL "terminal_write" OR _file_suite STREQUAL "terminal_file_write" OR _file_suite STREQUAL "terminal_callback")
                    set(_file_test terminal_send)
                endif()
                set(_file_sources "${GA2D_ROOT}/src/common/w_t32_small.cpp" "${GA2D_ROOT}/src/lib/w_terminal_init.cpp"
                    "${GA2D_ROOT}/src/lib/w_terminal_read.cpp" "${GA2D_ROOT}/src/sdk/n5k_intr.cpp"
                    "${GA2D_ROOT}/src/lib/w_file_stubs.cpp" "${GA2D_ROOT}/src/lib/w_diagnostic_wrapper.cpp")
                # Every terminal target links w_terminal_init.cpp, including
                # the formatter continuations and their guest arithmetic.
                list(APPEND _file_sources
                    "${GA2D_ROOT}/src/lib/w_umoddi3_guest.cpp" "${GA2D_ROOT}/src/lib/softfloat.cpp"
                    "${GA2D_ROOT}/src/lib/n5a_libgcc.cpp" "${GA2D_ROOT}/src/lib/libc.cpp"
                    "${GA2D_ROOT}/src/lib/w_signed_decimal_guest.cpp")
            else()
                set(_file_test file_stubs)
                set(_file_sources "${GA2D_ROOT}/src/lib/w_file_stubs.cpp")
            endif()
            set(_file_target "ga2d_${_file_suite}_stock_${_id}")
            add_executable(${_file_target} EXCLUDE_FROM_ALL
                "${GA2D_GEN}/${_disc}/ga2gen.h" "${_file_binding}"
                "${GA2D_ROOT}/tests/directed/${_file_test}_stock_proof.cpp"
                "${GA2D_ROOT}/tests/c05801_stock_registry.cpp"
                "${GA2D_ROOT}/src/lib/w_io_ring.cpp"
                ${_file_sources}
                "${GA2D_ROOT}/src/common/w_frontier_words.cpp"
                "${GA2D_ROOT}/src/common/w_return_leaves.cpp")
            target_compile_features(${_file_target} PRIVATE cxx_std_20)
            target_compile_definitions(${_file_target} PRIVATE GA2_DISC=${_disc_number})
            target_include_directories(${_file_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
                "${GA2D_ROOT}/include" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
            target_link_libraries(${_file_target} PRIVATE ps2_runtime)
            if(NOT MSVC)
                target_compile_options(${_file_target} PRIVATE -O0 -fno-strict-aliasing -fwrapv -ffp-contract=off
                    -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
                target_link_options(${_file_target} PRIVATE -Wl,--gc-sections)
            endif()
            set_target_properties(${_file_target} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
        endforeach()

        foreach(_operation IN ITEMS trim free grow alloc callers free-signal record-table stream-record stream-buffer aligned stream-write)
            set(_heap_binding "${_proof_dir}/ga2_stock_malloc_${_operation}.inc")
            add_custom_command(OUTPUT "${_heap_binding}"
                COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c05801_stock.py"
                    --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}"
                    --${_operation} --out "${_heap_binding}"
                DEPENDS "${GA2D_ROOT}/tools/gen_c05801_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv"
                    "${GA2D_ROOT}/db/data-${_disc}.tsv" "${_reference_dir}/register_functions.cpp"
                COMMENT "ga2d: binding generated malloc ${_operation} and allocator closures for ${_disc}"
                VERBATIM)
            set(_heap_test_operation "${_operation}")
            if(_operation STREQUAL "trim")
                set(_heap_target "ga2d_malloc_trim_v2_stock_${_id}")
                set(_heap_source)
            else()
                set(_heap_target "ga2d_malloc_${_operation}_stock_${_id}")
                set(_heap_source "${GA2D_ROOT}/src/lib/w_malloc_free.cpp")
                if(_operation STREQUAL "grow")
                    set(_heap_target "ga2d_malloc_grow_v2_stock_${_id}")
                    list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_malloc_grow.cpp")
                elseif(_operation MATCHES "^(alloc|callers|free-signal|record-table|stream-record|stream-buffer|aligned|stream-write)$")
                    list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_malloc_grow.cpp" "${GA2D_ROOT}/src/lib/w_malloc.cpp")
                    if(_operation STREQUAL "alloc")
                        set(_heap_target "ga2d_malloc_alloc_v2_stock_${_id}")
                    elseif(_operation STREQUAL "aligned")
                        set(_heap_target "ga2d_aligned_stock_${_id}")
                        set(_heap_test_operation alloc)
                        list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_memalign.cpp"
                            "${GA2D_ROOT}/src/lib/w_umoddi3_guest.cpp")
                    elseif(_operation MATCHES "^(record-table|stream-record|stream-buffer|stream-write)$")
                        set(_heap_target "ga2d_record_table_stock_${_id}")
                        set(_heap_test_operation alloc)
                        list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_alloc_record_table.cpp"
                            "${GA2D_ROOT}/src/lib/libc.cpp"
                            "${GA2D_ROOT}/src/lib/w_t22_lib.cpp" "${GA2D_ROOT}/src/lib/w_t32_init.cpp")
                        if(_operation STREQUAL "stream-record")
                            set(_heap_target "ga2d_stream_record_stock_${_id}")
                        elseif(_operation STREQUAL "stream-buffer" OR _operation STREQUAL "stream-write")
                            if(_operation STREQUAL "stream-write")
                                set(_heap_target "ga2d_stream_write_v2_stock_${_id}")
                            else()
                                set(_heap_target "ga2d_stream_buffer_v2_stock_${_id}")
                            endif()
                            list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_stream_buffer.cpp"
                                "${GA2D_ROOT}/src/sdk/w_t32_sdk.cpp" "${GA2D_ROOT}/src/sdk/w_t21_sce_small.cpp")
                        endif()
                    else()
                        set(_heap_target "ga2d_malloc_callers_v2_stock_${_id}")
                        if(_operation STREQUAL "free-signal")
                            set(_heap_target "ga2d_free_signal_stock_${_id}")
                        endif()
                        set(_heap_test_operation alloc)
                        list(APPEND _heap_source "${GA2D_ROOT}/src/lib/w_malloc_callers.cpp")
                    endif()
                endif()
            endif()
            add_executable(${_heap_target} EXCLUDE_FROM_ALL
                "${GA2D_GEN}/${_disc}/ga2gen.h" "${_heap_binding}"
                "${GA2D_ROOT}/tests/directed/malloc_${_heap_test_operation}_stock_proof.cpp"
                "${GA2D_ROOT}/tests/c05801_stock_registry.cpp"
                "${GA2D_ROOT}/src/lib/w_malloc_trim.cpp" ${_heap_source}
                "${GA2D_ROOT}/src/lib/w_sbrk.cpp"
                "${GA2D_ROOT}/src/lib/w_heap_lock.cpp"
                "${GA2D_ROOT}/src/sdk/w_end_of_heap.cpp"
                "${GA2D_ROOT}/src/sdk/w_get_thread_id.cpp"
                "${GA2D_ROOT}/src/sdk/w_semaphores.cpp"
                "${GA2D_ROOT}/src/common/w_frontier_words.cpp")
            target_compile_features(${_heap_target} PRIVATE cxx_std_20)
            target_compile_definitions(${_heap_target} PRIVATE GA2_DISC=${_disc_number})
            if(_operation STREQUAL "callers" OR _operation STREQUAL "free-signal")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_MALLOC_CALLERS=1)
            endif()
            if(_operation STREQUAL "free-signal")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_FREE_SIGNAL=1)
            endif()
            if(_operation MATCHES "^(record-table|stream-record|stream-buffer|stream-write)$")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_RECORD_TABLE=1)
            endif()
            if(_operation MATCHES "^(stream-record|stream-buffer|stream-write)$")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_STREAM_RECORD=1)
            endif()
            if(_operation STREQUAL "stream-buffer" OR _operation STREQUAL "stream-write")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_STREAM_BUFFER=1)
            endif()
            if(_operation STREQUAL "aligned")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_ALIGNED=1)
            endif()
            if(_operation STREQUAL "stream-write")
                target_compile_definitions(${_heap_target} PRIVATE GA2D_PROVE_STREAM_WRITE=1)
            endif()
            target_include_directories(${_heap_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
                "${GA2D_ROOT}/include" "${GA2D_ROOT}/tests" "${GA2D_GEN}/${_disc}")
            target_link_libraries(${_heap_target} PRIVATE ps2_runtime)
            if(NOT MSVC)
                target_compile_options(${_heap_target} PRIVATE -O0 -fno-strict-aliasing -fwrapv -ffp-contract=off
                    -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
                target_link_options(${_heap_target} PRIVATE -Wl,--gc-sections)
            endif()
            set_target_properties(${_heap_target} PROPERTIES UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
        endforeach()
    endforeach()
endif()
