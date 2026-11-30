add_executable(VMTranslator
    main.c
    code_writer.c
    parser.c
    string_array.c
    translate.c
)

add_custom_command(
    TARGET VMTranslator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:VMTranslator>"
        "${CMAKE_SOURCE_DIR}/"
    COMMENT "Copying executable to project root..."
)