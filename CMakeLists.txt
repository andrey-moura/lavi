#Require a minimum version
cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 20)

# Only what has LAVI_EXPORT_SYMBOL is exposed to the extensions, as on Windows
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" LAVILANG_PROJECT_VERSION)
string(STRIP "${LAVILANG_PROJECT_VERSION}" LAVILANG_PROJECT_VERSION)
set(LAVILANG_VERSION "${LAVILANG_PROJECT_VERSION}")

string(FIND "${LAVILANG_VERSION}" "-beta" IS_BETA)
if(NOT IS_BETA EQUAL -1)
    # Removes the -beta* part
    string(SUBSTRING "${LAVILANG_VERSION}" 0 ${IS_BETA} LAVILANG_VERSION)
endif()

string(FIND "${LAVILANG_VERSION}" "-alpha" IS_ALPHA)
if(NOT IS_ALPHA EQUAL -1)
    # Removes the -alpha* part
    string(SUBSTRING "${LAVILANG_VERSION}" 0 ${IS_ALPHA} LAVILANG_VERSION)
endif()

project(lavi VERSION ${LAVILANG_VERSION})

option(BUILD_LAVI_ANALYZER "Build lavi-analyzer" ON)

# Get the parent directory
get_filename_component(LAVILANG_PARENT_DIRECTORY ${CMAKE_CURRENT_LIST_DIR} DIRECTORY)
include_directories(${CMAKE_CURRENT_LIST_DIR}/include)

include(${CMAKE_CURRENT_LIST_DIR}/modules/andy/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/modules/andy-console/CMakeLists.txt)

include("${CMAKE_CURRENT_LIST_DIR}/src/builtin_libs/net_extension/CMakeLists.txt")
include("${CMAKE_CURRENT_LIST_DIR}/src/builtin_libs/yaml_extension/CMakeLists.txt")

add_library(lavi-lang
    ${CMAKE_CURRENT_LIST_DIR}/src/api.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/function.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/source_position.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/preprocessor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/extension.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/error.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/interpreter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/object.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/lexer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/parser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/config.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/builtin_libs.cpp

    ${CMAKE_CURRENT_LIST_DIR}/src/yaml.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/hash.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/exception.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/file.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/interpreter_context.cpp

    ${CMAKE_CURRENT_LIST_DIR}/src/classes/std_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/andy_config_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/array_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/class_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/hash_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/directory_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/double_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/false_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/file_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/float_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/function_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/integer_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/null_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/path_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/string_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/system_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/true_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/exception_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/random_class.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/high_resolution_time.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/classes/math_class.cpp

    ${LAVI_YAML_EXTENSION_SOURCES}
    ${LAVI_NET_EXTENSION_SOURCES}

    $<TARGET_OBJECTS:andy-console>
)

target_link_libraries(lavi-lang PRIVATE ${LAVI_NET_LIBRARIES} ${LAVI_DRAWING_BACKEND_LIBRARIES})

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    # It changes the size of the objects, so the programs which use the library
    # need it too
    target_compile_definitions(lavi-lang INTERFACE __ANDY_DEBUG__)
endif()

add_executable(lavi
    ${CMAKE_CURRENT_LIST_DIR}/src/lavi.cpp
)

if(FALSE)
    find_package(Clang REQUIRED)

    include_directories(${CLANG_INCLUDE_DIRS})

    add_executable(lavic++
        ${CMAKE_CURRENT_LIST_DIR}/src/lavic++.cpp
    )

    target_link_libraries(lavic++ PRIVATE lavi-lang libclang)
endif()

if(BUILD_LAVI_ANALYZER)
    add_executable(lavi-analyzer
        ${CMAKE_CURRENT_LIST_DIR}/src/analyzer.cpp
    )

    target_link_libraries(lavi-analyzer PRIVATE lavi-lang)
endif()

if(UNIX)
    find_package(Threads REQUIRED)

    target_link_libraries(lavi-lang PRIVATE ${CMAKE_DL_LIBS} ${CMAKE_THREAD_LIBS_INIT})
    target_link_options(lavi PRIVATE -Wl,--export-dynamic)

    # set_target_properties(lavi PROPERTIES LINK_SEARCH_START_STATIC ON)
    # set_target_properties(lavi PROPERTIES LINK_SEARCH_END_STATIC ON)
    # target_link_options(lavi PRIVATE -static-libgcc -static-libstdc++ -static)
