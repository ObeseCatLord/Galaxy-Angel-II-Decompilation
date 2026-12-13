# Optional stock comparison for the grid and projection routines.
option(GA2D_GEOMETRY_STOCK_PROOF "Compare geometry natives with generated stock" OFF)
if(GA2D_GEOMETRY_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/geometry-stock")
        set(_binding "${_proof_dir}/ga2_geometry_stock.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_geometry_stock.py"
                --thunks "${GA2D_GEN}/${_disc}/ga2gen.cpp"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_GEN}/${_disc}/ga2gen.cpp" "${GA2D_ROOT}/tools/gen_geometry_stock.py" "${GA2D_ROOT}/db/functions-${_disc}.tsv" "${GA2D_ROOT}/db/names.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated geometry bodies for ${_disc}"
            VERBATIM)
        set(_target "ga2d_geometry_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/tests/directed/geometry_stock.cpp"
            "${GA2D_ROOT}/src/game/luna_C01767.cpp"
            "${GA2D_ROOT}/src/game/n4c_small.cpp"
            "${GA2D_ROOT}/src/game/w_t1_small.cpp"
            "${GA2D_ROOT}/src/game/luna_C02338.cpp"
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
