include (${CMAKE_CURRENT_SOURCE_DIR}/scripts/VersionConfig.cmake)

set (CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CMAKE_CURRENT_SOURCE_DIR}/modules/Common/scripts;${CMAKE_CURRENT_SOURCE_DIR}/../Common/scripts;${CMAKE_CURRENT_SOURCE_DIR}/scripts")
include (Configuration)
include (Macros)
include (OS)

cmake_minimum_required (VERSION 3.15)

cmake_policy (SET CMP0069 NEW) # IPO is enforced when enabled
include (CheckIPOSupported)
check_ipo_supported (RESULT IPO_SUPPORTED
                     OUTPUT IPO_REASON)

# global options
if (IPO_SUPPORTED)
 message (STATUS "-- IPO is supported: \"${IPO_REASON}\"")
 set (CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif (IPO_SUPPORTED)

set_property (GLOBAL PROPERTY USE_FOLDERS ON)

if (UNIX)
 find_program (CCACHE_PROGRAM ccache)
 set (ENV{CCACHE_DISABLE} "true")
endif (UNIX)

include (PrePreToolChain)

# *NOTE*: sets CMAKE_TOOLCHAIN_FILE, so include BEFORE project()
include (vcpkg_support)

# project
cmake_policy (SET CMP0048 NEW) # allow project VERSION
#cmake_policy (SET CMP0091 NEW) # MSVC runtime library flags are selected by an abstraction
project (${PROJECT_NAME}
         VERSION ${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_MICRO}
         DESCRIPTION ${${PROJECT_NAME}_PACKAGE_DESCRIPTION_SUMMARY}
         HOMEPAGE_URL ${${PROJECT_NAME}_PACKAGE_URL}
         LANGUAGES C CXX)

include (PreToolChain)
include (SetToolChain)
include (ToolChain)
# *NOTE*: or use the cmake.exe '-T' option instead
include (SetTargetPlatform)
include (TargetPlatform)

# directories
# override the installation directories ?
#set (CMAKE_ERROR_ON_ABSOLUTE_INSTALL_DESTINATION OFF)
if (UNIX)
 include (GNUInstallDirs)
# set (INSTALL_SHARE_DIR "share" CACHE PATH "Installation directory for shared files")
endif (UNIX)
set (INSTALL_LIB_DIR lib CACHE PATH "Installation directory for libraries")
set (INSTALL_BIN_DIR bin CACHE PATH "Installation directory for executables")
set (INSTALL_INCLUDE_DIR include CACHE PATH "Installation directory for header files")
set (INSTALL_SHARE_DIR share CACHE PATH "Installation directory for data files")
if (WIN32 AND NOT CYGWIN)
 set (DEF_INSTALL_CMAKE_DIR CMake)
else ()
 set (DEF_INSTALL_CMAKE_DIR lib/CMake/${PROJECT_NAME})
endif ()
set (INSTALL_CMAKE_DIR ${DEF_INSTALL_CMAKE_DIR} CACHE PATH "Installation directory for CMake files")

# make relative paths absolute (needed later on)
foreach (path BIN CMAKE SHARE INCLUDE LIB)
 set (var INSTALL_${path}_DIR)
 string (TOLOWER "${path}" RELATIVE_INSTALL_PATH)
 if (UNIX)
  set (${var} "${CMAKE_INSTALL_PREFIX}/${RELATIVE_INSTALL_PATH}")
 elseif (WIN32)
  set (${var} ${RELATIVE_INSTALL_PATH})
 endif ()
endforeach ()

# compiler options
include (compiler_init)

option (TRACING "enable tracing" OFF)
if (TRACING)
 add_definitions (-DACESTREAM_NTRACE=0)
else ()
 add_definitions (-DACESTREAM_NTRACE=1)
endif ()

include (valgrind)

option (BUILD_MODULES "build (git) sub-modules" OFF)

################################################################################
# policies
cmake_policy (SET CMP0007 NEW)
cmake_policy (SET CMP0011 NEW)
cmake_policy (SET CMP0074 NEW)

################################################################################

# configuration files
# Export the package for use from the build-tree
# (this registers the build-tree with a global CMake-registry)
export (PACKAGE ${PROJECT_NAME})

# Create the ACEStreamConfig.cmake and ACEStreamConfigVersion.cmake files
# *NOTE*: see: https://cmake.org/Wiki/CMake/Tutorials/How_to_create_a_ProjectConfig.cmake_file
#file (RELATIVE_PATH REL_INCLUDE_DIR "${INSTALL_CMAKE_DIR}" "${INSTALL_INCLUDE_DIR}")
# ... for the build tree
set (CONF_INCLUDE_DIRS "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}")
if (UNIX)
 set (NEWLINE_STYLE UNIX)
elseif (WIN32)
 set (NEWLINE_STYLE WIN32)
else ()
 set (NEWLINE_STYLE UNIX)
endif ()
configure_file (${PROJECT_NAME}Config.cmake.in
                "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
                @ONLY
                NEWLINE_STYLE ${NEWLINE_STYLE})
# ... for the install tree
set (CONF_INCLUDE_DIRS "\${ACEStream_CMAKE_DIR}/${REL_INCLUDE_DIR}")
configure_file (${PROJECT_NAME}Config.cmake.in
                "${PROJECT_BINARY_DIR}${CMAKE_FILES_DIRECTORY}/${PROJECT_NAME}Config.cmake"
                @ONLY
                NEWLINE_STYLE ${NEWLINE_STYLE})
# ... for both
configure_file (${PROJECT_NAME}ConfigVersion.cmake.in
                "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
                @ONLY
                NEWLINE_STYLE ${NEWLINE_STYLE})

configure_file (${CMAKE_CURRENT_SOURCE_DIR}/config.h.cmake.in
                ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_config.h
                @ONLY
                NEWLINE_STYLE ${NEWLINE_STYLE})
add_definitions (-DHAVE_CONFIG_H)

include (libraries_init)

################################################################################

add_subdirectory (src)

################################################################################

# Install the ACEStreamConfig.cmake and ACEStreamConfigVersion.cmake
install (FILES
         "${PROJECT_BINARY_DIR}${CMAKE_FILES_DIRECTORY}/${PROJECT_NAME}Config.cmake"
         "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
         DESTINATION "${INSTALL_CMAKE_DIR}" COMPONENT dev)
# Install the export set for use with the install-tree
install (EXPORT ${PROJECT_NAME}Targets
         DESTINATION "${INSTALL_CMAKE_DIR}" COMPONENT dev)

if (UNIX)
 install (FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_config.h
          DESTINATION ${INSTALL_INCLUDE_DIR}/${PROJECT_NAME}
          COMPONENT include)
elseif (WIN32)
 install (FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_config.h
          DESTINATION ${INSTALL_INCLUDE_DIR}
          COMPONENT include)
endif ()

if (UNIX)
 install (FILES ${PROJECT_SOURCE_DIR}/share/ACEStream_icon.ico
          DESTINATION ${INSTALL_SHARE_DIR}/${PROJECT_NAME}
          COMPONENT config)
elseif (WIN32)
 install (FILES ${PROJECT_SOURCE_DIR}/share/ACEStream_icon.ico
          DESTINATION ${INSTALL_SHARE_DIR}
          COMPONENT config)
endif ()

################################################################################
if (DEFINED ENV{LIB_ROOT})
 file (TO_CMAKE_PATH "$ENV{LIB_ROOT}/cmake-modules" CMAKE_MODULES_PATH)
else ()
 set (CMAKE_MODULES_PATH "modules/cmake-modules")
endif (DEFINED ENV{LIB_ROOT})
list (APPEND CMAKE_MODULE_PATH "${CMAKE_MODULES_PATH}")
#include (UseBackportedModules)
#cmake_policy (SET CMP0026 OLD)
#cmake_policy (SET CMP0053 OLD)
include (CreateLaunchers)
if (DEFINED ENV{LIB_ROOT})
 file (TO_CMAKE_PATH "$ENV{LIB_ROOT}/CMakeHelpers" CMAKE_HELPERS_PATH)
else ()
 set (CMAKE_HELPERS_PATH "modules/CMakeHelpers")
endif (DEFINED ENV{LIB_ROOT})
list (APPEND CMAKE_MODULE_PATH "${CMAKE_HELPERS_PATH}")
include (generate_product_version)

################################################################################

add_subdirectory (test_u)
add_subdirectory (test_i)

################################################################################

#if (UNIX)
# include (GNUInstallDirs)
#endif (UNIX)

#set (NSIS_PROJECT_FILE "${PROJECT_NAME}.nsi")
#add_custom_command (TARGET ${PROJECT_NAME}
#                    POST_BUILD
#                    COMMAND make_installer.bat ${NSIS_PROJECT_FILE}
#                    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/scripts"
#                    COMMENT "making installer..."
#                    VERBATIM)

# build a CPack driven installer package
# *NOTE*: "... If CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_NO_WARNINGS is NOT set, then
#         this file warns about required files that do not exist. You can set
#         this variable to ON before including this file to avoid the warning.
#         For example, the Visual Studio Express editions do not include the
#         redistributable files, so if you include this file on a machine with
#         only VS Express installed, you’ll get the warning. ..."
include (InstallRequiredSystemLibraries)
install (FILES ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
         DESTINATION ${INSTALL_BIN_DIR}
         COMPONENT lib)

#set (CPACK_PACKAGE_VERSION_MAJOR ${VERSION_MAJOR})
#set (CPACK_PACKAGE_VERSION_MINOR ${VERSION_MINOR})
#set (CPACK_PACKAGE_VERSION_PATCH ${VERSION_MICRO})
#set (CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE)
#set (CPACK_RESOURCE_FILE_README ${CMAKE_CURRENT_SOURCE_DIR}/README)

# build a CPack driven installer package
include (CPack)