elseif(WIN32)
    add_executable(lavi-installer WIN32 ${CMAKE_CURRENT_LIST_DIR}/win32/installer.cpp)
    if(EXISTS "${CMAKE_BINARY_DIR}/Release/lavi.exe")
        enable_language("RC")
        set(WIN32_RESOURCES ${CMAKE_CURRENT_LIST_DIR}/win32/resources.rc)
        target_sources(lavi PRIVATE ${WIN32_RESOURCES})
        target_sources(lavi-installer PRIVATE ${WIN32_RESOURCES})
    endif()

    add_dependencies(lavi-installer lavi)
    if(MSVC)
        SET_TARGET_PROPERTIES(lavi-installer PROPERTIES LINK_FLAGS "/MANIFESTUAC:/level='requireAdministrator' /uiAccess='false'")
    endif()
    target_compile_definitions(lavi-lang PRIVATE _WIN32_WINNT=0x0A00 LAVI_EXPORT)

    # Creates lavi.lib, which the extensions are linked to
    set_target_properties(lavi PROPERTIES ENABLE_EXPORTS ON)
endif()

target_link_libraries(lavi PRIVATE lavi-lang)

set(LAVILANG_PROJECT_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(LAVILANG_BUILD_DIR "${CMAKE_BINARY_DIR}")

if(WIN32)
    # Replace / with \\
    string(REPLACE "/" "\\\\" LAVILANG_PROJECT_DIR "${LAVILANG_PROJECT_DIR}")
    string(REPLACE "/" "\\\\" LAVILANG_BUILD_DIR "${LAVILANG_BUILD_DIR}")
endif()

add_definitions(-DLAVI_PROJECT_DIR="${CMAKE_CURRENT_LIST_DIR}")
add_definitions(-DLAVI_BUILD_DIR="${CMAKE_BINARY_DIR}")
add_definitions(-DLAVI_VERSION="${LAVILANG_PROJECT_VERSION}")

# Install lavi executable
install(TARGETS lavi RUNTIME DESTINATION bin ARCHIVE DESTINATION lib)
if(BUILD_LAVI_ANALYZER)
    # Install lavi-analyzer executable
    install(TARGETS lavi-analyzer DESTINATION bin)
endif()

# Utilities that are also available as commands
set(LAVI_COMMANDS lvspec lvperfcmp lvcxx lvdoc)

if(WIN32)
    set(LAVI_COMMAND_EXTENSION ".cmd")
endif()

foreach(LAVI_COMMAND ${LAVI_COMMANDS})
    set(LAVI_COMMAND_FILE
        "${CMAKE_BINARY_DIR}/${LAVI_COMMAND}${LAVI_COMMAND_EXTENSION}"
    )
    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/command${LAVI_COMMAND_EXTENSION}.in"
        "${LAVI_COMMAND_FILE}"
        @ONLY
    )
    install(PROGRAMS "${LAVI_COMMAND_FILE}" DESTINATION bin)
endforeach()

# Install lavi-lang library
install(TARGETS lavi-lang DESTINATION lib)
# Install lavi-lang headers
install(DIRECTORY include/lavi DESTINATION include)
install(DIRECTORY utility DESTINATION src/lavi)

install(EXPORT LaviTargets
    FILE LaviTargets.cmake
    NAMESPACE Lavi::
    DESTINATION lib/cmake/Lavi
)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    ${CMAKE_BINARY_DIR}/LaviConfigVersion.cmake
    VERSION ${LAVILANG_PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# The directory the utilities, such as 'lvcxx', are run from, see lavi::lang::config::src_dir
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(LAVI_UTILITY_DIR "${CMAKE_CURRENT_LIST_DIR}/utility")
elseif(WIN32)
    set(LAVI_UTILITY_DIR "C:/Program Files (x86)/lavi/src/lavi/utility")
else()
    set(LAVI_UTILITY_DIR "/usr/local/src/lavi/utility")
endif()

configure_file(
    ${CMAKE_SOURCE_DIR}/cmake/lavi-langConfig.cmake.in
    ${CMAKE_BINARY_DIR}/LaviConfig.cmake
    @ONLY
)

install(FILES
    ${CMAKE_BINARY_DIR}/LaviConfig.cmake
    ${CMAKE_BINARY_DIR}/LaviConfigVersion.cmake
    DESTINATION lib/cmake/Lavi
)

install(TARGETS lavi-lang
    EXPORT LaviTargets
)

# The specs written in C++. Each file is an executable, which is run by lvspec
file(GLOB_RECURSE LAVI_CPP_SPECS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_LIST_DIR}/spec/*_spec.cpp
)

# Built by lvspec before it runs the C++ specs
add_custom_target(cpp_specs)

add_library(lavi-spec OBJECT ${CMAKE_CURRENT_LIST_DIR}/src/spec.cpp)

foreach(LAVI_CPP_SPEC ${LAVI_CPP_SPECS})
    get_filename_component(LAVI_CPP_SPEC_NAME ${LAVI_CPP_SPEC} NAME_WE)

    add_executable(${LAVI_CPP_SPEC_NAME}
        ${LAVI_CPP_SPEC}
        $<TARGET_OBJECTS:lavi-spec>
    )

    target_link_libraries(${LAVI_CPP_SPEC_NAME} PRIVATE lavi-lang)
    add_dependencies(cpp_specs ${LAVI_CPP_SPEC_NAME})
endforeach()
