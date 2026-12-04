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

#ifndef STREAM_MODULE_ONNXRUNTIME_H
#define STREAM_MODULE_ONNXRUNTIME_H

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#undef None
#endif // ACE_WIN32 || ACE_WIN64
#include "onnxruntime_c_api.h"

#include "ace/Global_Macros.h"
#include "ace/Synch_Traits.h"

#include "common_time_common.h"

#include "stream_common.h"
#include "stream_task_base_synch.h"

#include "stream_lib_mediatype_converter.h"

extern const char libacestream_default_ml_onnxruntime_module_name_string[];

void ORT_API_CALL
acestream_onnx_module_logging_cb (void*,
                                  OrtLoggingLevel,
                                  const char*,
                                  const char*,
                                  const char*,
                                  const char*);

template <typename ConfigurationType,
          ////////////////////////////////
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          ////////////////////////////////
          typename MediaType> // session data-
class Stream_Module_ONNXRuntime_T
 : public Stream_TaskBaseSynch_T<ACE_MT_SYNCH,
                                 Common_TimePolicy_t,
                                 ConfigurationType,
                                 ControlMessageType,
                                 DataMessageType,
                                 SessionMessageType,
                                 enum Stream_ControlType,
                                 enum Stream_SessionMessageType,
                                 struct Stream_UserData>
 , public Stream_MediaFramework_MediaTypeConverter_T<MediaType>
{
  typedef Stream_TaskBaseSynch_T<ACE_MT_SYNCH,
                                 Common_TimePolicy_t,
                                 ConfigurationType,
                                 ControlMessageType,
                                 DataMessageType,
                                 SessionMessageType,
                                 enum Stream_ControlType,
                                 enum Stream_SessionMessageType,
                                 struct Stream_UserData> inherited;
  typedef Stream_MediaFramework_MediaTypeConverter_T<MediaType> inherited2;

 public:
  Stream_Module_ONNXRuntime_T (typename inherited::ISTREAM_T*); // stream handle
  virtual ~Stream_Module_ONNXRuntime_T ();

  // override (part of) Stream_IModuleHandler_T
  virtual bool initialize (const ConfigurationType&,
                           Stream_IAllocator* = NULL);

  // implement (part of) Stream_ITaskBase
  virtual void handleDataMessage (DataMessageType*&, // data message handle
                                  bool&);            // return value: pass message downstream ?
  virtual void handleSessionMessage (SessionMessageType*&, // session message handle
                                     bool&);               // return value: pass message downstream ?

 protected:
  OrtApi*                   APIHandle_;
  OrtEnv*                   env_;
  OrtMemoryInfo*            memory_info_;
  OrtSession*               session_;

  Common_Image_Resolution_t resolution_;

  // helper methods
  // *WARNING*: the fourth argument must be free()d !
  void hwc_to_chw (const uint8_t*, // data
                   unsigned int,   // height
                   unsigned int,   // width
                   float*&);       // data
  void chw_to_hwc (const float*, // data
                   unsigned int, // height
                   unsigned int, // width
                   uint8_t*);    // data

 private:
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_ONNXRuntime_T ())
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_ONNXRuntime_T (const Stream_Module_ONNXRuntime_T&))
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_ONNXRuntime_T& operator= (const Stream_Module_ONNXRuntime_T&))
};

//////////////////////////////////////////

// include template definition
#include "stream_module_onnxruntime.inl"

#endif
