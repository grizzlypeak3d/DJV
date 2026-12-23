# Start DJV with playback times on the command line, at a speed that is not
# the file's own, and check where the player was left (Debug/State).
#
#   cmake -DPROGRAM=... -DFILE=... -DOUTPUT=... -P check.cmake

set(state ${OUTPUT}/cmdline-state.json)
file(REMOVE ${state})
execute_process(
    COMMAND ${PROGRAM} ${FILE}
        -resetSettings
        -settingsFile ${OUTPUT}/cmdline-settings.json
        -offscreen
        -speed 48
        -timeUnits Frames
        -in 2
        -out 7
        -seek 5
        -playback Stop
        -command "Debug/State { \"file\": \"${state}\" }"
        -command "File/Exit"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Exit code ${result}, not 0")
endif()
file(READ ${state} json)

function(expect value)
    string(JSON actual GET ${json} player ${ARGN})
    if(NOT actual EQUAL value)
        string(REPLACE ";" " " name "${ARGN}")
        message(FATAL_ERROR "The player's ${name} is ${actual}, not ${value}")
    endif()
endfunction()

expect(48 speed)
# The start, the duration and the rate: frames 2 to 7 of the file.
expect(2 inOutRange 0)
expect(6 inOutRange 1)
expect(24 inOutRange 2)
expect(5 currentTime 0)
expect(24 currentTime 1)
