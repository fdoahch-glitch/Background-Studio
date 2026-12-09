cmake_minimum_required(VERSION 3.24)
project(AIBackgroundStudio VERSION 0.3.0 DESCRIPTION "Open-source AI background and virtual camera studio" LANGUAGES CXX)

include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME "Build the shared ONNX Runtime CPU segmentation provider" OFF)
set(ONNXRUNTIME_ROOT "" CACHE PATH "ONNX Runtime SDK root directory")
set(AIBG_PERSON_MODEL "" CACHE FILEPATH "Optional real ONNX person-segmentation model used by integration tests")

if(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME)
    find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h
        HINTS "${ONNXRUNTIME_ROOT}/include"
              "${ONNXRUNTIME_ROOT}/include/onnxruntime/core/session"
        REQUIRED
    )
    find_library(ONNXRUNTIME_LIBRARY NAMES onnxruntime
        HINTS "${ONNXRUNTIME_ROOT}/lib" "${ONNXRUNTIME_ROOT}/lib64"
        REQUIRED
    )
    add_library(aibg-segmentation-core STATIC src/core/OnnxSegmentationEngine.cpp)
    target_include_directories(aibg-segmentation-core PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
        "${ONNXRUNTIME_INCLUDE_DIR}"
    )
    target_link_libraries(aibg-segmentation-core PUBLIC "${ONNXRUNTIME_LIBRARY}")
    target_compile_definitions(aibg-segmentation-core PUBLIC AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=1)
    set_target_properties(aibg-segmentation-core PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()
option(AI_BACKGROUND_STUDIO_BUILD_APP "Build the standalone Qt desktop application" ON)
option(AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN "Build the native OBS Studio filter module" OFF)
set(OBS_SDK_ROOT "" CACHE PATH "OBS/libobs SDK prefix (or official OBS plugin-template .deps install prefix)")
set(OBS_PLUGIN_INSTALL_DIR "" CACHE PATH "OBS plugin bundle root, e.g. $ENV{APPDATA}/obs-studio/plugins/ai-background-studio")

if(OBS_SDK_ROOT)
    list(PREPEND CMAKE_PREFIX_PATH "${OBS_SDK_ROOT}")
endif()

if(AI_BACKGROUND_STUDIO_BUILD_APP)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
    find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Qml Quick Multimedia)

    qt_add_executable(ai-background-studio
        src/main.cpp
        src/FramePipeline.cpp src/FramePipeline.h
        src/SegmentationEngine.cpp src/SegmentationEngine.h
        src/SegmentationService.cpp src/SegmentationService.h
        src/BackgroundCompositor.cpp src/BackgroundCompositor.h
        src/BackgroundCompositorService.cpp src/BackgroundCompositorService.h
        src/CompositedPreview.cpp src/CompositedPreview.h
    )
    qt_policy(SET QTP0001 NEW)
    qt_add_qml_module(ai-background-studio
        URI AIBackgroundStudio
        VERSION 1.0
        QML_FILES app/qml/Main.qml
    )
    target_link_libraries(ai-background-studio PRIVATE
        Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Multimedia
    )

    if(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME)
        target_link_libraries(ai-background-studio PRIVATE aibg-segmentation-core)
        target_compile_definitions(ai-background-studio PRIVATE AI_BACKGROUND_STUDIO_WITH_CORE_ONNX=1)
    endif()

    if(WIN32)
        set_target_properties(ai-background-studio PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()

    install(TARGETS ai-background-studio BUNDLE DESTINATION . RUNTIME DESTINATION bin)
endif()

if(AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN)
    find_package(libobs CONFIG REQUIRED)
    add_library(ai-background-studio-obs MODULE
        src/obs/ObsModule.cpp
    )
    target_include_directories(ai-background-studio-obs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    set_target_properties(ai-background-studio-obs PROPERTIES
        PREFIX ""
        OUTPUT_NAME "ai-background-studio"
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
    )
    target_compile_definitions(ai-background-studio-obs PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
    )

    if(TARGET OBS::libobs)
        target_link_libraries(ai-background-studio-obs PRIVATE OBS::libobs)
    elseif(TARGET libobs)
        target_link_libraries(ai-background-studio-obs PRIVATE libobs)
    else()
        message(FATAL_ERROR "libobs was found but exported neither OBS::libobs nor libobs target")
    endif()

    if(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME)
        target_link_libraries(ai-background-studio-obs PRIVATE aibg-segmentation-core)
        target_compile_definitions(ai-background-studio-obs PRIVATE AI_BACKGROUND_STUDIO_WITH_CORE_ONNX=1)
    endif()

    if(OBS_PLUGIN_INSTALL_DIR)
        install(TARGETS ai-background-studio-obs
            LIBRARY DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/bin/64bit"
            RUNTIME DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/bin/64bit"
        )
        install(FILES src/obs/locale/en-US.ini
            DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/data/locale"
        )
    endif()
endif()

if(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME AND WIN32)
    find_file(ONNXRUNTIME_RUNTIME_LIBRARY NAMES onnxruntime.dll
        HINTS "${ONNXRUNTIME_ROOT}/lib" "${ONNXRUNTIME_ROOT}/bin"
        REQUIRED
    )
    find_file(ONNXRUNTIME_SHARED_PROVIDER NAMES onnxruntime_providers_shared.dll
        HINTS "${ONNXRUNTIME_ROOT}/lib" "${ONNXRUNTIME_ROOT}/bin"
    )
    if(AI_BACKGROUND_STUDIO_BUILD_APP)
        install(FILES "${ONNXRUNTIME_RUNTIME_LIBRARY}" DESTINATION bin)
        if(ONNXRUNTIME_SHARED_PROVIDER)
            install(FILES "${ONNXRUNTIME_SHARED_PROVIDER}" DESTINATION bin)
        endif()
    endif()
    if(AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN AND OBS_PLUGIN_INSTALL_DIR)
        install(FILES "${ONNXRUNTIME_RUNTIME_LIBRARY}"
            DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/bin/64bit")
        if(ONNXRUNTIME_SHARED_PROVIDER)
            install(FILES "${ONNXRUNTIME_SHARED_PROVIDER}"
                DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/bin/64bit")
        endif()
    endif()
endif()

if(AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN AND OBS_PLUGIN_INSTALL_DIR
   AND AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME AND AIBG_PERSON_MODEL)
    if(NOT EXISTS "${AIBG_PERSON_MODEL}")
        message(FATAL_ERROR "AIBG_PERSON_MODEL does not exist: ${AIBG_PERSON_MODEL}")
    endif()
    install(FILES "${AIBG_PERSON_MODEL}"
        DESTINATION "${OBS_PLUGIN_INSTALL_DIR}/data/models"
        RENAME "selfie_multiclass_256x256.onnx"
    )
endif()

if(BUILD_TESTING)
    add_executable(core-frame-contract-tests tests/core_frame_contract_test.cpp)
    target_include_directories(core-frame-contract-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/core")
    target_compile_options(core-frame-contract-tests PRIVATE
        "$<$<CXX_COMPILER_ID:MSVC>:/UNDEBUG>"
        "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-UNDEBUG>"
    )
    add_test(NAME core-frame-contract-tests COMMAND core-frame-contract-tests)

    if(AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME)
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        set(AIBG_TEST_MODEL "${CMAKE_CURRENT_BINARY_DIR}/testdata/mean-rgb-mask.onnx")
        add_custom_command(
            OUTPUT "${AIBG_TEST_MODEL}"
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/create_test_segmentation_model.py"
                "${AIBG_TEST_MODEL}"
            DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/create_test_segmentation_model.py"
            COMMENT "Generating deterministic ONNX inference fixture"
            VERBATIM
        )
        add_custom_target(aibg-test-model DEPENDS "${AIBG_TEST_MODEL}")
        add_executable(onnx-segmentation-engine-tests
            tests/onnx_segmentation_engine_test.cpp
        )
        target_link_libraries(onnx-segmentation-engine-tests PRIVATE aibg-segmentation-core)
        target_compile_options(onnx-segmentation-engine-tests PRIVATE
            "$<$<CXX_COMPILER_ID:MSVC>:/UNDEBUG>"
            "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-UNDEBUG>"
        )
        add_dependencies(onnx-segmentation-engine-tests aibg-test-model)
        add_test(NAME onnx-segmentation-engine-tests
            COMMAND onnx-segmentation-engine-tests "${AIBG_TEST_MODEL}")

        if(AIBG_PERSON_MODEL)
            if(NOT EXISTS "${AIBG_PERSON_MODEL}")
                message(FATAL_ERROR "AIBG_PERSON_MODEL does not exist: ${AIBG_PERSON_MODEL}")
            endif()
            add_executable(onnx-person-model-smoke-tests
                tests/onnx_person_model_smoke_test.cpp
            )
            target_link_libraries(onnx-person-model-smoke-tests PRIVATE aibg-segmentation-core)
            target_compile_options(onnx-person-model-smoke-tests PRIVATE
                "$<$<CXX_COMPILER_ID:MSVC>:/UNDEBUG>"
                "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-UNDEBUG>"
            )
            add_test(NAME onnx-person-model-smoke-tests
                COMMAND onnx-person-model-smoke-tests "${AIBG_PERSON_MODEL}")
        endif()
    endif()

    if(AI_BACKGROUND_STUDIO_BUILD_APP)
        find_package(Qt6 6.6 REQUIRED COMPONENTS Test)

        qt_add_executable(frame-pipeline-tests
            tests/frame_pipeline_test.cpp src/FramePipeline.cpp src/FramePipeline.h
        )
        target_include_directories(frame-pipeline-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(frame-pipeline-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Multimedia Qt6::Test)
        add_test(NAME frame-pipeline-tests COMMAND frame-pipeline-tests)

        qt_add_executable(segmentation-engine-tests
            tests/segmentation_engine_test.cpp src/SegmentationEngine.cpp src/SegmentationEngine.h
        )
        target_include_directories(segmentation-engine-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(segmentation-engine-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
        add_test(NAME segmentation-engine-tests COMMAND segmentation-engine-tests)

        qt_add_executable(background-compositor-tests
            tests/background_compositor_test.cpp src/BackgroundCompositor.cpp src/BackgroundCompositor.h
        )
        target_include_directories(background-compositor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(background-compositor-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
        add_test(NAME background-compositor-tests COMMAND background-compositor-tests)
    endif()
endif()
