cmake_minimum_required(VERSION 3.16)

project(QtStocksGame VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick WebSockets)
qt_standard_project_setup()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/dist" CACHE PATH "Install directory" FORCE)
endif()

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt
        HINTS "${Qt6_DIR}/../../../bin"
    )
    if(NOT WINDEPLOYQT_EXECUTABLE)
        message(WARNING "windeployqt not found.")
    endif()
endif()

function(deploy_qt_app target_name qml_dir dest_subdir)
    install(TARGETS ${target_name}
        RUNTIME DESTINATION ${dest_subdir}
    )

    if(WIN32)
        if(WINDEPLOYQT_EXECUTABLE)
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --qmldir "${qml_dir}"
                    --no-translations
                    "$<IF:$<CONFIG:Debug>,--debug,--release>"
                    "$<TARGET_FILE:${target_name}>"
                COMMENT "Deploying Qt runtime for ${target_name}..."
                VERBATIM
            )

            install(CODE "
                execute_process(
                    COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
                        --qmldir \"${qml_dir}\"
                        --no-translations
                        \"$<IF:$<CONFIG:Debug>,--debug,--release>\"
                        \"\${CMAKE_INSTALL_PREFIX}/${dest_subdir}/$<TARGET_FILE_NAME:${target_name}>\"
                    RESULT_VARIABLE _deploy_rc
                )
                if(NOT \"\${_deploy_rc}\" STREQUAL \"0\")
                    message(FATAL_ERROR \"windeployqt failed for ${target_name}: \${_deploy_rc}\")
                endif()
            ")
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
                    install(FILES "${_mingw_bin_dir}/${_runtime_dll}"
                        DESTINATION ${dest_subdir}
                    )
                endif()
            endforeach()
        endif()
    elseif(UNIX AND NOT APPLE)
        set_target_properties(${target_name} PROPERTIES
            INSTALL_RPATH "\$ORIGIN;\$ORIGIN/lib"
        )
    endif()
endfunction()

add_subdirectory(client)
add_subdirectory(server)
