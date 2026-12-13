# Standalone generated/native C00371 and local wrapper proof.
option(GA2D_LINK_ORDER_STOCK_PROOF "Build the generated C00371/C00386/C00387 stock oracle" OFF)
if(GA2D_LINK_ORDER_STOCK_PROOF AND TARGET ps2_runtime)
    foreach(_disc IN LISTS _ga2d_discs)
        string(REPLACE "-" "_" _id "${_disc}")
        list(FIND _ga2d_all_discs "${_disc}" _disc_number)
        set(_reference_dir "${GA2_GENERATED_ROOT}/${_disc}")
        set(_proof_dir "${GA2D_GEN}/${_disc}/link-order-stock")
        set(_binding "${_proof_dir}/ga2_stock_link_order.inc")
        add_custom_command(OUTPUT "${_binding}"
            COMMAND "${Python3_EXECUTABLE}" -I "${GA2D_ROOT}/tools/gen_link_order_stock.py"
                --db "${GA2D_ROOT}/db" --generated "${GA2_GENERATED_ROOT}" --disc "${_disc}" --out "${_binding}"
            DEPENDS "${GA2D_ROOT}/tools/gen_link_order_stock.py"
                "${GA2D_ROOT}/db/functions-${_disc}.tsv" "${GA2D_ROOT}/db/names.tsv"
                "${_reference_dir}/register_functions.cpp"
            COMMENT "ga2d: binding generated link-order stock entries for ${_disc}"
            VERBATIM)
        set(_target "ga2d_link_order_stock_${_id}")
        add_executable(${_target} EXCLUDE_FROM_ALL
            "${GA2D_GEN}/${_disc}/ga2gen.h"
            "${GA2D_ROOT}/src/common/w_link_order.cpp"
            "${GA2D_ROOT}/src/lib/libc.cpp"
            "${GA2D_ROOT}/src/lib/libc_host.cpp"
            "${GA2D_ROOT}/tests/directed/link_order_stock.cpp"
            "${GA2D_ROOT}/tests/link_order_stock_registry.cpp" "${_binding}")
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
