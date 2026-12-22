cmake_minimum_required(VERSION 3.14)
project(rest_c_server VERSION 1.0)

# ----------------------------------------------------------------------------
# Стандарт C++17 (нужен для inline-переменных и structured bindings)
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Собираем все .cpp и .hpp файлы проекта
# ----------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES "main.cpp" "src/**/*.hpp" "src/**/*.cpp")
add_executable(rest_server ${SOURCES})

# ----------------------------------------------------------------------------
# Многопоточность (используется httplib.h)
# ----------------------------------------------------------------------------
find_package(Threads REQUIRED)
target_link_libraries(rest_server PRIVATE Threads::Threads)

# ----------------------------------------------------------------------------
# Платформенные зависимости
# ----------------------------------------------------------------------------
if(WIN32)
    # Windows: сокеты линкуются отдельно
    target_link_libraries(rest_server PRIVATE ws2_32)
else()
    # Linux / macOS: системная SQLite
    find_package(SQLite3 REQUIRED)
    target_link_libraries(rest_server PRIVATE SQLite3::SQLite3)
endif()

# Модульные тесты индивидуального задания. Сервер запускать не требуется.
add_executable(test_variant_mine tests/test_variant_mine.cpp)
enable_testing()
add_test(NAME variant_mine_unit COMMAND test_variant_mine)

if(MSVC)
    target_compile_options(test_variant_mine PRIVATE /W4 /utf-8)
    target_compile_options(rest_server PRIVATE /utf-8)
else()
    target_compile_options(test_variant_mine PRIVATE -Wall -Wextra -pedantic)
endif()
if(WIN32)
    target_compile_definitions(rest_server PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
