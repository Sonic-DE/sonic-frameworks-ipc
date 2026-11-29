# SPDX-FileCopyrightText: 2026 Joseph Crowell <joseph.w.crowell@gmail.com>
# SPDX-License-Identifier: BSD-3-Clause

add_executable(frametest frametest.cpp)
target_link_libraries(frametest PRIVATE Sonic::Ipc Qt6::Test)
add_test(NAME frametest COMMAND frametest)

add_executable(servertest servertest.cpp)
target_link_libraries(servertest PRIVATE Sonic::Ipc Qt6::Test Qt6::Concurrent)
add_test(NAME servertest COMMAND servertest)

add_executable(servicefixture servicefixture.cpp)
target_link_libraries(servicefixture PRIVATE Sonic::Ipc)

add_executable(servicetest servicetest.cpp)
target_link_libraries(servicetest PRIVATE Sonic::Ipc Qt6::Test Qt6::Concurrent)
target_compile_definitions(servicetest PRIVATE SERVICE_FIXTURE="$<TARGET_FILE:servicefixture>")
add_dependencies(servicetest servicefixture)
add_test(NAME servicetest COMMAND servicetest)
