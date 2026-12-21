execute_process(
    COMMAND "${MFY}" ast "${CMAKE_CURRENT_LIST_DIR}/ast/let.mfy"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE diagnostic
)

if(NOT status STREQUAL "0" OR NOT diagnostic STREQUAL "")
    message(FATAL_ERROR "mfy ast: код завершения ${status}\n${diagnostic}")
endif()

file(READ "${CMAKE_CURRENT_LIST_DIR}/ast/let.txt" expected)
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Ожидаемое дерево:\n${expected}\nПолученное дерево:\n${actual}")
endif()
