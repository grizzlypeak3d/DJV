set(HEADERS
    Bindings.h)
set(HEADERS_PRIVATE)
set(SOURCE
    AudioPopup.cpp
    Bindings.cpp
    ColorWidgets.cpp
    ExportWidget.cpp
    FileThumbnail.cpp
    FrameRangePopup.cpp
    Init.cpp
    InfoWidget.cpp
    MagnifyWidget.cpp
    ScopeWidget.cpp
    SeparateAudioDialog.cpp
    SettingsWidgets.cpp
    SpeedPopup.cpp
    StatusIndicator.cpp
    SysInfoDialog.cpp
    ViewWidgets.cpp
    Viewport.cpp)

# Static. The bindings are linked by the djv module and nothing else, so there is no
# API here for anything to import -- the module absorbs them.
add_library(djvUIPy STATIC ${HEADERS} ${HEADERS_PRIVATE} ${SOURCE})
# Hidden, as the module is: the binding classes hold nanobind's types,
# which are hidden, and GCC warns about a class more visible than its
# members. Nothing here is exported anyway.
set_target_properties(djvUIPy PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)

target_include_directories(djvUIPy
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/lib>
        $<INSTALL_INTERFACE:include>)
target_include_directories(djvUIPy
    PRIVATE
        ${NB_DIR}/include
        ${NB_DIR}/ext/robin_map/include)

target_link_libraries(djvUIPy PUBLIC djvUI PRIVATE ${DJV_NANOBIND_LIBRARY})

target_compile_options(djvUIPy PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)

set_target_properties(djvUIPy PROPERTIES FOLDER lib)
set_target_properties(djvUIPy PROPERTIES PUBLIC_HEADER "${HEADERS}")

install(TARGETS djvUIPy
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include/djv/UIPy COMPONENT dev)
