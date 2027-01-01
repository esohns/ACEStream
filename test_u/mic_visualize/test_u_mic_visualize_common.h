/***************************************************************************
*   Copyright (C) 2009 by Erik Sohns   *
*   erik.sohns@web.de   *
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
*   This program is distributed in the hope that it will be useful,       *
*   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
*   GNU General Public License for more details.                          *
*                                                                         *
*   You should have received a copy of the GNU General Public License     *
*   along with this program; if not, write to the                         *
*   Free Software Foundation, Inc.,                                       *
*   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
***************************************************************************/

#ifndef TEST_U_MIC_VISUALIZE_COMMON_H
#define TEST_U_MIC_VISUALIZE_COMMON_H

#include <deque>
#include <list>
#include <map>
#include <string>

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "devicetopology.h"
#include "endpointvolume.h"
#include "Audioclient.h"
#include "mfapi.h"
#undef GetObject
#include "mfidl.h"
#include "strmif.h"
#else
#define ALSA_PCM_NEW_HW_PARAMS_API
extern "C"
{
#include "alsa/asoundlib.h"
}

#if defined (FFMPEG_SUPPORT)
#if defined (__cplusplus)
extern "C"
{
#include "libavutil/rational.h"
}
#endif /* __cplusplus */
#endif // FFMPEG_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64

#if defined (GTKGL_SUPPORT)
#if defined (GLEW_SUPPORT)
#include "GL/glew.h"
#endif // GLEW_SUPPORT
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "gl/GL.h"
#else
#include "GL/gl.h"
#endif // ACE_WIN32 || ACE_WIN64
#endif // GTKGL_SUPPORT

#if defined (GTK_SUPPORT)
#include "gtk/gtk.h"
#if defined (GTKGL_SUPPORT)
#if GTK_CHECK_VERSION (3,0,0)
#if GTK_CHECK_VERSION (3,16,0)
#else
#if defined (GTKGLAREA_SUPPORT)
#include "gtkgl/gdkgl.h"
#endif // GTKGLAREA_SUPPORT
#endif // GTK_CHECK_VERSION (3,16,0)
#else
#if defined (GTKGLAREA_SUPPORT)
#include "gtkgl/gdkgl.h"
#else
#include "gtk/gtkgl.h" // gtkglext
#endif // GTKGLAREA_SUPPORT
#endif // GTK_CHECK_VERSION (3,0,0)
#endif // GTKGL_SUPPORT
#endif // GTK_SUPPORT

#if defined (PROJECTM_SUPPORT)
#include "projectM-4/projectM.h"
#include "projectM-4/playlist.h"
#endif // PROJECTM_SUPPORT

#include "ace/Singleton.h"
#include "ace/Synch_Traits.h"

#include "common_isubscribe.h"
#include "common_inotify.h"
#include "common_statistic_handler.h"
#include "common_tools.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "common_error_tools.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "common_gl_camera.h"
#include "common_gl_shader.h"

#include "common_ui_windowtype_converter.h"
#if defined (GTK_SUPPORT)
#include "common_ui_gtk_builder_definition.h"
#include "common_ui_gtk_gl_common.h"
#include "common_ui_gtk_manager_common.h"
#endif // GTK_SUPPORT

#include "stream_common.h"
#include "stream_control_message.h"
#include "stream_inotify.h"
#include "stream_isessionnotify.h"
#include "stream_istreamcontrol.h"
#include "stream_messageallocatorheap_base.h"
#include "stream_session_data.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_dec_common.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_dev_common.h"

#include "stream_lib_common.h"
#include "stream_lib_defines.h"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_lib_directshow_common.h"
#include "stream_lib_directsound_common.h"
#include "stream_lib_mediafoundation_common.h"
#else
#include "stream_lib_pipewire_common.h"
#include "stream_lib_pipewire_defines.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_misc_common.h"

#include "stream_stat_common.h"
#include "stream_stat_defines.h"

#include "stream_vis_common.h"
#include "stream_vis_defines.h"
#if defined (GTK_SUPPORT)
#include "stream_vis_gtk_cairo_spectrum_analyzer.h"
#endif // GTK_SUPPORT

#include "test_u_common.h"
#include "test_u_defines.h"
#if defined (GTK_SUPPORT)
#include "test_u_gtk_common.h"
#endif // GTK_SUPPORT

#include "test_u_mic_visualize_defines.h"

// forward declarations
class Stream_IAllocator;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
class Test_U_DirectShow_Message;
class Test_U_DirectShow_SessionMessage;
class Test_U_DirectShow_Stream;
class Test_U_MediaFoundation_Message;
class Test_U_MediaFoundation_SessionMessage;
class Test_U_MediaFoundation_Stream;
#else
class Test_U_Message;
class Test_U_SessionMessage;
class Test_U_Stream;
#endif // ACE_WIN32 || ACE_WIN64

