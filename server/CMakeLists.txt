set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Network WebSockets)

qt_add_executable(ServerEngine
    main.cpp
    OrderBook.h
    OrderBook.cpp
    TradeServer.h
    PortfolioManager.h
    PortfolioManager.cpp
    news_template.json
    NewsGenerator.h
)

qt_add_qml_module(ServerEngine
    URI ServerAdmin
    VERSION 1.0
    QML_FILES
        qml/AdminWindow.qml
        SOURCES ServerManager.h
        SOURCES ServerManager.cpp
)

target_include_directories(ServerEngine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(ServerEngine PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::WebSockets
)

add_custom_command(TARGET ServerEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/news_template.json"
        "$<TARGET_FILE_DIR:ServerEngine>/news_template.json"
)

deploy_qt_app(ServerEngine "${CMAKE_CURRENT_SOURCE_DIR}/qml" server)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/news_template.json"
    DESTINATION server
)