add_executable(symplasmid_example_basic
    WIN32
    main.cpp
)

target_link_options(symplasmid_example_basic PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/ENTRY:mainCRTStartup>
)

target_link_libraries(symplasmid_example_basic
    PRIVATE
        symplasmid::symplasmid
)

add_custom_command(
    TARGET symplasmid_example_basic POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/hello.html"
        "$<TARGET_FILE_DIR:symplasmid_example_basic>/hello.html"
)