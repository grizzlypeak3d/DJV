add_subdirectory(djv-test)
add_subdirectory(djv-crash-test)
if(TARGET djvC)
    add_subdirectory(djv-c-test)
endif()

# Scripted sessions: each shot in capture/capture.json is a test that drives
# the application through the capture tool -- clicks, drags, keys, typed
# text -- and must end with its expectations met and nothing marked as an
# error in the log (see ftk::Capture and etc/Screenshots/notes.txt). The
# window is drawn offscreen, so no display is needed beyond what OpenGL
# needs; the Linux jobs run under xvfb. The screenshots land in the build
# tree, for looking at a failure.
if(NOT DJV_TESTS_NO_GL)
    set(DJV_CAPTURE_MANIFEST ${CMAKE_CURRENT_SOURCE_DIR}/capture/capture.json)
    set(DJV_CAPTURE_OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/capture)
    file(MAKE_DIRECTORY ${DJV_CAPTURE_OUTPUT})
    file(READ ${DJV_CAPTURE_MANIFEST} DJV_CAPTURE_JSON)
    string(JSON DJV_CAPTURE_COUNT LENGTH ${DJV_CAPTURE_JSON} shots)
    math(EXPR DJV_CAPTURE_LAST "${DJV_CAPTURE_COUNT} - 1")
    foreach(i RANGE ${DJV_CAPTURE_LAST})
        string(JSON shot GET ${DJV_CAPTURE_JSON} shots ${i} id)
        # A shot that needs a part of tlRender a build can leave out names
        # its options in "requires", and is not a test where one of them is
        # turned off: the GLES job builds without FFmpeg, so the sample
        # movies do not open there, and the tour has no FFmpeg step. Only an
        # option set off counts, as a config file sets it; one a build does
        # not mention is taken to be on, as tlRender's options default.
        string(JSON requiresCount ERROR_VARIABLE requiresError
            LENGTH ${DJV_CAPTURE_JSON} shots ${i} requires)
        set(requiresMissing)
        if(NOT requiresError AND requiresCount GREATER 0)
            math(EXPR requiresLast "${requiresCount} - 1")
            foreach(j RANGE ${requiresLast})
                string(JSON option GET ${DJV_CAPTURE_JSON} shots ${i} requires ${j})
                if(DEFINED ${option} AND NOT ${${option}})
                    list(APPEND requiresMissing ${option})
                endif()
            endforeach()
        endif()
        if(requiresMissing)
            message(STATUS "Capture shot ${shot} needs ${requiresMissing}; not a test")
            continue()
        endif()
        # A shot for some systems only names them in "systems", as
        # CMAKE_SYSTEM_NAME does (Darwin, Linux, Windows): what a default
        # is differs between them (the renderer is Metal on macOS).
        string(JSON systemsCount ERROR_VARIABLE systemsError
            LENGTH ${DJV_CAPTURE_JSON} shots ${i} systems)
        if(NOT systemsError AND systemsCount GREATER 0)
            set(systemFound FALSE)
            math(EXPR systemsLast "${systemsCount} - 1")
            foreach(j RANGE ${systemsLast})
                string(JSON system GET ${DJV_CAPTURE_JSON} shots ${i} systems ${j})
                if(system STREQUAL CMAKE_SYSTEM_NAME)
                    set(systemFound TRUE)
                endif()
            endforeach()
            if(NOT systemFound)
                continue()
            endif()
        endif()
        # And a shot about one renderer names it in "renderer", for the
        # command line: the default is not the same everywhere.
        set(shotArgs)
        string(JSON shotRenderer ERROR_VARIABLE rendererError
            GET ${DJV_CAPTURE_JSON} shots ${i} renderer)
        if(NOT rendererError)
            list(APPEND shotArgs -renderer ${shotRenderer})
        endif()
        add_test(
            NAME djv-capture-${shot}
            COMMAND djv
                -resetSettings
                -settingsFile ${DJV_CAPTURE_OUTPUT}/settings.json
                -captureManifest ${DJV_CAPTURE_MANIFEST}
                -captureShot ${shot}
                -captureOutput ${DJV_CAPTURE_OUTPUT}
                -log
                ${shotArgs}
            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
        # The PATH entry: see djv-test/CMakeLists.txt. The audio driver: a
        # runner has no sound card, and a player that cannot open the audio
        # device logs an error, which a strict shot counts as a failure.
        # The shots do not play audio, so SDL's dummy driver serves them.
        # The video driver: the Linux jobs run under xvfb, where only X11
        # can work, and SDL probing Wayland first on a runner with no
        # session (no XDG_RUNTIME_DIR) crashed before the first log line.
        set(DJV_CAPTURE_ENV
            "PATH=path_list_prepend:${CMAKE_INSTALL_PREFIX}/python/opentimelineio"
            "SDL_AUDIODRIVER=set:dummy")
        if(UNIX AND NOT APPLE)
            list(APPEND DJV_CAPTURE_ENV "SDL_VIDEODRIVER=set:x11")
        endif()
        set_tests_properties(djv-capture-${shot} PROPERTIES
            ENVIRONMENT_MODIFICATION "${DJV_CAPTURE_ENV}")
    endforeach()
    # A shot added to the manifest is a test added, so configure again.
    set_property(DIRECTORY APPEND PROPERTY
        CMAKE_CONFIGURE_DEPENDS ${DJV_CAPTURE_MANIFEST})

    # Random input for half a minute on the sample sequence, with playback
    # running, a fixed seed, and no error allowed in the log: what a
    # tester does in the first minute, done by the thousand.
    add_test(
        NAME djv-random-input
        COMMAND djv
            -resetSettings
            -settingsFile ${DJV_CAPTURE_OUTPUT}/random-input-settings.json
            -randomInput 30
            -randomInputSeed 1
            -log
            # Quoted: unquoted, CMake reads the "#" as a comment and the
            # application was given "Counter." and nothing to play.
            "etc/SampleData/Counter.#.png"
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
    set_tests_properties(djv-random-input PROPERTIES
        ENVIRONMENT_MODIFICATION "${DJV_CAPTURE_ENV}")

    # Playback times on the command line are the file's own frames,
    # whatever speed is given with them (cmdline/check.cmake).
    add_test(
        NAME djv-cmdline-times
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:djv>
            -DFILE=etc/SampleData/Counter.0.png
            -DOUTPUT=${DJV_CAPTURE_OUTPUT}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmdline/check.cmake
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
    set_tests_properties(djv-cmdline-times PROPERTIES
        ENVIRONMENT_MODIFICATION "${DJV_CAPTURE_ENV}")

    # An image sequence on the command line: a "#" or a printf frame
    # number, one frame naming its sequence, one frame alone, and a
    # frame step (cmdline/sequences.cmake).
    add_test(
        NAME djv-cmdline-sequences
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:djv>
            -DDIR=etc/SampleData
            -DOUTPUT=${DJV_CAPTURE_OUTPUT}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmdline/sequences.cmake
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
    set_tests_properties(djv-cmdline-sequences PROPERTIES
        ENVIRONMENT_MODIFICATION "${DJV_CAPTURE_ENV}")
endif()

if(DJV_PYTHON)
    # Through the runner rather than "-m unittest" directly: on Windows the
    # bindings' dependencies live in bin, and since Python 3.8 only
    # os.add_dll_directory() can point an extension module at them. PATH,
    # which the continuous integration jobs set, has no effect.
    # OpenTimelineIO's libraries are not in bin: its Python package keeps them
    # beside the module, which is what the package needs and where nothing
    # else looks. The bindings link opentimelineio directly, so the directory
    # has to be named here too or the import fails on Windows with
    #
    #     ImportError: DLL load failed while importing _tlrender:
    #     The specified module could not be found.
    add_test(
        NAME djv-python-test
        COMMAND ${Python_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/run-python-tests.py
            ${CMAKE_INSTALL_PREFIX}/bin
            ${CMAKE_INSTALL_PREFIX}/python/opentimelineio)
    # The just-built modules rather than an external PYTHONPATH, so a plain
    # ctest run works anywhere; OTIO's Python package is installed by the
    # superbuild. The flag crosses to Python as an environment variable,
    # where the tests that need OpenGL read it and skip.
    set(PYTHON_TEST_ENV
        "PYTHONPATH=path_list_append:$<TARGET_FILE_DIR:_feather_tk>/.."
        "PYTHONPATH=path_list_append:$<TARGET_FILE_DIR:_tlrender>/.."
        "PYTHONPATH=path_list_append:$<TARGET_FILE_DIR:_djv>/.."
        "PYTHONPATH=path_list_append:${CMAKE_INSTALL_PREFIX}/python")
    if(DJV_TESTS_NO_GL)
        list(APPEND PYTHON_TEST_ENV "DJV_TESTS_NO_GL=set:1")
    endif()
    set_tests_properties(djv-python-test PROPERTIES
        ENVIRONMENT_MODIFICATION "${PYTHON_TEST_ENV}")

    # The Python application in examples/python starts the C++ application
    # through the bindings and adds a tool and a command to it, and nothing
    # else exercises that, so it drifts: a binding that changed is only
    # found when someone runs it. This runs it as a capture (the capture
    # tool is the application's), which opens the Python tool, types into
    # it and runs the command. The audio and video drivers: see above.
    if(NOT DJV_TESTS_NO_GL)
        set(PYTHON_EXAMPLE_ENV ${PYTHON_TEST_ENV} "SDL_AUDIODRIVER=set:dummy")
        if(UNIX AND NOT APPLE)
            list(APPEND PYTHON_EXAMPLE_ENV "SDL_VIDEODRIVER=set:x11")
        endif()
        add_test(
            NAME djv-python-example
            COMMAND ${Python_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/examples/python/main.py
                -resetSettings
                -settingsFile ${DJV_CAPTURE_OUTPUT}/python-settings.json
                -captureManifest ${CMAKE_CURRENT_SOURCE_DIR}/capture/python.json
                -captureShot notes-tool
                -captureOutput ${DJV_CAPTURE_OUTPUT}
                -log
            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
        set_tests_properties(djv-python-example PROPERTIES
            ENVIRONMENT_MODIFICATION "${PYTHON_EXAMPLE_ENV}")
    endif()
endif()
