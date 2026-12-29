if (WIN32)
 include (directxsdk)
endif (WIN32)
include (ffmpeg)
include (gstreamer)

set (CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CMAKE_CURRENT_SOURCE_DIR}/../dev/scripts")
include (libcamera)
include (pipewire)

set (CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CMAKE_CURRENT_SOURCE_DIR}/../dec/scripts")
include (libnoise)

set (CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CMAKE_CURRENT_SOURCE_DIR}/scripts")
include (sox)

if (UNIX)
 include (FindPkgConfig)
 pkg_check_modules (PKG_ALSA REQUIRED alsa)
 pkg_check_modules (PKG_V4L REQUIRED libv4l2)
elseif (WIN32)
 include (DirectXBaseClasses)
endif ()

add_library (${PROJECT_NAME}_MediaFramework STATIC "")

if (GSTREAMER_SUPPORT)
 add_library (${PROJECT_NAME}_GStreamerSrc SHARED "")
endif (GSTREAMER_SUPPORT)

if (WIN32)
 if (${CMAKE_SYSTEM_VERSION} LESS 5.1)      # < Windows XP (see: <sdkddkver.h>)
 elseif (${CMAKE_SYSTEM_VERSION} LESS 6.0)  # < Windows Vista
  option (VMR9_USE "prefer DirectShow Video Mixing Renderer 9 (VMR-9) over VMR-7" OFF)
  if (VMR9_USE)
   #*TODO*: this should probably be a global compile definition, use add_compile_definitions () here
   target_compile_definitions (${PROJECT_NAME}_MediaFramework PUBLIC
                               -DVMR9_USE)
  endif (VMR9_USE)
 else ()                                    # Some other Windows
 endif ()
endif (WIN32)

if (WIN32)
 if (CMAKE_BUILD_TYPE STREQUAL Debug)
  target_compile_definitions (${PROJECT_NAME}_MediaFramework PUBLIC
                              -DD3D_DEBUG_INFO)
  # *NOTE*: DirectShow uses 'DEBUG'
  target_compile_definitions (${PROJECT_NAME}_MediaFramework PUBLIC
                              -DDEBUG)
 endif (CMAKE_BUILD_TYPE STREQUAL Debug)
endif (WIN32)

if (DIRECTXSDK_SUPPORT)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${DIRECTXSDK_INCLUDE_DIR}>)
endif (DIRECTXSDK_SUPPORT)
if (FFMPEG_SUPPORT)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${ffmpeg_INCLUDE_DIRS}>)
endif (FFMPEG_SUPPORT)
if (LIBCAMERA_SUPPORT)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${LIBCAMERA_INCLUDE_DIRS}>)
endif (LIBCAMERA_SUPPORT)
if (LIBPIPEWIRE_SUPPORT)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             "$<BUILD_INTERFACE:${LIBPIPEWIRE_INCLUDE_DIRS}>")
endif (LIBPIPEWIRE_SUPPORT)
if (SOX_SUPPORT)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${SOX_INCLUDE_DIRS}>)
endif (SOX_SUPPORT)

if (UNIX)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${PKG_ALSA_INCLUDE_DIRS}>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${PKG_V4L_INCLUDE_DIRS}>)
elseif (WIN32)
 if (DIRECTSHOW_BASECLASSES_SUPPORT)
  target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                              $<BUILD_INTERFACE:${DS_BASECLASSES_INCLUDE_DIRS}>)
 endif (DIRECTSHOW_BASECLASSES_SUPPORT)
endif ()

target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                            "$<BUILD_INTERFACE:${ACE_INCLUDE_DIR}>")

if (UNIX)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             "$<BUILD_INTERFACE:${Common_INCLUDE_DIRS}>")
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/input>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/image>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/log>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/signal>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/task>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/timer>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/Common/src/ui>)
elseif (WIN32)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../3rd_party/msvc>)

 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             "$<BUILD_INTERFACE:${Common_INCLUDE_DIRS}>")
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/error>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/input>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/image>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/log>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/signal>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/task>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/timer>)
 target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../../Common/src/ui>)