enum Test_U_MicVisualize_SourceType
{
  MICVISUALIZE_SOURCE_DEVICE,
  MICVISUALIZE_SOURCE_NOISE,
  MICVISUALIZE_SOURCE_FILE,
  ////////////////////////////////////////
  MICVISUALIZE_SOURCE_MAX,
  MICVISUALIZE_SOURCE_INVALID
};

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_MessageData
{
  Test_U_MicVisualize_DirectShow_MessageData ()
   : sample (NULL)
   , sampleTime (0)
   , index (-1)
  {}

  inline struct Test_U_MicVisualize_DirectShow_MessageData& operator+= (const struct Test_U_MicVisualize_DirectShow_MessageData& rhs_in) { ACE_ASSERT (false); return *this; }

  // DirectShow
  IMediaSample*                sample;
  double                       sampleTime;
  // WaveIn
  unsigned int                 index;
};
typedef Stream_DataBase_T<struct Test_U_MicVisualize_DirectShow_MessageData> Test_U_MicVisualize_DirectShow_MessageData_t;

struct Test_U_MicVisualize_MediaFoundation_MessageData
{
  Test_U_MicVisualize_MediaFoundation_MessageData ()
   : sample (NULL)
   , sampleTime (0)
   , index (-1)
  {}

  inline struct Test_U_MicVisualize_MediaFoundation_MessageData& operator+= (const struct Test_U_MicVisualize_MediaFoundation_MessageData& rhs_in) { ACE_ASSERT (false); return *this; }

  // Media Foundation
  IMFSample*   sample;
  LONGLONG     sampleTime;
  // WaveIn
  unsigned int index;
};
typedef Stream_DataBase_T<struct Test_U_MicVisualize_MediaFoundation_MessageData> Test_U_MicVisualize_MediaFoundation_MessageData_t;
#else
struct Test_U_MicVisualize_MessageData
{
  Test_U_MicVisualize_MessageData ()
   : deviceHandle (NULL)
   , release (false)
  {}

  inline struct Test_U_MicVisualize_MessageData& operator+= (const struct Test_U_MicVisualize_MessageData& rhs_in) { ACE_ASSERT (false); return *this; }

  struct _snd_pcm* deviceHandle; // (capture) device handle
  bool             release;
};
typedef Stream_DataBase_T<struct Test_U_MicVisualize_MessageData> Test_U_MicVisualize_MessageData_t;
#endif // ACE_WIN32 || ACE_WIN64

struct Test_U_MicVisualize_Statistic
 : Stream_Statistic
{
  Test_U_MicVisualize_Statistic ()
   : Stream_Statistic ()
   , amplitudeAverage (0.0)
   , amplitudeVariance (0.0)
   , streakAverage (0.0)
   , streakCount (0)
   , streakVariance (0.0)
   , volumeAverage (0.0)
   , volumeVariance (0.0)
  {}

  double     amplitudeAverage;
  double     amplitudeVariance;
  double     streakAverage;
  ACE_UINT64 streakCount;
  double     streakVariance;
  double     volumeAverage;
  double     volumeVariance;
};
typedef Common_StatisticHandler_T<struct Test_U_MicVisualize_Statistic> Test_U_MicVisualize_StatisticHandler_t;

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_SessionData
 : Test_U_SessionData
#else
class Test_U_MicVisualize_SessionData
 : public Test_U_ALSA_SessionData
#endif // ACE_WIN32 || ACE_WIN64
{
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
 public:
#endif // ACE_WIN32 || ACE_WIN64
  Test_U_MicVisualize_SessionData ()
#if defined (ACE_WIN32) || defined (ACE_WIN64)
   : Test_U_SessionData ()
#else
   : Test_U_ALSA_SessionData ()
//   , resolution ()
#endif // ACE_WIN32 || ACE_WIN64
   , statistic ()
  {}

  struct Test_U_MicVisualize_Statistic statistic;
};
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
typedef Stream_SessionData_T<Test_U_MicVisualize_SessionData> Test_U_MicVisualize_SessionData_t;
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_StreamState;
class Test_U_MicVisualize_DirectShow_SessionData
 : public Stream_SessionDataMediaBase_T<struct Test_U_MicVisualize_SessionData,
                                        struct _AMMediaType,
                                        struct Test_U_MicVisualize_DirectShow_StreamState,
                                        struct Test_U_MicVisualize_Statistic,
                                        struct Stream_UserData>
{
 public:
  Test_U_MicVisualize_DirectShow_SessionData ()
   : Stream_SessionDataMediaBase_T<struct Test_U_MicVisualize_SessionData,
                                   struct _AMMediaType,
                                   struct Test_U_MicVisualize_DirectShow_StreamState,
                                   struct Test_U_MicVisualize_Statistic,
                                   struct Stream_UserData> ()
   , builder (NULL)
  {}

  IGraphBuilder* builder;
};
typedef Stream_SessionData_T<Test_U_MicVisualize_DirectShow_SessionData> Test_U_MicVisualize_DirectShow_SessionData_t;

struct Test_U_MicVisualize_MediaFoundation_StreamState;
class Test_U_MicVisualize_MediaFoundation_SessionData
 : public Stream_SessionDataMediaBase_T<struct Test_U_MicVisualize_SessionData,
                                        IMFMediaType*,
                                        struct Test_U_MicVisualize_MediaFoundation_StreamState,
                                        struct Test_U_MicVisualize_Statistic,
                                        struct Stream_UserData>
{
 public:
  Test_U_MicVisualize_MediaFoundation_SessionData ()
   : Stream_SessionDataMediaBase_T<struct Test_U_MicVisualize_SessionData,
                                   IMFMediaType*,
                                   struct Test_U_MicVisualize_MediaFoundation_StreamState,
                                   struct Test_U_MicVisualize_Statistic,
                                   struct Stream_UserData> ()
   , rendererNodeId (0)
   , session (NULL)
   , sourceFormat (NULL)
  {}

