# Check file identity through two different spellings of the same Unicode
# path. A lossy conversion of argv would make both look like missing files.
set(dir "${CMAKE_CURRENT_BINARY_DIR}/desktop-path-test")
file(MAKE_DIRECTORY "${dir}")
set(name "録画 测试🌸.rpy")
file(WRITE "${dir}/${name}" "input")
execute_process(COMMAND "${GAME}" --data-dir "${dir}" --save-dir "${dir}"
    --replay "${dir}/${name}" --frame-times "./${name}"
    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE result ERROR_VARIABLE diagnostic TIMEOUT 10)
file(READ "${dir}/${name}" content)
if(NOT result STREQUAL "2" OR NOT diagnostic MATCHES "Frame-time output refers to an input file"
        OR NOT content STREQUAL "input")
    message(FATAL_ERROR "Expected the desktop host to reject the input alias (${result}): ${diagnostic}")
endif()
