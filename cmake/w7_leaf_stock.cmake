# Optional stock/native comparison for the recovered libc parser group.
# C05679/80/81/82 are checked with their three direct callees; C05688 keeps
# the eight historical exponent-marker cases from 4c213e9.
option(GA2D_W7_LEAF_STOCK_PROOF "Compare recovered libc parser leaves with generated stock" OFF)
if(GA2D_W7_LEAF_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/w7-leaf-stock")
        set(_binding "${_proof_dir}/ga2_w7_leaf_stock.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_w7_leaf_stock.py"
                --thunks "${GA2D_GEN}/${_disc}/ga2gen.cpp"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_GEN}/${_disc}/ga2gen.cpp" "${GA2D_ROOT}/tools/gen_w7_leaf_stock.py"
                "${GA2D_ROOT}/db/clusters.tsv" "${GA2D_ROOT}/db/names.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding recovered libc parser bodies for ${_disc}"
            VERBATIM)
        set(_target "ga2d_guest_parser_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/tests/directed/w7_leaf_stock_proof.cpp"
            "${GA2D_ROOT}/src/lib/libc_strtol.cpp"
            "${GA2D_ROOT}/src/lib/w_printf_exponent.cpp"
            "${GA2D_ROOT}/src/lib/libc.cpp"
            "${GA2D_ROOT}/src/lib/n6f_libgcc.cpp"
            "${GA2D_ROOT}/src/lib/libc_host.cpp"
            "${_binding}")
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
