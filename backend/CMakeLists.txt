find_package(Drogon REQUIRED)

add_executable(nexcart_backend src/main.cpp)
target_include_directories(nexcart_backend PRIVATE include)
target_link_libraries(nexcart_backend PRIVATE Drogon::Drogon)
target_compile_features(nexcart_backend PRIVATE cxx_std_23)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(nexcart_backend PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        -Wnon-virtual-dtor
        -Wold-style-cast
    )

    if(NEXCART_WARNINGS_AS_ERRORS)
        target_compile_options(nexcart_backend PRIVATE -Werror)
    endif()
endif()

if(BUILD_TESTING)
    add_test(
        NAME backend_startup_smoke
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/startup_smoke_test.sh" "$<TARGET_FILE:nexcart_backend>"
    )
    set_tests_properties(backend_startup_smoke PROPERTIES TIMEOUT 15)
endif()
