set(LIB_COMMON_NAME common)

add_library(common_utils)

target_sources(common_utils PUBLIC 

        FILE_SET CXX_MODULES
        FILES
        utils/utils_module.ixx
        utils/enum_util.ixx
)
add_library(${LIB_COMMON_NAME} STATIC
        alignment.h
        alignment.hpp
        assert.hpp
        bit_cast.h
        bit_field.hpp
        bit_util.h
        common_funcs.hpp
        common_types.hpp
        div_ceil.hpp
        error.hpp
        error.cpp
        file.cpp
        file.hpp
        literals.hpp
        logger.hpp
        logger/logger.cpp
        math_util.h
        polyfill_thread.hpp
        scope_exit.h
        settings_common.hpp
        settings_common.cpp
        settings_setting.hpp
        settings_enums.hpp
        settings.hpp
        settings.cpp
        slot_vector.hpp
        swap.h
        thread_worker.hpp
        thread/thread.cpp
        unique_function.h
)

target_sources(${LIB_COMMON_NAME} PUBLIC 
        FILE_SET CXX_MODULES
        FILES 
        common_module.ixx
        common_types.ixx

        #utils

        #logger
        logger/logger.ixx

        #thread
        thread/thread.ixx
        thread/thread_module.ixx

)

if(MSVC)
    target_compile_options(${LIB_COMMON_NAME} PRIVATE
        # /we4244 # 'conversion': conversion from 'type1' to 'type2', possible loss of data
        /we4245 # 'conversion': conversion from 'type1' to 'type2', signed/unsigned mismatch
        /we4254 # 'operator': conversion from 'type1:field_bits' to 'type2:field_bits', possible loss of data
        /we4800 # Implicit conversion from 'type' to bool. Possible information loss
    )
else()
    target_compile_options(${LIB_COMMON_NAME} PRIVATE
        -Werror=conversion

        -Wno-sign-conversion
        -Wno-cast-function-type

        $<$<CXX_COMPILER_ID:Clang>:-fsized-deallocation>
    )

    if(UNIX AND APPLE)
        # for std::stop_source
        target_compile_options(${LIB_COMMON_NAME} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fexperimental-library>)
    endif()
endif()

if(TRACY_ENABLE)
    message(STATUS "Tracy support is enabled")
    # 添加 Tracy 相关的编译选项或源文件
    target_compile_definitions(${LIB_COMMON_NAME} INTERFACE -DTRACY_ENABLE)

    if(TRACY_ON_DEMAND)
        target_compile_definitions(${LIB_COMMON_NAME} INTERFACE -DTRACY_ON_DEMAND)
    endif()
else()
    message(STATUS "Tracy support is disabled")
endif()
target_link_libraries(${LIB_COMMON_NAME} INTERFACE TracyClient)

target_link_libraries(${LIB_COMMON_NAME} PUBLIC common_utils spdlog::spdlog xxHash::xxhash Imgui::Imgui tomlplusplus::tomlplusplus)
target_link_libraries(${LIB_COMMON_NAME} PRIVATE assimp::assimp)

# 设置动态库/静态库生成路径
set(LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR}/lib)
set_target_properties(${LIB_COMMON_NAME} PROPERTIES VERSION 0.0.1 SOVERSION 0)
