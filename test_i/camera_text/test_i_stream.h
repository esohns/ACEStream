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

#ifndef TEST_I_STREAM_H
#define TEST_I_STREAM_H

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0602) // _WIN32_WINNT_WIN8
#include "minwindef.h"
#else
#include "windef.h"
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0602)
#include "winnt.h"
#include "guiddef.h"
#undef GetObject
#include "mfidl.h"
#include "mfobjects.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "ace/Global_Macros.h"
#include "ace/Synch_Traits.h"

#include "common_time_common.h"

#include "stream_base.h"
#include "stream_common.h"

#include "test_i_camera_text_common.h"
#include "test_i_common_modules.h"
#include "test_i_message.h"
#include "test_i_session_message.h"

extern const char stream_name_string_[];

#if defined (ACE_WIN32) || defined (ACE_WIN64)
class Test_I_DirectShow_Stream
 : public Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_CameraText_DirectShow_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_CameraText_DirectShow_ModuleHandlerConfiguration,
                        Test_I_DirectShow_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_DirectShow_Message_t,
                        Test_I_DirectShow_SessionMessage_t,
                        struct Stream_UserData>
{
  typedef Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_CameraText_DirectShow_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_CameraText_DirectShow_ModuleHandlerConfiguration,
                        Test_I_DirectShow_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_DirectShow_Message_t,
                        Test_I_DirectShow_SessionMessage_t,
                        struct Stream_UserData> inherited;

 public:
  Test_I_DirectShow_Stream ();
  inline virtual ~Test_I_DirectShow_Stream () { inherited::shutdown (); }

  // implement (part of) Stream_IStreamControlBase
  virtual bool load (Stream_ILayout*, // i/o value: layout
                     bool&);          // return value: delete modules ?

  // implement Common_IInitialize_T
  virtual bool initialize (const inherited::CONFIGURATION_T&); // configuration

 private:
  ACE_UNIMPLEMENTED_FUNC (Test_I_DirectShow_Stream (const Test_I_DirectShow_Stream&))
  ACE_UNIMPLEMENTED_FUNC (Test_I_DirectShow_Stream& operator= (const Test_I_DirectShow_Stream&))

  // modules
  //Test_I_VfW_Source_Module                 source_;
  Test_I_DirectShow_Source_Module          source_;
  //Test_I_DirectShow_StatisticReport_Module statisticReport_;
#if defined (FFMPEG_SUPPORT)
  Test_I_DirectShow_LibAVDecoder_Module    decoder_; // --> uncompress to RGB
#endif // FFMPEG_SUPPORT
  ////////////////////////////////////////
#if defined (FFMPEG_SUPPORT)
  Test_I_DirectShow_LibAVConverter_Module  converter_; // --> 24-bit RGB (display format)
  Test_I_DirectShow_Distributor_Module     distributor_; // (sub-)branch ?
  Test_I_DirectShow_LibAVResize_Module     resizer_; // --> window size/fullscreen
#endif // FFMPEG_SUPPORT
#if defined (GTK_SUPPORT)
  Test_I_DirectShow_GTKCairoDisplay_Module GTKCairoDisplay_;
#endif // GTK_SUPPORT
  ////////////////////////////////////////
#if defined (FFMPEG_SUPPORT)
  Test_I_DirectShow_LibAVConverter_Module  converter_2; // --> 32-bit RGB (AVI format)
#endif // FFMPEG_SUPPORT
};

