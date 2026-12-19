set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick WebSockets)

qt_add_executable(StockClient
    src/main.cpp
)

qt_add_qml_module(StockClient
    URI StockApp
    VERSION 1.0
    QML_FILES qml/main.qml
    QML_FILES qml/PriceChart.qml
    QML_FILES qml/LobbyView.qml
    QML_FILES qml/GameView.qml
    QML_FILES qml/GameResultView.qml
)

target_link_libraries(StockClient PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::WebSockets
)

if(WIN32)
    set_target_properties(StockClient PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

deploy_qt_app(StockClient "${CMAKE_CURRENT_SOURCE_DIR}/qml" client)