  TOPOID           rendererNodeId;
  IMFMediaSession* session;
  IMFMediaType*    sourceFormat;
};
typedef Stream_SessionData_T<Test_U_MicVisualize_MediaFoundation_SessionData> Test_U_MicVisualize_MediaFoundation_SessionData_t;
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
typedef Stream_ISessionDataNotify_T<Test_U_MicVisualize_DirectShow_SessionData,
                                    enum Stream_SessionMessageType,
                                    Test_U_DirectShow_Message,
                                    Test_U_DirectShow_SessionMessage> Test_U_MicVisualize_DirectShow_ISessionNotify_t;
typedef std::list<Test_U_MicVisualize_DirectShow_ISessionNotify_t*> Test_U_MicVisualize_DirectShow_Subscribers_t;
typedef Test_U_MicVisualize_DirectShow_Subscribers_t::iterator Test_U_MicVisualize_DirectShow_SubscribersIterator_t;

typedef Stream_ISessionDataNotify_T<Test_U_MicVisualize_MediaFoundation_SessionData,
                                    enum Stream_SessionMessageType,
                                    Test_U_MediaFoundation_Message,
                                    Test_U_MediaFoundation_SessionMessage> Test_U_MicVisualize_MediaFoundation_ISessionNotify_t;
typedef std::list<Test_U_MicVisualize_MediaFoundation_ISessionNotify_t*> Test_U_MicVisualize_MediaFoundation_Subscribers_t;
typedef Test_U_MicVisualize_MediaFoundation_Subscribers_t::iterator Test_U_MicVisualize_MediaFoundation_SubscribersIterator_t;
#else
typedef Stream_ISessionDataNotify_T<Test_U_MicVisualize_SessionData,
                                    enum Stream_SessionMessageType,
                                    Test_U_Message,
                                    Test_U_SessionMessage> Test_U_MicVisualize_ISessionNotify_t;
typedef std::list<Test_U_MicVisualize_ISessionNotify_t*> Test_U_MicVisualize_Subscribers_t;
typedef Test_U_MicVisualize_Subscribers_t::iterator Test_U_MicVisualize_SubscribersIterator_t;
#endif // ACE_WIN32 || ACE_WIN64
struct Test_U_MicVisualize_ModuleHandlerConfiguration
 : Test_U_ModuleHandlerConfiguration
{
  Test_U_MicVisualize_ModuleHandlerConfiguration ()
   : Test_U_ModuleHandlerConfiguration ()
   , bufferSize (MODULE_STAT_ANALYSIS_DEFAULT_BUFFER_SIZE)
   , deviceIdentifier ()
   , delayConfiguration (NULL)
   , dispatch (NULL)
   , generatorConfiguration (NULL)
#if defined (SOX_SUPPORT)
   , manageSoX (false)
#endif // SOX_SUPPORT
   , mute (false)
#if defined (PROJECTM_SUPPORT)
   , projectMConfiguration (NULL)
#endif // PROJECTM_SUPPORT
   , spectrumAnalyzerConfiguration (NULL)
#if defined (GTKGL_SUPPORT)
   , OpenGLTextureId (0)
   , VAO (0)
   , VBO (0)
   , EBO (0)
   , shader ()
   , spectrumAnalyzer3DMode (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_3DMODE)
#endif // GTKGL_SUPPORT
   , window ()
  {}

  unsigned int                                                          bufferSize; // statistic analysis
  struct Stream_Device_Identifier                                       deviceIdentifier; // capture/render
  struct Stream_Miscellaneous_DelayConfiguration*                       delayConfiguration;
  Stream_Statistic_IDispatch_t*                                         dispatch;
  struct Stream_MediaFramework_SoundGeneratorConfiguration*             generatorConfiguration;
#if defined (SOX_SUPPORT)
  bool                                                                  manageSoX;
#endif // SOX_SUPPORT
  bool                                                                  mute;
#if defined (PROJECTM_SUPPORT)
  struct Stream_Visualization_ProjectM_Configuration*                   projectMConfiguration;
#endif // PROJECTM_SUPPORT
  struct Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_Configuration* spectrumAnalyzerConfiguration;
#if defined (GTKGL_SUPPORT)
  GLuint                                                                OpenGLTextureId;
  GLuint                                                                VAO;
  GLuint                                                                VBO;
  GLuint                                                                EBO;
  Common_GL_Shader                                                      shader;
  enum Stream_Visualization_SpectrumAnalyzer_3DMode                     spectrumAnalyzer3DMode;
#endif /* GTKGL_SUPPORT */
  struct Common_UI_Window                                               window;
};

