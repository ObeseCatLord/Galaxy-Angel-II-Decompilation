# Optional generated-stock parity runner for C04409 (tests/directed/c04409_event_stock_proof.cpp).
# Enable with -DGA2D_C04409_STOCK_PROOF=ON and build ga2d_c04409_stock_<disc>.
option(GA2D_C04409_STOCK_PROOF "Compare C04409 with its generated stock body on each configured disc" OFF)
if(GA2D_C04409_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        if(_disc STREQUAL "zettai")
            set(_stock_body "FUN_002177f0_0x2177f0.cpp")
        elseif(_disc STREQUAL "mugen-1")
            set(_stock_body "FUN_00231020_0x231020.cpp")
        elseif(_disc STREQUAL "mugen-2")
            set(_stock_body "FUN_002192a0_0x2192a0.cpp")
        elseif(_disc STREQUAL "eigou-1")
            set(_stock_body "FUN_0023dd20_0x23dd20.cpp")
        else()
            set(_stock_body "FUN_00232090_0x232090.cpp")
        endif()
        set(_proof_dir "${GA2D_GEN}/${_disc}/c04409-stock")
        set(_binding "${_proof_dir}/ga2_c04409_stock.inc")
        add_custom_command(
            OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_c04409_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_c04409_stock.py" "${GA2D_ROOT}/db/clusters.tsv"
                "${_reference_dir}/register_functions.cpp" "${_reference_dir}/${_stock_body}"
            COMMENT "ga2d: binding C04409 generated stock body for ${_disc}"
            VERBATIM)
        add_custom_target("ga2d_c04409_stock_bindings_${_id}" DEPENDS "${_binding}" "${GA2D_GEN}/${_disc}/ga2gen.h")
        set(_target "ga2d_c04409_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_ROOT}/tests/directed/c04409_event_stock_proof.cpp"
            "${GA2D_ROOT}/src/common/w_c04409.cpp"
            "${GA2D_ROOT}/src/sdk/n5k_intr.cpp"
            "${GA2D_ROOT}/src/sdk/w_wakeup_thread.cpp"
            "${_binding}" "${GA2D_GEN}/${_disc}/ga2gen.h")
        add_dependencies(${_target} "ga2d_c04409_stock_bindings_${_id}")
        target_compile_features(${_target} PRIVATE cxx_std_20)
        target_compile_definitions(${_target} PRIVATE GA2_DISC=${_disc_number})
        target_include_directories(${_target} PRIVATE "${_proof_dir}" "${_reference_dir}"
            "${GA2D_ROOT}/include" "${GA2D_ROOT}/src" "${GA2D_GEN}/${_disc}")
        target_link_libraries(${_target} PRIVATE ps2_runtime)
        if(NOT MSVC)
            target_compile_options(${_target} PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off
                -fno-fast-math -fsigned-char -ffunction-sections -fdata-sections)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i.86)$")
                target_compile_options(${_target} PRIVATE -msse4.1)
            endif()
            target_link_options(${_target} PRIVATE -Wl,--gc-sections)
        endif()
        set_target_properties(${_target} PROPERTIES UNITY_BUILD OFF)
    endforeach()
endif()
