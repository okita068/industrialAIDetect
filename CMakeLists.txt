cmake_minimum_required(VERSION 3.16)

project(industrialAIDetect VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(OpenCV_DIR "D:/OpenCV/opencv_cuda_build/install/x64/vc17/lib")

find_package(Qt6 REQUIRED COMPONENTS Quick
    Sql
    SerialBus
    Charts
        )
find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia)
find_package(OpenCV REQUIRED)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appindustrialAIDetect
    main.cpp
    ImageHelper.h
)
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
qt_add_qml_module(appindustrialAIDetect
    URI industrialAIDetect
    QML_FILES
    Main.qml
    QML_FILES controlPage.qml
    QML_FILES ModelSetting.qml
    QML_FILES DetectSetting.qml
    QML_FILES ResultPreview.qml
    QML_FILES MButton.qml
    QML_FILES CMDOutPut.qml
    SOURCES ImageHelper.h
    SOURCES backend.h backend.cpp
    SOURCES yolomodel.h yolomodel.cpp
    QML_FILES Progress.qml
    QML_FILES
    SOURCES
    SOURCES imageprovider.h
    QML_FILES MainPage.qml
    SOURCES datasql.h
    SOURCES datasql.cpp
    QML_FILES Login.qml
    QML_FILES MessageBox.qml
    QML_FILES Register.qml
    SOURCES CameraHelper.h
    QML_FILES Simulate.qml
    QML_FILES MainWindow.qml
    QML_FILES LogPage.qml
)
include_directories(${OpenCV_INCLUDE_DIRS})


# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appindustrialAIDetect PROPERTIES
    #    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appindustrialAIDetect
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appindustrialAIDetect
    PRIVATE Qt6::Quick Qt6::Multimedia ${OpenCV_LIBS}
    Qt6::Sql
    Qt6::SerialBus
    ${OpenCV_LIBS}
    Qt6::Charts
    strmiids   # DirectShow 必须
    ole32      # COM 基础
    oleaut32   # OLE 自动化
    uuid       # GUID 支持
)


install(TARGETS appindustrialAIDetect
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