#if defined (ACE_WIN32) || defined (ACE_WIN64)
//extern const char stream_name_string_[];
struct Test_U_MicVisualize_DirectShow_StreamConfiguration;
struct Test_U_MicVisualize_DirectShow_ModuleHandlerConfiguration;
typedef Stream_Configuration_T<//stream_name_string_,
                               struct Test_U_MicVisualize_DirectShow_StreamConfiguration,
                               struct Test_U_MicVisualize_DirectShow_ModuleHandlerConfiguration> Test_U_MicVisualize_DirectShow_StreamConfiguration_t;
struct Test_U_MicVisualize_DirectShow_ModuleHandlerConfiguration
 : Test_U_MicVisualize_ModuleHandlerConfiguration
{
  Test_U_MicVisualize_DirectShow_ModuleHandlerConfiguration ()
   : Test_U_MicVisualize_ModuleHandlerConfiguration ()
   , builder (NULL)
   , effect (GUID_NULL)
   , effectOptions ()
   , filterConfiguration (NULL)
   , filterCLSID (GUID_NULL)
   , outputFormat ()
   , push (STREAM_LIB_DIRECTSHOW_FILTER_SOURCE_DEFAULT_PUSH)
   , sampleIsDataMessage (false)
   , streamConfiguration (NULL)
   , subscriber (NULL)
   , subscribers (NULL)
  {}

  IGraphBuilder*                                             builder;
  CLSID                                                      effect;
  union Stream_MediaFramework_DirectSound_AudioEffectOptions effectOptions;
  struct Test_U_MicVisualize_DirectShow_FilterConfiguration* filterConfiguration;
  CLSID                                                      filterCLSID;
  struct _AMMediaType                                        outputFormat;
  // *IMPORTANT NOTE*: 'asynchronous' filters implement IAsyncReader (downstream
  //                   filters 'pull' media samples), 'synchronous' filters
  //                   implement IMemInputPin and 'push' media samples to
  //                   downstream filters
  bool                                                       push;
  bool                                                       sampleIsDataMessage;
  Test_U_MicVisualize_DirectShow_StreamConfiguration_t*      streamConfiguration;
  Test_U_MicVisualize_DirectShow_ISessionNotify_t*           subscriber;
  Test_U_MicVisualize_DirectShow_Subscribers_t*              subscribers;
};

//extern const char stream_name_string_[];
struct Test_U_MicVisualize_MediaFoundation_StreamConfiguration;
struct Test_U_MicVisualize_MediaFoundation_ModuleHandlerConfiguration;
typedef Stream_Configuration_T<//stream_name_string_,
                               struct Test_U_MicVisualize_MediaFoundation_StreamConfiguration,
                               struct Test_U_MicVisualize_MediaFoundation_ModuleHandlerConfiguration> Test_U_MicVisualize_MediaFoundation_StreamConfiguration_t;
struct Test_U_MicVisualize_MediaFoundation_ModuleHandlerConfiguration
 : Test_U_MicVisualize_ModuleHandlerConfiguration
{
  Test_U_MicVisualize_MediaFoundation_ModuleHandlerConfiguration ()
   : Test_U_MicVisualize_ModuleHandlerConfiguration ()
   , effect (GUID_NULL)
   , effectOptions ()
   , manageMediaSession (false)
   , mediaFoundationConfiguration (NULL)
   , session (NULL)
   , outputFormat (NULL)
   , streamConfiguration (NULL)
   , subscriber (NULL)
   , subscribers (NULL)
  {
    //HRESULT result = MFCreateMediaType (&outputFormat);
    //if (FAILED (result))
    //  ACE_DEBUG ((LM_ERROR,
    //              ACE_TEXT ("failed to MFCreateMediaType(): \"%s\", continuing\n"),
    //              ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
  }

  CLSID                                                       effect;
  std::string                                                 effectOptions;
  bool                                                        manageMediaSession;
  struct Stream_MediaFramework_MediaFoundation_Configuration* mediaFoundationConfiguration;
  IMFMediaSession*                                            session;
  IMFMediaType*                                               outputFormat;
  Test_U_MicVisualize_MediaFoundation_StreamConfiguration_t*  streamConfiguration;
  Test_U_MicVisualize_MediaFoundation_ISessionNotify_t*       subscriber;
  Test_U_MicVisualize_MediaFoundation_Subscribers_t*          subscribers;
};
#else
struct Test_U_MicVisualize_ALSA_StreamConfiguration;
struct Test_U_MicVisualize_ALSA_ModuleHandlerConfiguration;
//extern const char stream_name_string_[];
typedef Stream_Configuration_T<//stream_name_string_,
                               struct Test_U_MicVisualize_ALSA_StreamConfiguration,
                               struct Test_U_MicVisualize_ALSA_ModuleHandlerConfiguration> Test_U_MicVisualize_ALSA_StreamConfiguration_t;
struct Test_U_MicVisualize_ALSA_ModuleHandlerConfiguration
 : Test_U_MicVisualize_ModuleHandlerConfiguration
{
  Test_U_MicVisualize_ALSA_ModuleHandlerConfiguration ()
   : Test_U_MicVisualize_ModuleHandlerConfiguration ()
   , ALSAConfiguration (NULL)
   , effect ()
   , effectOptions ()
   , nodeName (ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_PIPEWIRE_STEREO_MIX_NODE_NAME_DEFAULT))
   , outputFormat ()
