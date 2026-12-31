set(HEADERS
    AdjustmentsTest.h
    AnnotationsModelTest.h
    AudioModelTest.h
    ColorModelTest.h
    ColorTabsModelTest.h
    DisplaysModelTest.h
    ExportQueueTest.h
    FilesModelTest.h
    HUDTest.h
    InfoTest.h
    ModelsTestUtil.h
    MarkersModelTest.h
    ParseTest.h
    PlaylistTest.h
    RecentFilesModelTest.h
    ReviewTest.h
    SettingsKeysTest.h
    SettingsModelTest.h
    ShellCommandTest.h
    StrokeTest.h
    ShuttleTest.h
    StatusTest.h
    WipeTest.h
    TimeUnitsModelTest.h
    ToolsModelTest.h
    ViewportModelTest.h)

set(SOURCE
    AdjustmentsTest.cpp
    AnnotationsModelTest.cpp
    AudioModelTest.cpp
    ColorModelTest.cpp
    ColorTabsModelTest.cpp
    DisplaysModelTest.cpp
    ExportQueueTest.cpp
    FilesModelTest.cpp
    HUDTest.cpp
    InfoTest.cpp
    MarkersModelTest.cpp
    ParseTest.cpp
    PlaylistTest.cpp
    RecentFilesModelTest.cpp
    ReviewTest.cpp
    SettingsKeysTest.cpp
    SettingsModelTest.cpp
    ShellCommandTest.cpp
    StrokeTest.cpp
    ShuttleTest.cpp
    StatusTest.cpp
    WipeTest.cpp
    TimeUnitsModelTest.cpp
    ToolsModelTest.cpp
    ViewportModelTest.cpp)

# Static, for the reason in ftk's TestLib.
add_library(djvModelsTest STATIC ${SOURCE} ${HEADERS})
set_target_properties(djvModelsTest PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(djvModelsTest
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/lib>
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/tests>
        $<INSTALL_INTERFACE:include>)

target_link_libraries(djvModelsTest djvModels ftkTestLib)

set_target_properties(djvModelsTest PROPERTIES FOLDER tests)
