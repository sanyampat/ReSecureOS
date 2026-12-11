cmake_minimum_required(VERSION 3.20)
project(ReSecureOS VERSION 1.0 LANGUAGES CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "ReSecureOS requires Linux system interfaces.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
option(RESECURE_TESTS_ONLY "Build regression tests without applications or GUI" OFF)
option(RESECURE_CARVING_TESTS "Include raw-image carving regression tests" ON)
option(RESECURE_PYTHON "Build the Python extension" ON)
option(RESECURE_FLTK "Build the optional FLTK UI when available" ON)
option(RESECURE_TEST_SANITIZERS "Enable ASan and UBSan for regression tests" OFF)
option(RESECURE_TEST_WERROR "Treat regression-test compiler warnings as errors" ON)

if(RESECURE_TESTS_ONLY AND NOT BUILD_TESTING)
    message(FATAL_ERROR "RESECURE_TESTS_ONLY requires BUILD_TESTING=ON")
endif()

find_package(OpenSSL REQUIRED COMPONENTS Crypto)
if(NOT RESECURE_TESTS_ONLY)
    find_package(Threads REQUIRED)
    add_library(sih_core STATIC
        device/DriveManager.cpp
        sanitization/SanitizationEngine.cpp
        sanitization/DeviceCapabilityProbe.cpp
        sanitization/NvmeSanitizer.cpp
        sanitization/AtaSanitizer.cpp
        sanitization/ScsiSanitizer.cpp
        sanitization/GenericBlockSanitizer.cpp
        sanitization/Verification.cpp
        acquisition/HashEngine.cpp
        acquisition/WriteProtection.cpp
        acquisition/DiskImager.cpp
        acquisition/AcquisitionManager.cpp
        recovery/FileCarver.cpp
        recovery/FileValidator.cpp
        recovery/ConfidenceScorer.cpp
        recovery/FileClassifier.cpp)
    set_target_properties(sih_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_include_directories(sih_core PUBLIC
        "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/device")
    target_link_libraries(sih_core PUBLIC OpenSSL::Crypto Threads::Threads)

    foreach(app IN ITEMS device-test acquisition-test sanitizer recovery-test)
        add_executable(${app} apps/${app}/main.cpp)
        target_link_libraries(${app} PRIVATE sih_core)
    endforeach()

    if(RESECURE_FLTK)
        # Prefer the package config (FLTK 1.4); support older FindFLTK too.
        find_package(FLTK CONFIG QUIET)
        if(NOT FLTK_FOUND)
            set(FLTK_SKIP_OPENGL TRUE)
            set(FLTK_SKIP_FORMS TRUE)
            set(FLTK_SKIP_IMAGES TRUE)
            find_package(FLTK QUIET MODULE)
        endif()
        if(FLTK_FOUND)
            add_executable(sanitizer-ui apps/sanitizer-ui/main.cpp)
            target_link_libraries(sanitizer-ui PRIVATE sih_core)
            if(TARGET fltk::fltk)
                target_link_libraries(sanitizer-ui PRIVATE fltk::fltk)
            elseif(TARGET fltk)
                target_link_libraries(sanitizer-ui PRIVATE fltk)
            else()
                target_include_directories(sanitizer-ui SYSTEM PRIVATE ${FLTK_INCLUDE_DIR})
                target_link_libraries(sanitizer-ui PRIVATE ${FLTK_LIBRARIES})
            endif()
        else()
            message(STATUS "FLTK unavailable; skipping optional native GUI")
        endif()
    endif()

    if(RESECURE_PYTHON)
        set(PYBIND11_FINDPYTHON ON)
        find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
        find_package(pybind11 CONFIG REQUIRED)
        pybind11_add_module(cpp_sanitizer UI/sanitizer_ui.cpp)
        target_link_libraries(cpp_sanitizer PRIVATE sih_core)
        # Keep generated modules outside the checkout to prevent stale imports.
        set_target_properties(cpp_sanitizer PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/UI")
        if(BUILD_TESTING)
            add_test(NAME python-import-smoke
                COMMAND "${Python_EXECUTABLE}" -c
                "import sys; sys.path.insert(0, r'$<TARGET_FILE_DIR:cpp_sanitizer>'); import cpp_sanitizer; print(cpp_sanitizer.__file__)")
            set_tests_properties(python-import-smoke PROPERTIES TIMEOUT 30)
        endif()
    endif()
endif()

if(BUILD_TESTING)
    function(add_regression_test name)
        add_executable(${name} ${ARGN})
        target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}")
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
            if(RESECURE_TEST_WERROR)
                target_compile_options(${name} PRIVATE -Werror)
            endif()
            if(RESECURE_TEST_SANITIZERS)
                target_compile_options(${name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
                target_link_options(${name} PRIVATE -fsanitize=address,undefined)
            endif()
        elseif(RESECURE_TEST_SANITIZERS)
            message(FATAL_ERROR "Regression sanitizers require GCC or Clang")
        endif()
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES TIMEOUT 120 LABELS "regression;non-destructive")
        if(RESECURE_TEST_SANITIZERS)
            set_tests_properties(${name} PROPERTIES ENVIRONMENT
                "ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
        endif()
    endfunction()

    # Compile the exact implementation under test with the requested flags.
    # Interactive hardware applications are deliberately not registered in CTest.
    add_regression_test(acquisition-unit-tests
        tests/acquisition_tests.cpp acquisition/HashEngine.cpp acquisition/DiskImager.cpp)
    target_link_libraries(acquisition-unit-tests PRIVATE OpenSSL::Crypto)
    add_regression_test(device-safety-tests
        tests/device_safety_tests.cpp sanitization/SanitizationEngine.cpp sanitization/DeviceCapabilityProbe.cpp)
    add_regression_test(recovery-output-tests
        tests/recovery_output_tests.cpp recovery/FileClassifier.cpp acquisition/HashEngine.cpp)
    target_link_libraries(recovery-output-tests PRIVATE OpenSSL::Crypto)
    if(RESECURE_CARVING_TESTS)
        add_regression_test(carving-tests tests/carving_tests.cpp
            recovery/FileCarver.cpp recovery/FileValidator.cpp recovery/ConfidenceScorer.cpp)
    else()
        message(STATUS "Carving regression tests explicitly disabled; suite is incomplete")
    endif()
endif()

# Opt-in benchmarks use only generated regular files and never physical devices.
option(RESECURE_BENCHMARKS "Build synthetic acquisition benchmarks" OFF)
if(RESECURE_BENCHMARKS)
    add_executable(acquisition-benchmark benchmarks/acquisition_benchmark.cpp
        acquisition/DiskImager.cpp acquisition/HashEngine.cpp)
    target_include_directories(acquisition-benchmark PRIVATE "${PROJECT_SOURCE_DIR}")
    target_link_libraries(acquisition-benchmark PRIVATE OpenSSL::Crypto)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(acquisition-benchmark PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(BUILD_TESTING)
        add_test(NAME acquisition-benchmark-smoke COMMAND acquisition-benchmark --smoke)
        set_tests_properties(acquisition-benchmark-smoke PROPERTIES TIMEOUT 60 LABELS "benchmark;non-destructive")
    endif()
endif()