#if defined (LIBPIPEWIRE_SUPPORT)
   , pipewireConfiguration (NULL)
#endif // LIBPIPEWIRE_SUPPORT
   , streamConfiguration (NULL)
   , subscriber (NULL)
  {
    deviceIdentifier.identifier =
      Stream_MediaFramework_ALSA_Tools::getDeviceName (STREAM_LIB_ALSA_DEVICE_DEFAULT,
                                                       SND_PCM_STREAM_CAPTURE);
  }

  struct Stream_MediaFramework_ALSA_Configuration*     ALSAConfiguration;
  std::string                                          effect;
  std::vector<std::string>                             effectOptions;
  std::string                                          nodeName; // pipewire source-
  struct Stream_MediaFramework_ALSA_MediaType          outputFormat;
#if defined (LIBPIPEWIRE_SUPPORT)
  struct Stream_MediaFramework_Pipewire_Configuration* pipewireConfiguration;
#endif // LIBPIPEWIRE_SUPPORT
  Test_U_MicVisualize_ALSA_StreamConfiguration_t*      streamConfiguration;
  Test_U_MicVisualize_ISessionNotify_t*                subscriber;
};
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_StreamState
 : Stream_State
{
  Test_U_MicVisualize_DirectShow_StreamState ()
   : Stream_State ()
   , sessionData (NULL)
  {}

  Test_U_MicVisualize_DirectShow_SessionData* sessionData;
};

struct Test_U_MicVisualize_MediaFoundation_StreamState
 : Stream_State
{
  Test_U_MicVisualize_MediaFoundation_StreamState ()
   : Stream_State ()
   , sessionData (NULL)
  {}

  Test_U_MicVisualize_MediaFoundation_SessionData* sessionData;
};
#else
struct Test_U_MicVisualize_StreamState
 : Stream_State
{
  Test_U_MicVisualize_StreamState ()
   : Stream_State ()
   , sessionData (NULL)
  {}

  Test_U_MicVisualize_SessionData* sessionData;
};
#endif // ACE_WIN32 || ACE_WIN64

struct Test_U_MicVisualize_StreamConfiguration
 : Stream_Configuration
{
  Test_U_MicVisualize_StreamConfiguration ()
   : Stream_Configuration ()
   , capturer (STREAM_DEVICE_CAPTURER_INVALID)
   , renderer (STREAM_DEVICE_RENDERER_INVALID)
   , sourceType (MICVISUALIZE_SOURCE_INVALID)
   , displayAnalyzer (true)
#if defined (PROJECTM_SUPPORT)
   , displayProjectM (true)
#endif // PROJECTM_SUPPORT
  {}

  enum Stream_Device_Capturer         capturer;
  enum Stream_Device_Renderer         renderer;
  enum Test_U_MicVisualize_SourceType sourceType;
  bool                                displayAnalyzer;
#if defined (PROJECTM_SUPPORT)
  bool                                displayProjectM;
#endif // PROJECTM_SUPPORT
};

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_StreamConfiguration
 : Test_U_MicVisualize_StreamConfiguration
{
  Test_U_MicVisualize_DirectShow_StreamConfiguration ()
   : Test_U_MicVisualize_StreamConfiguration ()
   , filterGraphConfiguration ()
   , format ()
  {
    capturer = STREAM_DEVICE_CAPTURER_DIRECTSHOW;
    renderer = STREAM_DEVICE_RENDERER_DIRECTSHOW;
    ACE_OS::memset (&format, 0, sizeof (struct _AMMediaType));
  }

  Stream_MediaFramework_DirectShow_Graph_t filterGraphConfiguration;
  struct _AMMediaType                      format;
};

struct Test_U_MicVisualize_MediaFoundation_StreamConfiguration
 : Test_U_MicVisualize_StreamConfiguration
{
  Test_U_MicVisualize_MediaFoundation_StreamConfiguration ()
   : Test_U_MicVisualize_StreamConfiguration ()
   , format (NULL)
  {
    capturer = STREAM_DEVICE_CAPTURER_MEDIAFOUNDATION;
    renderer = STREAM_DEVICE_RENDERER_MEDIAFOUNDATION;
  }

  IMFMediaType* format;
};
#else
struct Test_U_MicVisualize_ALSA_StreamConfiguration
 : Test_U_MicVisualize_StreamConfiguration
{
  Test_U_MicVisualize_ALSA_StreamConfiguration ()
   : Test_U_MicVisualize_StreamConfiguration ()
   , format ()
  {
    capturer = STREAM_DEVICE_CAPTURER_ALSA;
    renderer = STREAM_DEVICE_RENDERER_ALSA;
  }

  struct Stream_MediaFramework_ALSA_MediaType format;
};
#endif // ACE_WIN32 || ACE_WIN64

struct Test_U_MicVisualize_SignalHandlerConfiguration
 : Test_U_SignalHandlerConfiguration
{
  Test_U_MicVisualize_SignalHandlerConfiguration ()
   : Test_U_SignalHandlerConfiguration ()
   , actionTimerId (-1)
   , messageAllocator (NULL)
   , statisticReportingInterval (0)
  {}

  long               actionTimerId;
  Stream_IAllocator* messageAllocator;
  unsigned int       statisticReportingInterval; // statistic collecting interval (second(s)) [0: off]
};