endif ()
target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                            $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}>)
target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../../include>)
target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>)
# *TODO*: remove ASAP
target_include_directories (${PROJECT_NAME}_MediaFramework PUBLIC
                            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../dec>)
if (UNIX)
 set (CMAKE_INCLUDE_CURRENT_DIR ON)
endif (UNIX)

if (GSTREAMER_SUPPORT)
 target_include_directories (${PROJECT_NAME}_GStreamerSrc PUBLIC
                             "$<BUILD_INTERFACE:${GSTREAMER_INCLUDE_DIRS}>")

 target_include_directories (${PROJECT_NAME}_GStreamerSrc PUBLIC
                             "$<BUILD_INTERFACE:${ACE_INCLUDE_DIR}>")

 target_include_directories (${PROJECT_NAME}_GStreamerSrc PUBLIC
                             $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}>)
endif (GSTREAMER_SUPPORT)

############## next target ################
set (source_files
     stream_lib_common.h
     stream_lib_defines.h
     stream_lib_imediatype.h
     stream_lib_macros.h
     stream_lib_mediatype_converter.cpp
     stream_lib_mediatype_converter.h
     stream_lib_mediatype_converter.inl
     stream_lib_tagger.cpp
     stream_lib_tagger.h
     stream_lib_tagger.inl
     stream_lib_tools.cpp
     stream_lib_tools.h)
if (FFMPEG_SUPPORT)
 set (source_files
      ${source_files}
      stream_lib_ffmpeg_common.h)
endif (FFMPEG_SUPPORT)
if (LIBCAMERA_SUPPORT)
 set (source_files
      ${source_files}
      stream_lib_libcamera_common.h)
endif (LIBCAMERA_SUPPORT)
if (LIBPIPEWIRE_SUPPORT)
 set (source_files
      ${source_files}
      stream_lib_pipewire_common.h
      stream_lib_pipewire_defines.h
      stream_lib_pipewire_tools.cpp
      stream_lib_pipewire_tools.h)
endif (LIBPIPEWIRE_SUPPORT)
if (UNIX)
 set (source_files
      ${source_files}
      stream_lib_alsa_common.h
      stream_lib_alsa_defines.h
      stream_lib_alsa_tools.cpp
      stream_lib_alsa_tools.h
      stream_lib_v4l_common.h
      stream_lib_v4l_defines.h)
elseif (WIN32)
 set (source_files
      ${source_files}
      stream_lib_directdraw_common.h
      stream_lib_directdraw_tools.cpp
      stream_lib_directdraw_tools.h
      stream_lib_directshow_common.h
      stream_lib_directshow_message_base.cpp
      stream_lib_directshow_message_base.h
      stream_lib_directshow_message_base.inl
      stream_lib_directshow_source.cpp
      stream_lib_directshow_source.h
      stream_lib_directshow_source.inl
      stream_lib_directshow_target.cpp
      stream_lib_directshow_target.h
      stream_lib_directshow_target.inl
      stream_lib_directshow_tools.cpp
      stream_lib_directshow_tools.h
      stream_lib_directsound_common.h
      stream_lib_directsound_tools.cpp
      stream_lib_directsound_tools.h
      stream_lib_guids.h
      stream_lib_mediafoundation_callback.cpp
      stream_lib_mediafoundation_callback.h
      stream_lib_mediafoundation_callback.inl
      stream_lib_mediafoundation_common.h
      stream_lib_mediafoundation_mediasource.cpp
      stream_lib_mediafoundation_mediasource.h
      stream_lib_mediafoundation_mediasource.inl
      stream_lib_mediafoundation_message_base.cpp
      stream_lib_mediafoundation_message_base.h
      stream_lib_mediafoundation_message_base.inl
      stream_lib_mediafoundation_null.cpp
      stream_lib_mediafoundation_null.h
      stream_lib_mediafoundation_source.cpp
      stream_lib_mediafoundation_source.h
      stream_lib_mediafoundation_source.inl
      stream_lib_mediafoundation_target.cpp
      stream_lib_mediafoundation_target.h
      stream_lib_mediafoundation_target.inl
      stream_lib_mediafoundation_tools.cpp
      stream_lib_mediafoundation_tools.h)
 if (DIRECTSHOW_BASECLASSES_SUPPORT)
  set (source_files
       ${source_files}
       stream_lib_directshow_allocator.cpp
       stream_lib_directshow_allocator.h
       stream_lib_directshow_allocator.inl
       stream_lib_directshow_asynch_source_filter.cpp
       stream_lib_directshow_asynch_source_filter.h
       stream_lib_directshow_asynch_source_filter.inl
       stream_lib_directshow_source_filter.cpp
       stream_lib_directshow_source_filter.h
       stream_lib_directshow_source_filter.inl)
 endif (DIRECTSHOW_BASECLASSES_SUPPORT)
