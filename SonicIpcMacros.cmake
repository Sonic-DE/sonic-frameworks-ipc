# SPDX-FileCopyrightText: 2026 SonicDE contributors
# SPDX-License-Identifier: BSD-3-Clause

# sonic_ipc_install_service(NAME <name> EXECUTABLE <absolute path> [DESTINATION <datadir>])
#
# Writes and installs the service file that lets Sonic::Ipc clients start <name> on demand:
# <datadir>/sonic-ipc/services/<name>.service. DESTINATION defaults to KDE_INSTALL_FULL_DATADIR,
# or CMAKE_INSTALL_FULL_DATADIR without KDE's install directories.
function(sonic_ipc_install_service)
    cmake_parse_arguments(ARG "" "NAME;EXECUTABLE;DESTINATION" "" ${ARGN})
    if(NOT ARG_NAME OR NOT ARG_EXECUTABLE)
        message(FATAL_ERROR "sonic_ipc_install_service needs NAME and EXECUTABLE")
    endif()
    if(NOT ARG_DESTINATION)
        if(DEFINED KDE_INSTALL_FULL_DATADIR)
            set(ARG_DESTINATION "${KDE_INSTALL_FULL_DATADIR}")
        else()
            include(GNUInstallDirs)
            set(ARG_DESTINATION "${CMAKE_INSTALL_FULL_DATADIR}")
        endif()
    endif()
    set(file "${CMAKE_CURRENT_BINARY_DIR}/${ARG_NAME}.service")
    file(WRITE "${file}" "[Service]\nName=${ARG_NAME}\nExec=${ARG_EXECUTABLE}\n")
    install(FILES "${file}" DESTINATION "${ARG_DESTINATION}/sonic-ipc/services")
endfunction()
