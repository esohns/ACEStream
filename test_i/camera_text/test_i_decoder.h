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

#ifndef TEST_I_DECODER_T_H
#define TEST_I_DECODER_T_H

#include "ace/Global_Macros.h"

#include "stream_streammodule_base.h"

#include "stream_dec_tesseract_decoder.h"

#include "test_i_camera_text_common.h"
#include "test_i_message.h"

// forward declaration(s)
class ACE_Message_Block;
class Stream_IAllocator;

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          ////////////////////////////////
          typename ConfigurationType,
          ////////////////////////////////
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          ////////////////////////////////
          typename MediaType> // video
class Test_I_Decoder_T
 : public Stream_Decoder_TesseractDecoder_T<ACE_SYNCH_USE,
                                            TimePolicyType,
                                            ConfigurationType,
                                            ControlMessageType,
                                            DataMessageType,
                                            SessionMessageType,
                                            MediaType>
{
  typedef Stream_Decoder_TesseractDecoder_T<ACE_SYNCH_USE,
                                            TimePolicyType,
                                            ConfigurationType,
                                            ControlMessageType,
                                            DataMessageType,
                                            SessionMessageType,
                                            MediaType> inherited;

 public:
  // *TODO*: on MSVC 2015u3 the accurate declaration does not compile
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  typedef Stream_IStream_T<ACE_SYNCH_USE, TimePolicyType> ISTREAM_T;
  Test_I_Decoder_T (ISTREAM_T*); // stream handle
#else
  Test_I_Decoder_T (typename inherited::ISTREAM_T*); // stream handle
#endif // ACE_WIN32 || ACE_WIN64
  inline virtual ~Test_I_Decoder_T () {}

  // override (part of) Stream_IModuleHandler_T
  virtual bool initialize (const ConfigurationType&,
                           Stream_IAllocator*);

  // implement (part of) Stream_ITaskBase
  virtual void handleDataMessage (DataMessageType*&, // data message handle
                                  bool&);            // return value: pass message downstream ?
  virtual void handleSessionMessage (SessionMessageType*&, // session message handle
                                     bool&);               // return value: pass message downstream ?

 private:
  // convenient types
  typedef Test_I_Decoder_T<ACE_SYNCH_USE,
                           TimePolicyType,
                           ConfigurationType,
                           ControlMessageType,
                           DataMessageType,
                           SessionMessageType,
                           MediaType> OWN_TYPE_T;

  ACE_UNIMPLEMENTED_FUNC (Test_I_Decoder_T ())
  ACE_UNIMPLEMENTED_FUNC (Test_I_Decoder_T (const Test_I_Decoder_T&))
  ACE_UNIMPLEMENTED_FUNC (Test_I_Decoder_T& operator= (const Test_I_Decoder_T&))
};

// include template definition
#include "test_i_decoder.inl"

//////////////////////////////////////////

#if defined (ACE_WIN32) || defined (ACE_WIN64)
typedef Test_I_Decoder_T<ACE_MT_SYNCH,
                         Common_TimePolicy_t,
                         struct Test_I_CameraText_DirectShow_ModuleHandlerConfiguration,
                         Stream_ControlMessage_t,
                         Test_I_DirectShow_Message_t,
                         Test_I_DirectShow_SessionMessage_t,
                         struct _AMMediaType> Test_I_DirectShow_Decoder;

DATASTREAM_MODULE_INPUT_ONLY (Test_I_DirectShow_SessionData,                                // session data type
                              enum Stream_SessionMessageType,                                 // session event type
                              struct Test_I_CameraText_DirectShow_ModuleHandlerConfiguration, // module handler configuration type
                              libacestream_default_dec_tesseract_decoder_module_name_string,
                              Stream_INotify_t,                                               // stream notification interface type
                              Test_I_DirectShow_Decoder);                                     // module name

typedef Test_I_Decoder_T<ACE_MT_SYNCH,
                         Common_TimePolicy_t,
                         struct Test_I_CameraText_MediaFoundation_ModuleHandlerConfiguration,
                         Stream_ControlMessage_t,
                         Test_I_MediaFoundation_Message_t,
                         Test_I_MediaFoundation_SessionMessage_t,
                         IMFMediaType*> Test_I_MediaFoundation_Decoder;

DATASTREAM_MODULE_INPUT_ONLY (Test_I_MediaFoundation_SessionData,                                  // session data type
                              enum Stream_SessionMessageType,                                      // session event type
                              struct Test_I_CameraText_MediaFoundation_ModuleHandlerConfiguration, // module handler configuration type
                              libacestream_default_dec_tesseract_decoder_module_name_string,
                              Stream_INotify_t,                                                    // stream notification interface type
                              Test_I_MediaFoundation_Decoder);                                     // module name
#else
typedef Test_I_Decoder_T<ACE_MT_SYNCH,
                         Common_TimePolicy_t,
                         struct Test_I_V4L_ModuleHandlerConfiguration,
                         Stream_ControlMessage_t,
                         Test_I_Message_t,
                         Test_I_V4L_SessionMessage_t,
                         struct Stream_MediaFramework_V4L_Format> Test_I_V4L_Decoder;

DATASTREAM_MODULE_INPUT_ONLY (Test_I_V4L_SessionData,                                        // session data type
                              enum Stream_SessionMessageType,                                // session event type
                              struct Test_I_V4L_ModuleHandlerConfiguration,                  // module handler configuration type
                              libacestream_default_dec_tesseract_decoder_module_name_string,
                              Stream_INotify_t,                                              // stream notification interface type
                              Test_I_V4L_Decoder);                                           // module name
#endif // ACE_WIN32 || ACE_WIN64

#endif
