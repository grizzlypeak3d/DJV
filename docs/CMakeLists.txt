# The documentation is installed beside the application and opened from
# there, so that what it describes is the version that is running. It is
# plain HTML with relative links, so the directory works as it stands; the
# Markdown the pages are made from, and llms.txt listing it, go with it for
# agents.

# The macOS package is not here: the bundle carries its own copy,
# taken from the prefix by cmake/Modules/Package.cmake, so this stays
# where every other build puts it.
set(DEST share/djv/docs)
if(DJV_WINDOWS_PACKAGE)
    set(DEST docs)
endif()
install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEST}
    COMPONENT docs
    FILES_MATCHING
        PATTERN "*.html"
        PATTERN "*.md"
        PATTERN "llms.txt"
        PATTERN "*.pyi.txt"
        PATTERN "*.css"
        PATTERN "*.svg"
        # Compiled in; not part of the installed documentation.
        PATTERN "tooltips" EXCLUDE
        PATTERN "*.png"
        PATTERN "__pycache__" EXCLUDE)

# The sample files, opened on a first start for the tour to point at (see
# MainWindow::showFirstStart()): a turntable of a train model, shaded and
# as a wireframe, so that comparing the two shows something. Beside the
# documentation, since the application finds the documentation and not
# much else at run time; the iPad bundles the documentation and so these.
install(
    FILES
        ${PROJECT_SOURCE_DIR}/etc/SampleData/Train-Shaded.otioz
        ${PROJECT_SOURCE_DIR}/etc/SampleData/Train-Wireframe.otioz
    DESTINATION ${DEST}
    COMPONENT docs)

# The licenses page, written into the build tree by etc/Legal/CMakeLists.txt
# because it describes this configuration rather than the repository. Before
# the navigation below, which has to find it there to write the list into it.
install(
    FILES ${DJV_LICENSES_PAGE}
    DESTINATION ${DEST}
    COMPONENT docs)

