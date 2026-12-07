cmake_minimum_required(VERSION 3.23)
project(stockopoly)
set(CMAKE_CXX_STANDARD 20)
option(STOCKOPOLY_WITH_SFML "build the internet transport and the server program" ON)

include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

add_library(net STATIC
    Money.hpp
    Money.cpp
    net/ClientSession.h
    net/ClientSession.cpp
    net/Game.h
    net/GameView.h
    net/LocalHub.h
    net/LocalHub.cpp
    net/Message.h
    net/Message.cpp
    net/MoneyRng.h
    net/MoneyRng.cpp
    net/OfflineHost.h
    net/OfflineHost.cpp
    net/Protocol.h
    net/ReplayTransport.h
    net/ReplayTransport.cpp
    net/Rng.h
    net/Room.h
    net/Room.cpp
    net/RoomCode.h
    net/RoomCode.cpp
    net/Server.h
    net/Server.cpp
    net/StubGame.h
    net/StubGame.cpp
    net/StubRng.h
    net/StubRng.cpp
    net/Transport.h
    net/ViewJson.h
    net/ViewJson.cpp
)
target_link_libraries(net PUBLIC nlohmann_json::nlohmann_json)

if(STOCKOPOLY_WITH_SFML)
    set(SFML_BUILD_WINDOW OFF)
    set(SFML_BUILD_GRAPHICS OFF)
    set(SFML_BUILD_AUDIO OFF)
    set(SFML_BUILD_EXAMPLES OFF)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_Declare(SFML
        URL https://github.com/SFML/SFML/archive/refs/tags/3.0.2.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(SFML)
    target_sources(net PRIVATE
        net/SfmlTransport.h
        net/SfmlTransport.cpp
    )
    target_link_libraries(net PUBLIC SFML::Network SFML::System)
    target_compile_definitions(net PUBLIC STOCKOPOLY_WITH_SFML)

    add_executable(StockopolyServer
        net/ServerMain.cpp
    )
    target_link_libraries(StockopolyServer PRIVATE net)
endif()

add_executable(NetTests
    net/main.cpp
    net/TestClient.h
    net/TestClient.cpp
    net/TestReport.h
    net/TestServer.h
    net/TestServer.cpp
)
target_link_libraries(NetTests PRIVATE net)

enable_testing()
add_test(NAME NetTests COMMAND NetTests)