struct Test_U_MicVisualize_Configuration
#if defined (GTK_USE)
 : Test_U_GTK_Configuration
#else
 : Test_U_Configuration
#endif // GTK_USE
{
  Test_U_MicVisualize_Configuration ()
#if defined (GTK_USE)
   : Test_U_GTK_Configuration ()
#else
   : Test_U_Configuration ()
#endif // GTK_USE
   , delayConfiguration ()
   , generatorConfiguration ()
   , signalHandlerConfiguration ()
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
   , streamConfiguration ()
#endif // ACE_WIN32 || ACE_WIN64
  {}

  struct Stream_Miscellaneous_DelayConfiguration           delayConfiguration;
  struct Stream_MediaFramework_SoundGeneratorConfiguration generatorConfiguration;
  struct Test_U_MicVisualize_SignalHandlerConfiguration    signalHandlerConfiguration;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  Test_U_MicVisualize_ALSA_StreamConfiguration_t           streamConfiguration;
#endif // ACE_WIN32 || ACE_WIN64
};

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_FilterConfiguration
 : Stream_MediaFramework_DirectShow_FilterConfiguration
{
  Test_U_MicVisualize_DirectShow_FilterConfiguration ()
   : Stream_MediaFramework_DirectShow_FilterConfiguration ()
   , module (NULL)
  {}

  Stream_Module_t* module; // handle
};

struct Test_U_MicVisualize_DirectShow_Configuration
 : Test_U_MicVisualize_Configuration
{
  Test_U_MicVisualize_DirectShow_Configuration ()
   : Test_U_MicVisualize_Configuration ()
   , allocatorProperties ()
   , filterConfiguration ()
   , pinConfiguration ()
   , streamConfiguration ()
  {
    ACE_OS::memset (&allocatorProperties, 0, sizeof (struct _AllocatorProperties));
    //allocatorProperties_.cBuffers = -1; // <-- use default
    allocatorProperties.cBuffers =
      STREAM_LIB_DIRECTSHOW_AUDIO_DEFAULT_SOURCE_BUFFERS;
    allocatorProperties.cbBuffer = -1; // <-- use default
    // *TODO*: IMemAllocator::SetProperties returns VFW_E_BADALIGN (0x8004020e)
    //         if this is -1/0 (why ?)
    //allocatorProperties_.cbAlign = -1;  // <-- use default
    allocatorProperties.cbAlign = 1;
    // *TODO*: IMemAllocator::SetProperties returns E_INVALIDARG (0x80070057)
    //         if this is -1/0 (why ?)
    //allocatorProperties.cbPrefix = -1; // <-- use default
    allocatorProperties.cbPrefix = 0;

    filterConfiguration.allocatorProperties = &allocatorProperties;
    filterConfiguration.pinConfiguration = &pinConfiguration;
    pinConfiguration.allocatorProperties = &allocatorProperties;
  }

  struct _AllocatorProperties                                    allocatorProperties; // IMediaSample-
  struct Test_U_MicVisualize_DirectShow_FilterConfiguration      filterConfiguration;
  struct Stream_MediaFramework_DirectShow_FilterPinConfiguration pinConfiguration;
  Test_U_MicVisualize_DirectShow_StreamConfiguration_t           streamConfiguration;
};

struct Test_U_MicVisualize_MediaFoundation_Configuration
 : Test_U_MicVisualize_Configuration
{
  Test_U_MicVisualize_MediaFoundation_Configuration ()
   : Test_U_MicVisualize_Configuration ()
   , mediaFoundationConfiguration ()
   , streamConfiguration ()
  {}

  struct Stream_MediaFramework_MediaFoundation_Configuration mediaFoundationConfiguration;
  Test_U_MicVisualize_MediaFoundation_StreamConfiguration_t  streamConfiguration;
};
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
typedef Stream_MessageAllocatorHeapBase_T<ACE_MT_SYNCH,
                                          struct Common_AllocatorConfiguration,
                                          Stream_ControlMessage_t,
                                          Test_U_DirectShow_Message,
                                          Test_U_DirectShow_SessionMessage> Test_U_DirectShow_MessageAllocator_t;

typedef Stream_IStreamControl_T<enum Stream_ControlType,
                                enum Stream_SessionMessageType,
                                enum Stream_StateMachine_ControlState,
                                struct Test_U_MicVisualize_DirectShow_StreamState> Test_U_MicVisualize_DirectShow_IStreamControl_t;

typedef Common_ISubscribe_T<Test_U_MicVisualize_DirectShow_ISessionNotify_t> Test_U_MicVisualize_DirectShow_ISubscribe_t;

typedef Stream_MessageAllocatorHeapBase_T<ACE_MT_SYNCH,
                                          struct Common_AllocatorConfiguration,
                                          Stream_ControlMessage_t,
                                          Test_U_MediaFoundation_Message,
                                          Test_U_MediaFoundation_SessionMessage> Test_U_MediaFoundation_MessageAllocator_t;

