string(RANDOM LENGTH 12 suffix)
set(work "${CMAKE_CURRENT_BINARY_DIR}/gdi-${suffix}")
file(MAKE_DIRECTORY "${work}")
foreach(stem IN ITEMS gdi metafile)
    execute_process(COMMAND "${WCL}" -q -ms -bw -bt=windows -l=windows "${CMAKE_CURRENT_LIST_DIR}/${stem}.c"
        WORKING_DIRECTORY "${work}" RESULT_VARIABLE compiled TIMEOUT 60)
    if(NOT compiled EQUAL 0)
        message(FATAL_ERROR "Could not build ${stem}.c with Open Watcom")
    endif()
    execute_process(COMMAND "${EMU}" --max-steps 2000000 "${stem}.exe" WORKING_DIRECTORY "${work}"
        RESULT_VARIABLE ran TIMEOUT 30)
    if(NOT ran EQUAL 0)
        message(FATAL_ERROR "Win16 ${stem} failed with status ${ran}")
    endif()
endforeach()

# WMF 3.0 disk header, SetPixel(2, 3, RGB(7,8,9)), Ellipse(1,2,11,12) and EOF.
file(READ "${work}/shapes.wmf" actual HEX)
string(CONCAT expected "0200090000031a0000000000070000000000"
    "070000001f040708090003000200" "0700000018040c000b0002000100" "030000000000")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Unexpected WMF bytes ${actual}")
endif()
file(REMOVE_RECURSE "${work}")
