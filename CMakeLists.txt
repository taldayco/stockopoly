cmake_minimum_required(VERSION 3.23)
project(stockopoly)
set(CMAKE_CXX_STANDARD 20)
add_executable(NetTests
    net/main.cpp
    net/Rng.h
    net/RoomCode.h
    net/RoomCode.cpp
    net/StubRng.h
    net/StubRng.cpp
    net/TestReport.h
    net/TestRoomCode.h
    net/TestRoomCode.cpp
    net/TestStubRng.h
    net/TestStubRng.cpp
)

enable_testing()
add_test(NAME NetTests COMMAND NetTests)