endif ()
if (GSTREAMER_SUPPORT)
 set (source_files_gstreamer_src
      gstacestreamsrc.cpp
      gstacestreamsrc.h)
endif (GSTREAMER_SUPPORT)

# Include dir for installed targets
#set (INCLUDE_DIR include/${PROJECT_NAME}-${upstream_version})

unset (absolute_source_files)
foreach (source_file ${source_files})
 get_filename_component (abs_source_file ${source_file} ABSOLUTE)
 list (APPEND absolute_source_files
   PRIVATE ${abs_source_file}
   )
endforeach ()
target_sources (${PROJECT_NAME}_MediaFramework
#                PRIVATE stdafx.cpp
                PRIVATE stdafx.h
                PRIVATE ${absolute_source_files})
if (GSTREAMER_SUPPORT)
 unset (absolute_source_files)
 foreach (source_file ${source_files_gstreamer_src})
  get_filename_component (abs_source_file ${source_file} ABSOLUTE)
  list (APPEND absolute_source_files
    PRIVATE ${abs_source_file}
    )
 endforeach ()
 target_sources (${PROJECT_NAME}_GStreamerSrc
#                PRIVATE stdafx.cpp
#                PRIVATE stdafx.h
                PRIVATE ${absolute_source_files})
endif (GSTREAMER_SUPPORT)

target_precompile_headers (${PROJECT_NAME}_MediaFramework
                           PUBLIC stdafx.h)

set_property (TARGET ${PROJECT_NAME}_MediaFramework PROPERTY FOLDER "modules")
if (GSTREAMER_SUPPORT)
 set_property (TARGET ${PROJECT_NAME}_GStreamerSrc PROPERTY FOLDER "modules/gstreamer")
endif (GSTREAMER_SUPPORT)

add_dependencies (${PROJECT_NAME}_MediaFramework Common)
add_dependencies (${PROJECT_NAME}_MediaFramework ${PROJECT_NAME})

if (DIRECTXSDK_SUPPORT)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${DIRECTXSDK_LIBRARIES})
endif (DIRECTXSDK_SUPPORT)
if (FFMPEG_SUPPORT)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${ffmpeg_LIBRARIES})
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${ffmpeg_2_LIBRARIES})
endif (FFMPEG_SUPPORT)
if (UNIX)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${PKG_ALSA_LIBRARIES})

 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC X11)

 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${PKG_V4L_LIBRARIES})
 if (LIBCAMERA_SUPPORT)
  target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${LIBCAMERA_LIBRARIES})
 endif (LIBCAMERA_SUPPORT)

 if (LIBPIPEWIRE_SUPPORT)
  target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${LIBPIPEWIRE_LIBRARIES})
 endif (LIBPIPEWIRE_SUPPORT)
elseif (WIN32)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC dsound.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC Mf.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC Mfplat.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC mfuuid.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC Shlwapi.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC strmiids.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC Winmm.lib)
 target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC wmcodecdspuuid.lib)
 if (DIRECTSHOW_BASECLASSES_SUPPORT)
  target_link_libraries (${PROJECT_NAME}_MediaFramework PUBLIC ${DS_BASECLASSES_LIBRARIES})
 endif (DIRECTSHOW_BASECLASSES_SUPPORT)