# The change log page, written from ChangeLog.md at configure time so the
# Markdown stays the one copy. Into the build tree, like the licenses:
# generated pages are not kept in the repository. Configuring again when the
# change log changes keeps the page current.
set(DJV_CHANGELOG_PAGE ${CMAKE_CURRENT_BINARY_DIR}/changelog.html)
execute_process(
    COMMAND ${CMAKE_COMMAND}
        -DCHANGELOG_IN=${PROJECT_SOURCE_DIR}/ChangeLog.md
        -DCHANGELOG_OUT=${DJV_CHANGELOG_PAGE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/Changelog.cmake
    COMMAND_ERROR_IS_FATAL ANY)
set_property(
    DIRECTORY APPEND PROPERTY
    CMAKE_CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/ChangeLog.md)
install(
    FILES ${DJV_CHANGELOG_PAGE}
    DESTINATION ${DEST}
    COMPONENT docs)

# The navigation, written into the installed copies, which have a page the
# repository does not: the licenses. The repository's own pages cannot carry
# that link, since the page it points at is made by a build.
install(
    CODE "
        set(NAV_DIR \"\${CMAKE_INSTALL_PREFIX}/${DEST}\")
        set(NAV_LIST \"${CMAKE_CURRENT_SOURCE_DIR}/nav.txt\")
        set(NAV_EXTRA \"${CMAKE_CURRENT_SOURCE_DIR}/nav-install.txt\")
        set(NAV_VERSION \"${DJV_VERSION_FULL}\")"
    COMPONENT docs)
install(
    SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/Nav.cmake
    COMPONENT docs)

# The page generators and their checks read and write the same files, so
# they run one at a time: a check reading a page as it is written fails.
get_property(_djv_job_pools GLOBAL PROPERTY JOB_POOLS)
if(NOT _djv_job_pools MATCHES "(^|;)docs=")
    set_property(GLOBAL APPEND PROPERTY JOB_POOLS docs=1)
endif()

# The same, written into the pages in the repository, along with the table of
# contents on the pages that carry one. Not part of the build: it edits the
# sources, and what is in the repository is what is published.
add_custom_target(djvDocsNav
    COMMAND ${CMAKE_COMMAND}
        -DNAV_DIR=${CMAKE_CURRENT_SOURCE_DIR}
        -DNAV_LIST=${CMAKE_CURRENT_SOURCE_DIR}/nav.txt
        -P ${CMAKE_CURRENT_SOURCE_DIR}/Nav.cmake
    COMMENT "Documentation navigation"
    JOB_POOL docs)
set_target_properties(djvDocsNav PROPERTIES FOLDER docs)

# The command line page, from the application's own help, into the
# repository: written here, then the navigation over every page so the new
# one is listed and has its table of contents. Not part of the build: it
# edits the sources. The check is what continuous integration runs, so an
# option added without regenerating the page is a failed build rather than
# a page that quietly went stale.
if(DJV_PROGRAMS)
    add_custom_target(djvDocsHelp
        COMMAND ${CMAKE_COMMAND}
            -DHELP_EXE=$<TARGET_FILE:djv>
            -DHELP_OUT=${CMAKE_CURRENT_SOURCE_DIR}/command-line.html
            -DHELP_TMP=${CMAKE_CURRENT_BINARY_DIR}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/Help.cmake
        COMMAND ${CMAKE_COMMAND}
            -DNAV_DIR=${CMAKE_CURRENT_SOURCE_DIR}
            -DNAV_LIST=${CMAKE_CURRENT_SOURCE_DIR}/nav.txt
            -P ${CMAKE_CURRENT_SOURCE_DIR}/Nav.cmake
        DEPENDS djv
        COMMENT "Documentation command line page"
        JOB_POOL docs)
    set_target_properties(djvDocsHelp PROPERTIES FOLDER docs)
    add_custom_target(djvDocsHelpCheck
        COMMAND ${CMAKE_COMMAND}
            -DHELP_EXE=$<TARGET_FILE:djv>
            -DHELP_OUT=${CMAKE_CURRENT_SOURCE_DIR}/command-line.html
            -DHELP_TMP=${CMAKE_CURRENT_BINARY_DIR}
            -DHELP_CHECK=ON
            -P ${CMAKE_CURRENT_SOURCE_DIR}/Help.cmake
        DEPENDS djv
        COMMENT "Documentation command line page check"
        JOB_POOL docs)
    set_target_properties(djvDocsHelpCheck PROPERTIES FOLDER docs)
endif()

# The same, reporting rather than writing, for a build that wants to know
# whether anyone has edited a page's navigation or table of contents by
# hand.
# The pages written in Markdown (*.md here), made into HTML by md2html.py
# and committed beside them, as the command line page is: the website, the
# application and the iPad read the HTML, agents and people the Markdown.
# The check is what continuous integration runs, so a page edited without
# remaking its HTML fails the build. Python's standard library only.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    file(GLOB DJV_DOCS_MD CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.md)
    set(DJV_DOCS_PAGES_COMMANDS)
    set(DJV_DOCS_PAGES_CHECKS)
    foreach(MD ${DJV_DOCS_MD})
        get_filename_component(NAME ${MD} NAME_WE)
        list(APPEND DJV_DOCS_PAGES_COMMANDS
            COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/md2html.py
                ${MD} ${CMAKE_CURRENT_SOURCE_DIR}/${NAME}.html)
        list(APPEND DJV_DOCS_PAGES_CHECKS
            COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/md2html.py --check
                ${MD} ${CMAKE_CURRENT_SOURCE_DIR}/${NAME}.html)
    endforeach()
    add_custom_target(djvDocsPages
        ${DJV_DOCS_PAGES_COMMANDS}
        COMMAND ${CMAKE_COMMAND}
            -DNAV_DIR=${CMAKE_CURRENT_SOURCE_DIR}
            -DNAV_LIST=${CMAKE_CURRENT_SOURCE_DIR}/nav.txt
            -P ${CMAKE_CURRENT_SOURCE_DIR}/Nav.cmake
        COMMENT "Documentation pages from their Markdown"
        JOB_POOL docs)
    set_target_properties(djvDocsPages PROPERTIES FOLDER docs)
    # And what the pages say about the application against the actions
    # reference: the menu items, the commands and the links they name.
    add_custom_target(djvDocsPagesCheck
        ${DJV_DOCS_PAGES_CHECKS}
        COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/checkdocs.py
            ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Documentation pages check"
        JOB_POOL docs)
    set_target_properties(djvDocsPagesCheck PROPERTIES FOLDER docs)

    # The actions reference, from the application's own list
    # (-actionsJSON): its Markdown, then the pages.
    if(DJV_PROGRAMS)
        add_custom_target(djvDocsActions
            COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/actions2md.py
                $<TARGET_FILE:djv> ${CMAKE_CURRENT_BINARY_DIR}
                ${CMAKE_CURRENT_SOURCE_DIR}/actions.md
            DEPENDS djv
            COMMENT "Documentation actions reference"
            JOB_POOL docs)
        add_dependencies(djvDocsPages djvDocsActions)
        set_target_properties(djvDocsActions PROPERTIES FOLDER docs)
        add_custom_target(djvDocsActionsCheck
            COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/actions2md.py --check
                $<TARGET_FILE:djv> ${CMAKE_CURRENT_BINARY_DIR}
                ${CMAKE_CURRENT_SOURCE_DIR}/actions.md
            DEPENDS djv
            COMMENT "Documentation actions reference check"
            JOB_POOL docs)
        set_target_properties(djvDocsActionsCheck PROPERTIES FOLDER docs)
    endif()
endif()

# The Python API reference: the modules' type stubs, with the headers'
# descriptions in them, copied into docs/python from a build with the
# bindings, and the check that they are current (see pythonstubs.py).
if(TARGET _djv_stub AND Python3_Interpreter_FOUND)
    set(DJV_DOCS_STUB_SEARCH
        ${CMAKE_BINARY_DIR}/python
        ${CMAKE_INSTALL_PREFIX}/python
        ${CMAKE_INSTALL_PREFIX}/lib)
    add_custom_target(djvDocsPythonStubs
        COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/pythonstubs.py
            ${CMAKE_CURRENT_SOURCE_DIR}/python ${DJV_DOCS_STUB_SEARCH}
        COMMENT "Documentation Python API reference"
        JOB_POOL docs)
    add_dependencies(djvDocsPythonStubs _djv_stub)
    set_target_properties(djvDocsPythonStubs PROPERTIES FOLDER docs)
    add_custom_target(djvDocsPythonStubsCheck
        COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/pythonstubs.py --check
            ${CMAKE_CURRENT_SOURCE_DIR}/python ${DJV_DOCS_STUB_SEARCH}
        COMMENT "Documentation Python API reference check"
        JOB_POOL docs)
    add_dependencies(djvDocsPythonStubsCheck _djv_stub)
    set_target_properties(djvDocsPythonStubsCheck PROPERTIES FOLDER docs)
    # The feather-tk and tlRender stubs too, where they are built here: the
    # reference reads all three, and DJV's stub does not depend on theirs, so
    # building only these targets left the other two as they were, out of
    # date after a binding changed. In a build against installed packages
    # the stubs are the packages', and there are no targets.
    foreach(stub _tlrender_stub _feather_tk_stub)
        if(TARGET ${stub})
            add_dependencies(djvDocsPythonStubs ${stub})
            add_dependencies(djvDocsPythonStubsCheck ${stub})
        endif()
    endforeach()
endif()

add_custom_target(djvDocsNavCheck
    COMMAND ${CMAKE_COMMAND}
        -DNAV_DIR=${CMAKE_CURRENT_SOURCE_DIR}
        -DNAV_LIST=${CMAKE_CURRENT_SOURCE_DIR}/nav.txt
        -DNAV_CHECK=ON
        -P ${CMAKE_CURRENT_SOURCE_DIR}/Nav.cmake
    COMMENT "Documentation navigation check"
    JOB_POOL docs)
set_target_properties(djvDocsNavCheck PROPERTIES FOLDER docs)
