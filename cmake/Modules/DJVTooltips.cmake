# Tooltips written in Markdown, compiled in.
#
# Included, this defines djv_tooltips(), which adds a step to a target's
# build. Run as a script (cmake -P), it is that step: it reads the Markdown
# files, checks them against the names the sources ask for, and writes a C++
# source with the table. The build fails, naming the file and the line, on a
# name the sources ask for that no file has, an entry nothing asks for, an
# empty entry, and a name given twice.
#
# A file has a title ("# View") and an entry per tooltip: a "## " heading
# with the name, and the text under it. A blank line starts a new
# paragraph; a line starting with "* " is a bullet, its own line, shown
# with a bullet character; other
# line breaks are spaces, since the application wraps the text. The
# sources ask for a tooltip as tooltip("Name"), with the name written out,
# so that the names can be found.

if(NOT CMAKE_SCRIPT_MODE_FILE)

    # djv_tooltips(<target>
    #     DIRECTORY <the Markdown files>
    #     SOURCES <directories to look in for tooltip("...")>
    #     NAMESPACE <C++ namespace, e.g. djv::ui>
    #     FUNCTION <the generated function's name>)
    function(djv_tooltips TARGET)
        cmake_parse_arguments(ARG "" "DIRECTORY;NAMESPACE;FUNCTION" "SOURCES" ${ARGN})
        file(GLOB TOOLTIPS_MD CONFIGURE_DEPENDS ${ARG_DIRECTORY}/*.md)
        set(TOOLTIPS_SOURCES)
        foreach(dir ${ARG_SOURCES})
            file(GLOB_RECURSE tmp CONFIGURE_DEPENDS ${dir}/*.cpp ${dir}/*.h)
            list(APPEND TOOLTIPS_SOURCES ${tmp})
        endforeach()
        set(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${ARG_FUNCTION}.cpp)
        string(REPLACE ";" "|" SOURCES_ARG "${ARG_SOURCES}")
        add_custom_command(
            OUTPUT ${OUTPUT}
            COMMAND ${CMAKE_COMMAND}
                -DDIRECTORY=${ARG_DIRECTORY}
                -DSOURCES=${SOURCES_ARG}
                -DNAMESPACE=${ARG_NAMESPACE}
                -DFUNCTION=${ARG_FUNCTION}
                -DOUTPUT=${OUTPUT}
                -P ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
            DEPENDS ${TOOLTIPS_MD} ${TOOLTIPS_SOURCES} ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
            COMMENT "Tooltips from ${ARG_DIRECTORY}"
            VERBATIM)
        target_sources(${TARGET} PRIVATE ${OUTPUT})
    endfunction()

    return()

endif()

# The script.

# A CMake list cannot hold ";" or unbalanced brackets, so the text carries
# them as placeholders until it is written out.
set(SEMICOLON "<djv-semicolon>")
set(LBRACKET "<djv-lbracket>")
set(RBRACKET "<djv-rbracket>")

function(tooltips_lines FILE OUT)
    file(READ ${FILE} text)
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE ";" "${SEMICOLON}" text "${text}")
    string(REPLACE "[" "${LBRACKET}" text "${text}")
    string(REPLACE "]" "${RBRACKET}" text "${text}")
    # An empty line becomes an item of its own, not nothing.
    string(REPLACE "\n" " ;" text "${text}")
    set(${OUT} "${text}" PARENT_SCOPE)
endfunction()

# Close the entry being read: its text, made of the paragraphs and bullets.
macro(tooltips_close)
    if(NOT name STREQUAL "")
        if(NOT paragraph STREQUAL "")
            list(APPEND blocks "${paragraph}")
        endif()
        list(LENGTH blocks blockCount)
        if(blockCount EQUAL 0)
            list(APPEND errors "${relfile}:${nameLine}: \"${name}\" has no text")
        endif()
        set(value "")
        set(previousBullet FALSE)
        foreach(block ${blocks})
            string(FIND "${block}" "* " bulletPos)
            if(NOT value STREQUAL "")
                if(bulletPos EQUAL 0 AND previousBullet)
                    string(APPEND value "\n")
                else()
                    string(APPEND value "\n\n")
                endif()
            endif()
            if(bulletPos EQUAL 0)
                # Typed as "* ", shown as a bullet.
                string(SUBSTRING "${block}" 2 -1 block)
                set(block "• ${block}")
            endif()
            string(APPEND value "${block}")
            if(bulletPos EQUAL 0)
                set(previousBullet TRUE)
            else()
                set(previousBullet FALSE)
            endif()
        endforeach()
        set(TEXT_${name} "${value}")
    endif()
    set(blocks)
    set(paragraph "")
endmacro()

# Paths in messages are from the repository's top, two folders up from the
# Markdown files (docs/tooltips).
get_filename_component(ROOT ${DIRECTORY}/../.. ABSOLUTE)

set(names)
set(errors)
file(GLOB files ${DIRECTORY}/*.md)
list(SORT files)
foreach(file ${files})
    get_filename_component(base ${file} NAME)
    if(base STREQUAL "README.md")
        continue()
    endif()
    file(RELATIVE_PATH relfile ${ROOT} ${file})
    tooltips_lines(${file} lines)
    set(lineNumber 0)
    set(name "")
    set(blocks)
    set(paragraph "")
    foreach(line ${lines})
        math(EXPR lineNumber "${lineNumber} + 1")
        string(REGEX REPLACE " $" "" line "${line}")
        string(STRIP "${line}" stripped)
        if(line MATCHES "^## ")
            tooltips_close()
            string(SUBSTRING "${line}" 3 -1 name)
            string(STRIP "${name}" name)
            set(nameLine ${lineNumber})
            if(NOT name MATCHES "^[A-Za-z0-9_]+(/[A-Za-z0-9_]+)+$")
                list(APPEND errors "${relfile}:${lineNumber}: \"${name}\" is not a name like View/Frame")
                set(name "")
            elseif(DEFINED FILE_${name})
                list(APPEND errors "${relfile}:${lineNumber}: \"${name}\" is also at ${FILE_${name}}")
                set(name "")
            else()
                set(FILE_${name} "${relfile}:${lineNumber}")
                list(APPEND names "${name}")
            endif()
        elseif(line MATCHES "^# " OR name STREQUAL "")
            # The title, and anything before the first entry.
        elseif(stripped STREQUAL "")
            if(NOT paragraph STREQUAL "")
                list(APPEND blocks "${paragraph}")
            endif()
            set(paragraph "")
        elseif(stripped MATCHES "^\\* ")
            if(NOT paragraph STREQUAL "")
                list(APPEND blocks "${paragraph}")
            endif()
            set(paragraph "${stripped}")
        elseif(NOT paragraph STREQUAL "")
            string(APPEND paragraph " ${stripped}")
        else()
            set(paragraph "${stripped}")
        endif()
    endforeach()
    tooltips_close()
    set(name "")
endforeach()

# What the sources ask for.
string(REPLACE "|" ";" SOURCES "${SOURCES}")
set(asked)
foreach(dir ${SOURCES})
    file(GLOB_RECURSE sources ${dir}/*.cpp ${dir}/*.h)
    list(SORT sources)
    foreach(source ${sources})
        get_filename_component(sourceName ${source} NAME)
        if(sourceName MATCHES "^Tooltips\\.(h|cpp)$")
            continue()
        endif()
        file(RELATIVE_PATH relsource ${ROOT} ${source})
        file(READ ${source} text)
        string(FIND "${text}" "tooltip(" found)
        if(found EQUAL -1)
            continue()
        endif()
        tooltips_lines(${source} sourceLines)
        set(sourceLineNumber 0)
        foreach(sourceLine IN LISTS sourceLines)
            math(EXPR sourceLineNumber "${sourceLineNumber} + 1")
            string(REGEX MATCHALL "(^|[^A-Za-z0-9_])tooltip\\([^)]*" calls "${sourceLine}")
            foreach(call ${calls})
                if(call MATCHES "tooltip\\(\"([A-Za-z0-9_/]+)\"$")
                    set(askedName "${CMAKE_MATCH_1}")
                    list(APPEND asked "${askedName}")
                    if(NOT DEFINED FILE_${askedName})
                        list(APPEND errors
                            "${relsource}:${sourceLineNumber}: no tooltip \"${askedName}\" in docs/tooltips")
                    endif()
                else()
                    list(APPEND errors
                        "${relsource}:${sourceLineNumber}: tooltip() needs the name written out, as tooltip(\"View/Frame\")")
                endif()
            endforeach()
        endforeach()
    endforeach()
endforeach()
foreach(name ${names})
    list(FIND asked "${name}" index)
    if(index EQUAL -1)
        list(APPEND errors "${FILE_${name}}: \"${name}\" is not used")
    endif()
endforeach()

list(LENGTH errors errorCount)
if(errorCount GREATER 0)
    string(REPLACE ";" "\n" message "${errors}")
    message(FATAL_ERROR "Tooltips:\n${message}")
endif()

# The table.
set(out "// Generated from the Markdown files in ${DIRECTORY}; edit those.\n\n")
string(APPEND out "#include <map>\n#include <string>\n\n")
string(APPEND out "namespace ${NAMESPACE}\n{\n")
string(APPEND out "    const std::map<std::string, std::string>& ${FUNCTION}()\n    {\n")
string(APPEND out "        static const std::map<std::string, std::string> out =\n        {\n")
list(SORT names)
foreach(name ${names})
    set(value "${TEXT_${name}}")
    string(REPLACE "${SEMICOLON}" ";" value "${value}")
    string(REPLACE "${LBRACKET}" "[" value "${value}")
    string(REPLACE "${RBRACKET}" "]" value "${value}")
    string(APPEND out "            { \"${name}\", R\"djvtt(${value})djvtt\" },\n")
endforeach()
string(APPEND out "        };\n        return out;\n    }\n}\n")
file(WRITE ${OUTPUT}.tmp "${out}")
file(COPY_FILE ${OUTPUT}.tmp ${OUTPUT} ONLY_IF_DIFFERENT)
file(REMOVE ${OUTPUT}.tmp)