endif ()
if (GSTREAMER_SUPPORT)
 target_link_libraries (${PROJECT_NAME}_GStreamerSrc PUBLIC ${GSTREAMER_LIBRARIES_WITH_GLIB})

 target_link_libraries (${PROJECT_NAME}_GStreamerSrc PUBLIC ${ACE_LIBRARY})
endif (GSTREAMER_SUPPORT)

# add all targets to the build-tree export set
export (TARGETS ${PROJECT_NAME}_MediaFramework
        APPEND FILE "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Targets.cmake")
if (GSTREAMER_SUPPORT)
 export (TARGETS ${PROJECT_NAME}_GStreamerSrc
         APPEND FILE "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Targets.cmake")
endif (GSTREAMER_SUPPORT)

############### install files ################
unset (source_files)
set (source_files
     stream_lib_common.h
     stream_lib_defines.h
     stream_lib_imediatype.h
     stream_lib_macros.h
     stream_lib_mediatype_converter.h
     stream_lib_mediatype_converter.inl
     stream_lib_tagger.h
     stream_lib_tagger.inl
     stream_lib_tools.h)
if (FFMPEG_SUPPORT)
 set (source_files
      ${source_files}
      stream_lib_ffmpeg_common.h)
endif (FFMPEG_SUPPORT)
if (LIBCAMERA_SUPPORT)
 set (source_files
      ${source_files}
      stream_lib_libcamera_common.h)
endif (LIBCAMERA_SUPPORT)
if (UNIX)
 set (source_files
      ${source_files}
      stream_lib_alsa_common.h
      stream_lib_alsa_defines.h
      stream_lib_alsa_tools.h
      stream_lib_v4l_common.h
      stream_lib_v4l_defines.h)
elseif (WIN32)
 set (source_files
      ${source_files}
      stream_lib_directdraw_common.h
      stream_lib_directdraw_tools.h
      stream_lib_directshow_common.h
      stream_lib_directshow_message_base.h
      stream_lib_directshow_message_base.inl
      stream_lib_directshow_source.h
      stream_lib_directshow_source.inl
      stream_lib_directshow_target.h
      stream_lib_directshow_target.inl
      stream_lib_directshow_tools.h
      stream_lib_directsound_common.h
      stream_lib_directsound_tools.h
      stream_lib_guids.h
      stream_lib_mediafoundation_callback.h
      stream_lib_mediafoundation_callback.inl
      stream_lib_mediafoundation_common.h
      stream_lib_mediafoundation_mediasource.h
      stream_lib_mediafoundation_mediasource.inl
      stream_lib_mediafoundation_message_base.h
      stream_lib_mediafoundation_message_base.inl
      stream_lib_mediafoundation_null.h
      stream_lib_mediafoundation_source.h
      stream_lib_mediafoundation_source.inl
      stream_lib_mediafoundation_target.h
      stream_lib_mediafoundation_target.inl
      stream_lib_mediafoundation_tools.h)
 if (DIRECTSHOW_BASECLASSES_SUPPORT)
  set (source_files
       ${source_files}
       stream_lib_directshow_allocator.h
       stream_lib_directshow_allocator.inl
       stream_lib_directshow_asynch_source_filter.h
       stream_lib_directshow_asynch_source_filter.inl
       stream_lib_directshow_source_filter.h
       stream_lib_directshow_source_filter.inl)
 endif (DIRECTSHOW_BASECLASSES_SUPPORT)
endif ()
install (FILES
         ${source_files}
         DESTINATION "${INSTALL_INCLUDE_DIR}/${PROJECT_NAME}"
         COMPONENT mod_include)

install (TARGETS ${PROJECT_NAME}_MediaFramework
         EXPORT ${PROJECT_NAME}Targets
         ARCHIVE DESTINATION "${INSTALL_LIB_DIR}" COMPONENT mod_lib
         LIBRARY DESTINATION "${INSTALL_LIB_DIR}" COMPONENT mod_lib
         RUNTIME DESTINATION "${INSTALL_BIN_DIR}" COMPONENT mod_lib)
