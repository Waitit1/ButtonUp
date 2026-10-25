cmake_minimum_required(VERSION 3.16)

project(Buttonup VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia Sql Network)

qt_standard_project_setup()

qt_add_executable(appButtonup
    main.cpp
    sign_in.h sign_in.cpp
    game.h game.cpp
    sign_up.h
    sign_up.cpp
    reset_password.h
    reset_password.cpp
    email_sender.h
    email_sender.cpp
    verification_code.h
    verification_code.cpp
    validation.h
    validation.cpp
    database.h
    database.cpp
)

target_link_libraries(appButtonup PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::Sql
    Qt6::Network
)

# Шаблон настроек SMTP кладём рядом с .exe, чтобы его было легко заполнить.
add_custom_command(TARGET appButtonup POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/smtp.ini.example"
        "$<TARGET_FILE_DIR:appButtonup>/smtp.ini.example"
)

# db.db создаётся автоматически рядом с .exe при первом запуске,
# поэтому пересборка не перезаписывает уже сохранённых пользователей.
