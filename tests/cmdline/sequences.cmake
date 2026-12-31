# Start DJV with an image sequence named on the command line in each of
# the ways it can be, and check what the player was given (Debug/State):
# the start and the duration of what was opened.
#
#   cmake -DPROGRAM=... -DDIR=... -DOUTPUT=... -P sequences.cmake

function(check name start duration)
    set(state ${OUTPUT}/cmdline-sequences-state.json)
    file(REMOVE ${state})
    execute_process(
        COMMAND ${PROGRAM} ${ARGN}
            -resetSettings
            -settingsFile ${OUTPUT}/cmdline-sequences-settings.json
            -offscreen
            -playback Stop
            -command "Debug/State { \"file\": \"${state}\" }"
            -command "File/Exit"
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${name}: exit code ${result}, not 0")
    endif()
    file(READ ${state} json)
    string(JSON actualStart GET ${json} player inOutRange 0)
    string(JSON actualDuration GET ${json} player inOutRange 1)
    if(NOT actualStart EQUAL start OR NOT actualDuration EQUAL duration)
        message(FATAL_ERROR
            "${name}: frames ${actualStart} for ${actualDuration}, "
            "not ${start} for ${duration}")
    endif()
endfunction()

# The sample sequence is Counter.0.png to Counter.9.png.
check("hash" 0 10 "${DIR}/Counter.#.png")
check("printf" 0 10 "${DIR}/Counter.%d.png")
# One frame names its sequence, unless that is turned off.
check("frame" 0 10 "${DIR}/Counter.3.png")
check("frame alone" 3 1 "${DIR}/Counter.3.png" -noSequences)
# A wildcard is a sequence either way.
check("printf, no sequences" 0 10 "${DIR}/Counter.%d.png" -noSequences)
# Every third frame: 0, 3, 6 and 9, one after the other.
check("step" 0 4 "${DIR}/Counter.#.png" -frameStep 3)
# And of the range asked for: 2, 5 and 8 of frames 2 to 9.
check("step of a range" 2 3 "${DIR}/Counter.#.png" -frameStep 3 -frameRange 2-9)