typedef Stream_IStreamControl_T<enum Stream_ControlType,
                                enum Stream_SessionMessageType,
                                enum Stream_StateMachine_ControlState,
                                struct Test_U_MicVisualize_MediaFoundation_StreamState> Test_U_MicVisualize_MediaFoundation_IStreamControl_t;

typedef Common_ISubscribe_T<Test_U_MicVisualize_MediaFoundation_ISessionNotify_t> Test_U_MicVisualize_MediaFoundation_ISubscribe_t;
#else
typedef Stream_MessageAllocatorHeapBase_T<ACE_MT_SYNCH,
                                          struct Common_AllocatorConfiguration,
                                          Stream_ControlMessage_t,
                                          Test_U_Message,
                                          Test_U_SessionMessage> Test_U_MessageAllocator_t;

typedef Stream_IStreamControl_T<enum Stream_ControlType,
                                enum Stream_SessionMessageType,
                                enum Stream_StateMachine_ControlState,
                                struct Test_U_MicVisualize_StreamState> Test_U_MicVisualize_IStreamControl_t;

typedef Common_ISubscribe_T<Test_U_MicVisualize_ISessionNotify_t> Test_U_MicVisualize_ISubscribe_t;
#endif // ACE_WIN32 || ACE_WIN64

//////////////////////////////////////////

 #if defined (FFTW_SUPPORT)
 typedef Common_Math_FFT_T<float, FFT_ALGORITHM_FFTW> Common_Math_FFT_t;
 #else
 typedef Common_Math_FFT_T<float, FFT_ALGORITHM_UNKNOWN> Common_Math_FFT_t;
 #endif // FFTW_SUPPORT

#if defined (GLUT_SUPPORT)
struct Test_U_GLUT_CBData
{
  Test_U_GLUT_CBData ()
   : fft (NULL)
   , lock (NULL)
   , windowId (-1)
   , windowTitle ()
   , wireframe (false)
   , camera ()
   , mouseX (0)
   , mouseY (0)
   , mouseLMBPressed (false)
   , shiftPressed (false)
#if defined (PROJECTM_SUPPORT)
   , projectMConfiguration (NULL)
#endif // PROJECTM_SUPPORT
  {}

  // canvas
  Common_Math_FFT_t*                                  fft;
  ACE_Thread_Mutex*                                   lock; // protect fft handle

  // window
  int                                                 windowId;
  std::string                                         windowTitle; // for screenshots

  // menu
  bool                                                wireframe;

  // camera
  Common_GL_Camera                                    camera;

  // mouse
  int                                                 mouseX;
  int                                                 mouseY;
  bool                                                mouseLMBPressed;

  // keyboard
  bool                                                shiftPressed;

#if defined (PROJECTM_SUPPORT)
  struct Stream_Visualization_ProjectM_Configuration* projectMConfiguration;
#endif // PROJECTM_SUPPORT
};
#endif // GLUT_SUPPORT

struct Test_U_MicVisualize_ProgressData
 : Test_U_UI_ProgressData
{
  Test_U_MicVisualize_ProgressData ()
   : Test_U_UI_ProgressData ()
   , bytesPerFrame (0)
   , statistic ()
  {}

  ACE_UINT32                           bytesPerFrame;
  struct Test_U_MicVisualize_Statistic statistic;
};

#if defined (GTK_SUPPORT)
#if GTK_CHECK_VERSION (4,0,0)
typedef Common_ISetP_T<GdkSurface> Test_U_Common_ISet_t;
#else
typedef Common_ISetP_T<GdkWindow> Test_U_Common_ISet_t;
#endif // GTK_CHECK_VERSION (4,0,0)
#endif // GTK_SUPPORT
struct Test_U_MicVisualize_UI_CBDataBase
 : Test_U_UI_CBData
{
  Test_U_MicVisualize_UI_CBDataBase ()
   : Test_U_UI_CBData ()
   , switchCaptureDevice (true)
#if defined (GTKGL_SUPPORT)
   , OpenGLInstructions (NULL)
   , OpenGLInstructionsLock (NULL)
#endif // GTKGL_SUPPORT
   , isFirst (true)
#if defined (GTKGL_SUPPORT)
   , objectRotation (0.0f)
   , objectRotationStep (1.0f)
#endif // GTKGL_SUPPORT
   , progressData ()
#if defined (GTK_SUPPORT)
   , resizeNotification (NULL)
   , spectrumAnalyzerCBData ()
#endif // GTK_SUPPORT
   , stream (NULL)
   , render2d (true)
#if defined (GTKGL_SUPPORT)
   , render3d (true)
#endif // GTKGL_SUPPORT
#if defined (GLUT_SUPPORT)
   , GLUTCBData ()
#endif // GLUT_SUPPORT
  {}

  // *NOTE*: iff the user specifies a capture device on the command line, do NOT
  //         autoselect a different one
  bool                                            switchCaptureDevice;
#if defined (GTKGL_SUPPORT)
  Stream_Visualization_GTKGL_Instructions_t*      OpenGLInstructions;
  ACE_Thread_Mutex*                               OpenGLInstructionsLock;
#endif // GTKGL_SUPPORT
  bool                                            isFirst; // first activation ?
#if defined (GTKGL_SUPPORT)
  GLfloat                                         objectRotation;
  GLfloat                                         objectRotationStep;
#endif // GTKGL_SUPPORT
  struct Test_U_MicVisualize_ProgressData         progressData;
#if defined (GTK_SUPPORT)
  Test_U_Common_ISet_t*                           resizeNotification;
  struct acestream_visualization_gtk_cairo_cbdata spectrumAnalyzerCBData;
#endif // GTK_SUPPORT
  Stream_IStreamControlBase*                      stream;

  bool                                            render2d;
#if defined (GTKGL_SUPPORT)
  bool                                            render3d;
#endif // GTKGL_SUPPORT

#if defined (GLUT_SUPPORT)
  struct Test_U_GLUT_CBData                       GLUTCBData;
#endif // GLUT_SUPPORT
};
#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_UI_CBData
 : Test_U_MicVisualize_UI_CBDataBase
{
  Test_U_MicVisualize_DirectShow_UI_CBData ()
   : Test_U_MicVisualize_UI_CBDataBase ()
   , configuration (NULL)
   , streamConfiguration (NULL)
   , subscribers ()
   , boostControl (NULL)
   , captureVolumeControl (NULL)
   , renderVolumeControl (NULL)
  {}

  struct Test_U_MicVisualize_DirectShow_Configuration* configuration;
  IAMStreamConfig*                                     streamConfiguration;
  Test_U_MicVisualize_DirectShow_Subscribers_t         subscribers;
  IAudioVolumeLevel*                                   boostControl;
  IAudioEndpointVolume*                                captureVolumeControl;
  ISimpleAudioVolume*                                  renderVolumeControl;
};

