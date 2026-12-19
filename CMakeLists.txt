cmake_minimum_required(VERSION 3.16)

project(QtStocksGame VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick WebSockets)
qt_standard_project_setup()

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt
        HINTS "${Qt6_DIR}/../../../bin"
    )
    if(NOT WINDEPLOYQT_EXECUTABLE)
        message(WARNING "windeployqt not found.")
    endif()
endif()

function(deploy_qt_app target_name qml_dir)
    if(WIN32)
        if(WINDEPLOYQT_EXECUTABLE AND NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --qmldir "${qml_dir}"
                    --no-translations
                    --release
                    "$<TARGET_FILE:${target_name}>"
                COMMENT "Deploying Qt runtime for ${target_name}..."
                VERBATIM
            )
        endif()
        if(MINGW)
            get_filename_component(_mingw_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
            foreach(_runtime_dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
                if(EXISTS "${_mingw_bin_dir}/${_runtime_dll}")
                    add_custom_command(TARGET ${target_name} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${_mingw_bin_dir}/${_runtime_dll}"
                            "$<TARGET_FILE_DIR:${target_name}>/${_runtime_dll}"
                        VERBATIM
                    )
                endif()
            endforeach()
        endif()
    endif()
endfunction()

add_subdirectory(client)
add_subdirectory(server)
