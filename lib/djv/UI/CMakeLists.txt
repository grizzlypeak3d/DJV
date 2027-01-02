set(HEADERS
    AboutDialog.h
    AudioMeter.h
    AudioPopup.h
    ColorTabsWidget.h
    ColorWidgets.h
    DisplayColorWidget.h
    FileThumbnail.h
    FolderAccess.h
    FrameRangePopup.h
    Init.h
    ColorResetDialog.h
    DetectCutsDialog.h
    RecentFilesDialog.h
    SeparateAudioDialog.h
    SettingsWidgets.h
    TourOverlay.h
    SpeedPopup.h
    StatusIndicator.h
    StatusIndicatorPopup.h
    TimelinePreview.h
    Tooltips.h
    SysInfoDialog.h
    ExportQueueWidget.h
    ExportWidget.h
    ExportWidgets.h
    InfoWidget.h
    LevelsHistogramWidget.h
    MagnifyWidget.h
    ScopeWidget.h
    ViewWidgets.h
    WipeDraw.h
    Viewport.h
    ViewportBinding.h)
set(HEADERS_PRIVATE)

set(SOURCE
    AboutDialog.cpp
    AudioMeter.cpp
    AudioPopup.cpp
    ColorTabsWidget.cpp
    ColorWidgets.cpp
    DisplayColorWidget.cpp
    FileThumbnail.cpp
    FolderAccess.cpp
    FrameRangePopup.cpp
    Init.cpp
    ColorResetDialog.cpp
    DetectCutsDialog.cpp
    RecentFilesDialog.cpp
    SeparateAudioDialog.cpp
    SettingsWidgets.cpp
    TourOverlay.cpp
    ShortcutsWidget.cpp
    SpeedPopup.cpp
    StatusIndicator.cpp
    StatusIndicatorPopup.cpp
    TimelinePreview.cpp
    Tooltips.cpp
    StyleWidget.cpp
    SysInfoDialog.cpp
    ExportQueueWidget.cpp
    ExportWidget.cpp
    ExportWidgets.cpp
    InfoWidget.cpp
    LevelsHistogramWidget.cpp
    MagnifyWidget.cpp
    ScopeWidget.cpp
    ViewWidgets.cpp
    WipeDraw.cpp
    Viewport.cpp
    ViewportBinding.cpp)

add_library(djvUI ${HEADERS} ${HEADERS_PRIVATE} ${SOURCE})
# The tooltips, from the Markdown files in docs/tooltips, checked against
# the tooltip("...") names in DJV's sources.
include(DJVTooltips)
djv_tooltips(djvUI
    DIRECTORY ${PROJECT_SOURCE_DIR}/docs/tooltips
    SOURCES ${PROJECT_SOURCE_DIR}/lib/djv ${PROJECT_SOURCE_DIR}/bin
    NAMESPACE djv::ui
    FUNCTION getDJVTooltips)
# Private when building, so this library's own API is dllexport here and
# dllimport to everything else. Public when static, which a consumer does
# have to know: the API then carries no declspec at all.
if(BUILD_SHARED_LIBS)
    target_compile_definitions(djvUI PRIVATE DJV_UI_EXPORTS)
else()
    target_compile_definitions(djvUI PUBLIC DJV_UI_STATIC)
endif()
target_link_libraries(djvUI djvModels djvResource tlRender::tlUI)
set_target_properties(djvUI PROPERTIES FOLDER lib)
set_target_properties(djvUI PROPERTIES PUBLIC_HEADER "${HEADERS}")

install(
    TARGETS djvUI
    EXPORT djvUITargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include/djv/UI COMPONENT dev)
install(
    EXPORT djvUITargets
    FILE djvUITargets.cmake
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/djv"
    NAMESPACE djv::
    COMPONENT dev)