struct Test_U_MicVisualize_MediaFoundation_UI_CBData
 : Test_U_MicVisualize_UI_CBDataBase
{
  Test_U_MicVisualize_MediaFoundation_UI_CBData ()
   : Test_U_MicVisualize_UI_CBDataBase ()
   , configuration (NULL)
   , subscribers ()
   , boostControl (NULL)
   , captureVolumeControl (NULL)
   , renderVolumeControl (NULL)
  {}

  struct Test_U_MicVisualize_MediaFoundation_Configuration* configuration;
  Test_U_MicVisualize_MediaFoundation_Subscribers_t         subscribers;
  IAudioVolumeLevel*                                        boostControl;
  IAudioEndpointVolume*                                     captureVolumeControl;
  ISimpleAudioVolume*                                       renderVolumeControl;
};
#else
struct Test_U_MicVisualize_UI_CBData
 : Test_U_MicVisualize_UI_CBDataBase
{
  Test_U_MicVisualize_UI_CBData ()
   : Test_U_MicVisualize_UI_CBDataBase ()
   , configuration (NULL)
   , handle (NULL)
   , captureMixerHandle (NULL)
   , captureVolumeControl (NULL)
   , captureMaxVolumeLevel (0)
#if defined (LIBPIPEWIRE_SUPPORT)
   , pipewireConfiguration (NULL)
#endif // LIBPIPEWIRE_SUPPORT
   , playbackMixerHandle (NULL)
   , playbackVolumeControl (NULL)
   , playbackMaxVolumeLevel (0)
  {}

  struct Test_U_MicVisualize_Configuration* configuration;
  struct _snd_pcm*                          handle; // (capture) device handle
  snd_mixer_t*                              captureMixerHandle;
  snd_mixer_elem_t*                         captureVolumeControl;
  long                                      captureMaxVolumeLevel;
#if defined (LIBPIPEWIRE_SUPPORT)
  struct Stream_MediaFramework_Pipewire_Configuration* pipewireConfiguration;
#endif // LIBPIPEWIRE_SUPPORT
  snd_mixer_t*                              playbackMixerHandle;
  snd_mixer_elem_t*                         playbackVolumeControl;
  long                                      playbackMaxVolumeLevel;
};
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct Test_U_MicVisualize_DirectShow_ThreadData
 : Test_U_UI_ThreadData
{
  Test_U_MicVisualize_DirectShow_ThreadData ()
   : Test_U_UI_ThreadData ()
   , CBData (NULL)
  {
    mediaFramework = STREAM_MEDIAFRAMEWORK_DIRECTSHOW;
  }

  struct Test_U_MicVisualize_DirectShow_UI_CBData* CBData;
};

struct Test_U_MicVisualize_MediaFoundation_ThreadData
 : Test_U_UI_ThreadData
{
  Test_U_MicVisualize_MediaFoundation_ThreadData ()
   : Test_U_UI_ThreadData ()
   , CBData (NULL)
  {
    mediaFramework = STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION;
  }

  struct Test_U_MicVisualize_MediaFoundation_UI_CBData* CBData;
};
#else
struct Test_U_MicVisualize_ThreadData
 : Test_U_UI_ThreadData
{
  Test_U_MicVisualize_ThreadData ()
   : Test_U_UI_ThreadData ()
   , CBData (NULL)
  {}

  struct Test_U_MicVisualize_UI_CBData* CBData;
};
#endif // ACE_WIN32 || ACE_WIN64
#endif