class Test_I_MediaFoundation_Stream
 : public Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_CameraText_MediaFoundation_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_CameraText_MediaFoundation_ModuleHandlerConfiguration,
                        Test_I_MediaFoundation_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_MediaFoundation_Message_t,
                        Test_I_MediaFoundation_SessionMessage_t,
                        struct Stream_UserData>
 , public IMFAsyncCallback
{
  typedef Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_CameraText_MediaFoundation_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_CameraText_MediaFoundation_ModuleHandlerConfiguration,
                        Test_I_MediaFoundation_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_MediaFoundation_Message_t,
                        Test_I_MediaFoundation_SessionMessage_t,
                        struct Stream_UserData> inherited;

 public:
  Test_I_MediaFoundation_Stream ();
  virtual ~Test_I_MediaFoundation_Stream ();

  // override (part of) Stream_IStreamControl_T
  virtual const Stream_Module_t* find (const std::string&) const; // module name
  virtual void start ();
  virtual void stop (bool = true,   // wait for completion ?
                     bool = true,   // recurse upstream (if any) ?
                     bool = false); // high priority ?

  // implement IMFAsyncCallback
  virtual STDMETHODIMP QueryInterface (const IID&,
                                       void**);
  virtual STDMETHODIMP_ (ULONG) AddRef ();
  virtual STDMETHODIMP_ (ULONG) Release ();
  virtual STDMETHODIMP GetParameters (DWORD*,  // return value: flags
                                      DWORD*); // return value: queue handle
  virtual STDMETHODIMP Invoke (IMFAsyncResult*); // asynchronous result handle

  // implement (part of) Stream_IStreamControlBase
  virtual bool load (Stream_ILayout*, // i/o value: layout
                     bool&);          // return value: delete modules ?

  // implement Common_IInitialize_T
  virtual bool initialize (const inherited::CONFIGURATION_T&); // configuration

 private:
  ACE_UNIMPLEMENTED_FUNC (Test_I_MediaFoundation_Stream (const Test_I_MediaFoundation_Stream&))
  ACE_UNIMPLEMENTED_FUNC (Test_I_MediaFoundation_Stream& operator= (const Test_I_MediaFoundation_Stream&))

  // modules
  Test_I_MediaFoundation_Source_Module                     source_;
  //Test_I_MediaFoundation_StatisticReport_Module            statisticReport_;
  //Test_I_MediaFoundation_MediaFoundationDisplay_Module     mediaFoundationDisplay_;
  //Test_I_MediaFoundation_MediaFoundationDisplayNull_Module mediaFoundationDisplayNull_;
  //Test_I_MediaFoundation_Direct3DDisplay_Module            display_;
  //Test_I_MediaFoundation_GTKCairoDisplay_Module            GTKCairoDisplay_;
  //Test_I_MediaFoundation_AVIEncoder_Module                 encoder_;

#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
  // media session
  IMFMediaSession*                                                 mediaSession_;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  ULONG                                                            referenceCount_;
};
#else
class Test_I_V4L_Stream
 : public Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_V4L_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_V4L_ModuleHandlerConfiguration,
                        Test_I_V4L_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_Message_t,
                        Test_I_V4L_SessionMessage_t,
                        struct Stream_UserData>
{
  typedef Stream_Base_T<ACE_MT_SYNCH,
                        Common_TimePolicy_t,
                        stream_name_string_,
                        enum Stream_ControlType,
                        enum Stream_SessionMessageType,
                        enum Stream_StateMachine_ControlState,
                        struct Stream_State,
                        struct Test_I_V4L_StreamConfiguration,
                        struct Stream_Statistic,
                        struct Test_I_V4L_ModuleHandlerConfiguration,
                        Test_I_V4L_SessionManager_t,
                        Stream_ControlMessage_t,
                        Test_I_Message_t,
                        Test_I_V4L_SessionMessage_t,
                        struct Stream_UserData> inherited;

 public:
  Test_I_V4L_Stream ();
  inline virtual ~Test_I_V4L_Stream () { inherited::shutdown (); }

  // implement (part of) Stream_IStreamControlBase
  virtual bool load (Stream_ILayout*, // i/o value: layout
                     bool&);          // return value: delete modules ?

  // implement Common_IInitialize_T
  virtual bool initialize (const typename inherited::CONFIGURATION_T&); // configuration

 private:
  ACE_UNIMPLEMENTED_FUNC (Test_I_V4L_Stream (const Test_I_V4L_Stream&))
  ACE_UNIMPLEMENTED_FUNC (Test_I_V4L_Stream& operator= (const Test_I_V4L_Stream&))

  // modules
  Test_I_V4L_Source_Module       source_;
  //  Test_I_StatisticReport_Module statisticReport_;
#if defined (FFMPEG_SUPPORT)
  Test_I_LibAVDecoder_Module     decoder_; // --> uncompress to RGB
#endif // FFMPEG_SUPPORT
  ////////////////////////////////////////
#if defined (FFMPEG_SUPPORT)
  Test_I_LibAVConverter_Module   converter_; // --> 24-bit RGB (display format)
  Test_I_Distributor_Module      distributor_; // (sub-)branch ?
  Test_I_LibAVResize_Module      resizer_; // --> window size/fullscreen
#endif // FFMPEG_SUPPORT
#if defined (GTK_SUPPORT)
  Test_I_GTKCairo_Display_Module GTKCairoDisplay_;
//  Test_I_Display_2_Module       display_2_;
#endif // GTK_SUPPORT
//  Test_I_Display_2_Module       display_2_;
  Test_I_X11_Display_Module      X11Display_;
  ////////////////////////////////////////
#if defined (FFMPEG_SUPPORT)
  Test_I_LibAVConverter_Module   converter_2; // --> 32-bit RGB (AVI format)
#endif // FFMPEG_SUPPORT
//  Test_I_V4L_AVIEncoder_Module  encoder_; // --> AVI
//  Test_I_FileWriter_Module      fileWriter_;
};
#endif // ACE_WIN32 || ACE_WIN64

#endif
