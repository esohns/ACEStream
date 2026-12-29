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

#include "amvideo.h"
#include "d3d9types.h"
#include "dvdmedia.h"
#include "mferror.h"
#undef GetObject
#include "mfidl.h"
// *NOTE*: uuids.h doesn't have double include protection
#if defined (UUIDS_H)
#else
#define UUIDS_H
#include "uuids.h"
#endif // UUIDS_H
#include "vfwmsgs.h"

#include "ace/Log_Msg.h"
#include "ace/OS.h"

#include "common_file_tools.h"
#if defined (DIRECTXSDK_SUPPORT)
#include "common_image_tools.h"
#endif // DIRECTXSDK_SUPPORT

#include "common_ui_tools.h"

#include "stream_macros.h"
#include "stream_session_message_base.h"

#include "stream_file_defines.h"

#include "stream_lib_common.h"
#include "stream_lib_defines.h"
#include "stream_lib_directdraw_tools.h"
#include "stream_lib_directshow_tools.h"
#include "stream_lib_tools.h"

#include "stream_vis_common.h"
#include "stream_vis_defines.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::Stream_Vis_Target_Direct3D_T (ISTREAM_T* stream_in)
 : inherited (stream_in)
 , destinationRectangle_ ()
 , inputStride_ (0)
 , releaseDeviceHandle_ (false)
 , snapShotNextFrame_ (false)
 , transformation_ (NULL)
 , windowedResolution_ ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::Stream_Vis_Target_Direct3D_T"));

  if (unlikely (!SetRectEmpty (&destinationRectangle_)))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to SetRectEmpty(): \"%s\", continuing\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::~Stream_Vis_Target_Direct3D_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::~Stream_Vis_Target_Direct3D_T"));

  if (inherited::configuration_ &&
      inherited::configuration_->direct3DConfiguration &&
      !inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed)
  {
    inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed =
      TRUE;
    toggle ();
  } // end IF

  if (releaseDeviceHandle_)
  { ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);
    ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
    inherited::configuration_->direct3DConfiguration->handle->Release (); inherited::configuration_->direct3DConfiguration->handle = NULL;
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::handleControlMessage (ControlMessageType& controlMessage_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::handleControlMessage"));

  switch (controlMessage_in.type ())
  {
    case STREAM_CONTROL_MESSAGE_STEP_2:
      snapShotNextFrame_ = true;
      break;
    default:
      break;
  } // end SWITCH
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                            bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::handleDataMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  if (unlikely (inherited::resizing_))
    return; // done

  ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::configuration_->direct3DConfiguration->lock);

  HRESULT result = E_FAIL;
  bool reset_device_b = false;
  bool destroy_device_b = false;
  bool unlock_rect_b = false;
  IDirect3DSurface9 *d3d_surface_p = NULL, *d3d_surface_2 = NULL;
  struct _D3DLOCKED_RECT d3d_locked_rectangle_s;
  BYTE* scanline0_p;
  std::string filename_string;

  if (inputStride_ < 0)
  {
    // Bottom-up orientation. Return a pointer to the start of the last row
    // *in memory*, which is the top row of the image
    scanline0_p =
      (reinterpret_cast<BYTE*> (message_inout->rd_ptr ()) +
       (std::abs (inputStride_) * (inherited::resolution_.cy - 1)));
  } // end IF
  else
  {
    // Top-down orientation. Return a pointer to the start of the buffer
    scanline0_p = reinterpret_cast<BYTE*> (message_inout->rd_ptr ());
  } // end ELSE

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferCount >= 2);
  //ACE_ASSERT (swapChain_);
    
  // convert the frame to the display format by applying the appropriate
  // transformation (also copies it to a Direct3D surface)

  //result = swapChain_->GetBackBuffer (0,
  //                                    D3DBACKBUFFER_TYPE_MONO,
  //                                    &d3d_surface_p);
  result =
    inherited::configuration_->direct3DConfiguration->handle->GetBackBuffer (0,                       // swap chain
                                                                             1,                       // back buffer
                                                                             D3DBACKBUFFER_TYPE_MONO, // type
                                                                             &d3d_surface_p);         // return value: handle
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                //ACE_TEXT ("%s: failed to IDirect3DSwapChain9::GetBackBuffer(): \"%s\", returning\n"),
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  ACE_ASSERT (d3d_surface_p);

  ACE_OS::memset (&d3d_locked_rectangle_s, 0, sizeof (struct _D3DLOCKED_RECT));
  result = d3d_surface_p->LockRect (&d3d_locked_rectangle_s,
                                    NULL,
                                    D3DLOCK_NOSYSLOCK);
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::LockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = true;

  // sanity check(s)
  ACE_ASSERT (transformation_);
  //ACE_ASSERT (std::abs (d3d_locked_rectangle_s.Pitch) >= std::abs (inputStride_));
  try {
    transformation_ ((BYTE*)d3d_locked_rectangle_s.pBits,
                     d3d_locked_rectangle_s.Pitch,
                     scanline0_p,
                     inputStride_,
                     inherited::resolution_.cx,
                     inherited::resolution_.cy);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: caught exception in transformation callback, continuing\n"),
                inherited::mod_->name ()));
    goto error;
  }

  result = d3d_surface_p->UnlockRect ();
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = false;

  // save the frame ?
  if (likely (!snapShotNextFrame_))
    goto continue_;
  snapShotNextFrame_ = false;
  ACE_ASSERT (inherited::configuration_);
  filename_string = Common_File_Tools::getTempDirectory ();
  filename_string += ACE_DIRECTORY_SEPARATOR_CHAR;
  filename_string +=
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_DEFAULT_SCREENSHOT_FILENAME_PREFIX_STRING);
  filename_string +=
    Stream_MediaFramework_DirectDraw_Tools::toFilenameExtension (STREAM_VIS_RENDERER_VIDEO_DIRECTDRAW_3D_SCREENSHOT_DEFAULT_FORMAT);
#if defined (DIRECTXSDK_SUPPORT)
  if (unlikely (!Common_Image_Tools::save (filename_string,
                                           STREAM_VIS_RENDERER_VIDEO_DIRECTDRAW_3D_SCREENSHOT_DEFAULT_FORMAT,
                                           d3d_surface_p)))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Common_Image_Tools::save(), continuing\n"),
                inherited::mod_->name ()));
  else
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: saved screenshot \"%s\"\n"),
                inherited::mod_->name (),
                ACE_TEXT (filename_string.c_str ())));
#endif // DIRECTXSDK_SUPPORT

continue_:
  // stretch the frame to the output window dimensions
  result =
    inherited::configuration_->direct3DConfiguration->handle->GetBackBuffer (0,                       // swap chain
                                                                             0,                       // back buffer
                                                                             D3DBACKBUFFER_TYPE_MONO, // type
                                                                             &d3d_surface_2);         // return value: handle
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  ACE_ASSERT (d3d_surface_2);
  //// color-fill the back buffer ?
  //result = handle_->ColorFill (d3d_surface_2,
  //                             NULL,
  //                             D3DCOLOR_XRGB (0, 0, 0x80));
  //if (unlikely (FAILED (result)))
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::ColorFill(): \"%s\", returning\n"),
  //              inherited::mod_->name (),
  //              ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  //  goto error;
  //} // end IF

  result =
    inherited::configuration_->direct3DConfiguration->handle->StretchRect (d3d_surface_p,
                                                                           NULL,
                                                                           d3d_surface_2,
                                                                           //&destinationRectangle_,
                                                                           NULL, // use window/fullscreen mode dimensions
                                                                           D3DTEXF_NONE);
  if (unlikely (FAILED (result))) // D3DERR_INVALIDCALL: 0x8876086c
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::StretchRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  d3d_surface_p->Release (); d3d_surface_2->Release ();

  // present the frame
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
  result =
    inherited::configuration_->direct3DConfiguration->handle->PresentEx (NULL, // pSourceRect
                                                                         NULL, // pDestRect
                                                                         NULL, // hDestWindowOverride
                                                                         NULL, // pDirtyRegion
                                                                         0);   // dwFlags
#else
  result =
    inherited::configuration_->direct3DConfiguration->handle->Present (NULL,  // pSourceRect
                                                                       NULL,  // pDestRect
                                                                       NULL,  // hDestWindowOverride
                                                                       NULL); // pDirtyRegion
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  if (unlikely (FAILED (result)))
  {
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::PresentEx(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
#else
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9::Present(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
    goto error;
  } // end IF

  return;

error:
  if (unlock_rect_b)
  { ACE_ASSERT (d3d_surface_p);
    result = d3d_surface_p->UnlockRect ();
    if (FAILED (result))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  } // end IF
  if (d3d_surface_p)
    d3d_surface_p->Release ();
  if (d3d_surface_2)
    d3d_surface_2->Release ();

  this->notify (STREAM_SESSION_MESSAGE_ABORT, true);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                               bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::handleSessionMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  HRESULT result_2 = E_FAIL;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration);

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
      goto end; // --> shut down
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      SessionDataType& session_data_r =
        const_cast<SessionDataType&> (inherited::sessionData_->getR ());
      ACE_ASSERT (!session_data_r.formats.empty ());
      struct _AMMediaType media_type_s;
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));

      bool COM_initialized = Common_Tools::initializeCOM ();

      inherited::getMediaType (session_data_r.formats.back (),
                               STREAM_MEDIATYPE_VIDEO,
                               media_type_s);
      inherited::resolution_ =
        Stream_MediaFramework_DirectShow_Tools::toResolution (media_type_s);
      windowedResolution_ = inherited::resolution_;
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth =
        inherited::resolution_.cx;
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight =
        inherited::resolution_.cy;

      if (unlikely (!SetRectEmpty (&destinationRectangle_)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to SetRectEmpty(): \"%s\", continuing\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));

      HRESULT result = setTransformation (media_type_s.subtype);
      if (unlikely (FAILED (result)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::setTransformation(%s): \"%s\", aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_type_s.subtype, STREAM_MEDIAFRAMEWORK_DIRECTSHOW).c_str ()),
                    ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
        goto error;
      } // end IF
      // *NOTE*: always set this to a 32bit format, otherwise Stream_MediaFramework_DirectDraw_Tools::getDevice() fails;
      //         input data will be transformed to the 32bit format (see setTransformation above)
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferFormat =
        D3DFMT_X8R8G8B8;
      //Stream_MediaFramework_DirectDraw_Tools::toFormat (media_type_s.subtype,
      //                                                  STREAM_MEDIAFRAMEWORK_DIRECTSHOW);

      if (Stream_MediaFramework_Tools::isRGB (media_type_s.subtype,
                                              STREAM_MEDIAFRAMEWORK_DIRECTSHOW))
      {
        if (likely (InlineIsEqualGUID (media_type_s.formattype, FORMAT_VideoInfo)))
        { ACE_ASSERT (media_type_s.cbFormat == sizeof (struct tagVIDEOINFOHEADER));
          struct tagVIDEOINFOHEADER* video_info_header_p =
            reinterpret_cast<struct tagVIDEOINFOHEADER*> (media_type_s.pbFormat);
          inputStride_ =
            ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
        } // end IF
        else
        { ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_VideoInfo2));
          ACE_ASSERT (media_type_s.cbFormat == sizeof (struct tagVIDEOINFOHEADER2));
          struct tagVIDEOINFOHEADER2* video_info_header_p =
            reinterpret_cast<struct tagVIDEOINFOHEADER2*> (media_type_s.pbFormat);
          inputStride_ =
            ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
        } // end ELSE
      } // end IF
      else if (InlineIsEqualGUID (media_type_s.subtype, MEDIASUBTYPE_NV12))
        inputStride_ = inherited::resolution_.cx;
      else if (InlineIsEqualGUID (media_type_s.subtype, MEDIASUBTYPE_YUY2))
        inputStride_ = inherited::resolution_.cx;
      else
      {
        // *TODO*: compute input stride based on input format
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown media type (was: %s), aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_type_s.subtype, STREAM_MEDIAFRAMEWORK_DIRECTSHOW).c_str ())));
        goto error;
      } // end ELSE

      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);

      // start message pump ?
      if (!inherited::window_)
      { // need a window/message pump
        inherited::threadCount_ = 1;
        inherited::start (NULL);
        inherited::threadCount_ = 0;

        while (inherited::thr_count_ && !inherited::window_); // *TODO*: never do this
      } // end IF
      else if (!inherited::configuration_->direct3DConfiguration->handle)
      {
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
        IDirect3DDevice9Ex* handle_p = NULL;
#else
        IDirect3DDevice9* handle_p = NULL;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
        if (unlikely (!initialize_Direct3D (*inherited::configuration_->direct3DConfiguration,
                                            handle_p)))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to initialize_Direct3D(), aborting\n"),
                      inherited::mod_->name ()));
          goto error;
        } // end IF
        ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle && handle_p);
        handle_p->Release (); handle_p = NULL;
        releaseDeviceHandle_ = true;
      } // end ELSE IF

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      break;

error:
      if (inherited::configuration_->direct3DConfiguration->handle)
      {
        inherited::configuration_->direct3DConfiguration->handle->Release (); inherited::configuration_->direct3DConfiguration->handle = NULL;
      } // end IF
      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      this->notify (STREAM_SESSION_MESSAGE_ABORT, true);

      break;
    }
    case STREAM_SESSION_MESSAGE_RESIZE:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      SessionDataType& session_data_r =
        const_cast<SessionDataType&> (inherited::sessionData_->getR ());
      ACE_ASSERT (!session_data_r.formats.empty ());
      struct _AMMediaType media_type_s;
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));

      bool COM_initialized = Common_Tools::initializeCOM ();

      inherited::getMediaType (session_data_r.formats.back (),
                               STREAM_MEDIATYPE_VIDEO,
                               media_type_s);
      inherited::resolution_ =
        Stream_MediaFramework_DirectShow_Tools::toResolution (media_type_s);
      //inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth =
      //  inherited::resolution_.cx;
      //inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight =
      //  inherited::resolution_.cy;

      if (Stream_MediaFramework_Tools::isRGB (media_type_s.subtype,
                                              STREAM_MEDIAFRAMEWORK_DIRECTSHOW))
      {
        if (likely (InlineIsEqualGUID (media_type_s.formattype, FORMAT_VideoInfo)))
        { ACE_ASSERT (media_type_s.cbFormat == sizeof (struct tagVIDEOINFOHEADER));
          struct tagVIDEOINFOHEADER* video_info_header_p =
            reinterpret_cast<struct tagVIDEOINFOHEADER*> (media_type_s.pbFormat);
          inputStride_ =
            ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
        } // end IF
        else
        { ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_VideoInfo2));
          ACE_ASSERT (media_type_s.cbFormat == sizeof (struct tagVIDEOINFOHEADER2));
          struct tagVIDEOINFOHEADER2* video_info_header_p =
            reinterpret_cast<struct tagVIDEOINFOHEADER2*> (media_type_s.pbFormat);
          inputStride_ =
            ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
        } // end ELSE
      } // end IF
      else if (InlineIsEqualGUID (media_type_s.subtype, MEDIASUBTYPE_NV12))
        inputStride_ = inherited::resolution_.cx;
      else if (InlineIsEqualGUID (media_type_s.subtype, MEDIASUBTYPE_YUY2))
        inputStride_ = inherited::resolution_.cx;
      else
      {
        // *TODO*: compute input stride based on input format
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown media type (was: %s), continuing\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_type_s.subtype, STREAM_MEDIAFRAMEWORK_DIRECTSHOW).c_str ())));
        //goto error;
      } // end ELSE

      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);

      inherited::resizing_ = false;

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      bool COM_initialized = Common_Tools::initializeCOM ();

      if (!inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed)
      {
        inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed =
          TRUE;
        toggle ();
      } // end IF

      if (releaseDeviceHandle_)
      { ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
        inherited::configuration_->direct3DConfiguration->handle->Release (); inherited::configuration_->direct3DConfiguration->handle = NULL;
        releaseDeviceHandle_ = false;
      } // end IF

      if (inherited::window_)
      {
        inherited::notify_ = false;

        if (unlikely (!PostMessage (inherited::window_, WM_QUIT, 0, 0)))
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to PostMessage(%@,WM_QUIT): \"%s\", continuing\n"),
                      inherited::mod_->name (),
                      inherited::window_,
                      ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
      } // end IF

      if (inherited::thr_count_)
        inherited::wait ();

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      break;
    }
    default:
      break;
  } // end SWITCH
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::toggle ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::toggle"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);

  HRESULT result;
  BOOL result_2;

  // *IMPORTANT NOTE*: the configuration has to be updated at this stage !

  // update configuration
  if (inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed == TRUE)
  { // --> switch to windowed mode
    ACE_ASSERT (inherited::window_);
    ACE_ASSERT (inherited::configuration_->direct3DConfiguration->focusWindow == inherited::window_);

    // *NOTE*: 0 --> use window format
    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth =
      windowedResolution_.cx;
    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight =
      windowedResolution_.cy;
    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferFormat =
      D3DFMT_UNKNOWN;
    inherited::configuration_->direct3DConfiguration->presentationParameters.FullScreen_RefreshRateInHz =
      0;

    //direct3DConfiguration_->fullScreenDisplayMode.Width = 0;
    //direct3DConfiguration_->fullScreenDisplayMode.Height = 0;
    //direct3DConfiguration_->fullScreenDisplayMode.RefreshRate =
    //  D3DPRESENT_RATE_DEFAULT;
    //direct3DConfiguration_->fullScreenDisplayMode.Format = D3DFMT_UNKNOWN;

    DWORD window_style_i = (WS_OVERLAPPED     |
                            WS_CAPTION        |
                            (WS_CLIPSIBLINGS  |
                             WS_CLIPCHILDREN) |
                            WS_SYSMENU        |
                            WS_VISIBLE        |
                            WS_MINIMIZEBOX    |
                            WS_MAXIMIZEBOX    |
                            WS_THICKFRAME); // --> resizeable
    DWORD window_style_ex_i = (WS_EX_APPWINDOW |
                               WS_EX_WINDOWEDGE);
    SetWindowLong (inherited::configuration_->direct3DConfiguration->focusWindow, GWL_STYLE, window_style_i);
    SetWindowLong (inherited::configuration_->direct3DConfiguration->focusWindow, GWL_EXSTYLE, window_style_ex_i);

    struct tagRECT rc_s = {0, 0, windowedResolution_.cx, windowedResolution_.cy};
    result_2 = AdjustWindowRectEx (&rc_s, window_style_i, FALSE, window_style_ex_i);
    ACE_ASSERT (result_2 == TRUE);

    SetWindowPos (inherited::configuration_->direct3DConfiguration->focusWindow,
                  HWND_NOTOPMOST,
                  0, 0,
                  rc_s.right - rc_s.left,
                  rc_s.bottom - rc_s.top,
                  SWP_SHOWWINDOW | SWP_FRAMECHANGED);
  } // end IF
  else
  { // --> switch to fullscreen mode
    ACE_ASSERT (inherited::configuration_->direct3DConfiguration->focusWindow && (inherited::configuration_->direct3DConfiguration->focusWindow == inherited::window_));

#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
    result = S_OK;
    IDirect3D9Ex* interface_p = Stream_MediaFramework_DirectDraw_Tools::handle ();
#else
    IDirect3D9* interface_p = NULL;
    result =
      inherited::configuration_->direct3DConfiguration->handle->GetDirect3D (&interface_p);
#endif // _WIN32_WINNT_VISTA
    ACE_ASSERT (SUCCEEDED (result) && interface_p);

    struct _D3DDISPLAYMODE display_mode_s;
    ACE_OS::memset (&display_mode_s, 0, sizeof (struct _D3DDISPLAYMODE));
    result = interface_p->GetAdapterDisplayMode (inherited::configuration_->direct3DConfiguration->adapter,
                                                 &display_mode_s);
    ACE_ASSERT (SUCCEEDED (result));
    Common_Image_Resolution_t display_mode_resolution_s = {static_cast<LONG> (display_mode_s.Width),
                                                           static_cast<LONG> (display_mode_s.Height)};
    interface_p->Release (); interface_p = NULL;

    display_mode_s =
      Stream_MediaFramework_DirectDraw_Tools::getDisplayMode (inherited::configuration_->direct3DConfiguration->adapter,
                                                              STREAM_LIB_DIRECTDRAW_3D_DEFAULT_FORMAT,
                                                              display_mode_resolution_s);
    if ((display_mode_s.Format != STREAM_LIB_DIRECTDRAW_3D_DEFAULT_FORMAT) ||
        ((display_mode_s.Width != display_mode_resolution_s.cx) ||
         (display_mode_s.Height != display_mode_resolution_s.cy)))
    {
      // *TODO*: select closest possible format ?
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: adapter (was: %u) does not support fullscreen mode (was: %dx%d), returning\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->direct3DConfiguration->adapter,
                  display_mode_resolution_s.cx, display_mode_resolution_s.cy));
      return;
    } // end IF

    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth =
      display_mode_s.Width;
    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight =
      display_mode_s.Height;
    inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferFormat =
      STREAM_LIB_DIRECTDRAW_3D_DEFAULT_FORMAT;
    inherited::configuration_->direct3DConfiguration->presentationParameters.FullScreen_RefreshRateInHz =
      display_mode_s.RefreshRate;

    inherited::configuration_->direct3DConfiguration->fullScreenDisplayMode.Width =
      display_mode_s.Width;
    inherited::configuration_->direct3DConfiguration->fullScreenDisplayMode.Height =
      display_mode_s.Height;
    inherited::configuration_->direct3DConfiguration->fullScreenDisplayMode.RefreshRate =
      display_mode_s.RefreshRate;
    inherited::configuration_->direct3DConfiguration->fullScreenDisplayMode.Format =
      display_mode_s.Format;

    SetWindowLong (inherited::configuration_->direct3DConfiguration->focusWindow, GWL_STYLE, WS_POPUP);
    SetWindowLong (inherited::configuration_->direct3DConfiguration->focusWindow, GWL_EXSTYLE, WS_EX_TOPMOST);
  } // end ELSE

  result =
    resetDevice (*inherited::configuration_->direct3DConfiguration,
                 inherited::configuration_->direct3DConfiguration->handle,
                 inherited::configuration_->direct3DConfiguration->presentationParameters,
                 destinationRectangle_);
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::resetDevice(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    return;
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
bool
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::initialize (const ConfigurationType& configuration_in,
                                                     Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::initialize"));

  if (inherited::isInitialized_)
  {
    inputStride_ = 0;
    if (unlikely (!SetRectEmpty (&destinationRectangle_)))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to SetRectEmpty(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
    if (unlikely (releaseDeviceHandle_))
    { ACE_ASSERT (inherited::configuration_->direct3DConfiguration);
      ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
      inherited::configuration_->direct3DConfiguration->handle->Release (); inherited::configuration_->direct3DConfiguration->handle = NULL;
      releaseDeviceHandle_ = false;
    } // end IF
    snapShotNextFrame_ = false;
    transformation_ = NULL;
    windowedResolution_ = {0, 0};
  } // end IF

  // *TODO*: remove type inferences
  if (unlikely (!configuration_in.direct3DConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: missing Direct3D configuration, aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF

  if (unlikely (!inherited::initialize (configuration_in,
                                        allocator_in)))
    return false;

  if (inherited::window_)
  { ACE_ASSERT (inherited::window_ == inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow);
  } // end IF
  else
    inherited::window_ = inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow;

  return true;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
bool
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::initialize_Direct3D (struct Stream_MediaFramework_Direct3D_Configuration& configuration_inout,
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
                                                              IDirect3DDevice9Ex*& handle_inout)
#else
                                                              IDirect3DDevice9*& handle_inout)
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::initialize_Direct3D"));

  // sanity check(s)
  ACE_ASSERT (!configuration_inout.handle);

  if (handle_inout)
  {
    handle_inout->AddRef ();
    configuration_inout.handle = handle_inout;

    return true;
  } // end IF

  IDirect3DDeviceManager9* direct3d_manager_p = NULL;
  UINT reset_token = 0;

  if (unlikely (!Stream_MediaFramework_DirectDraw_Tools::getDevice (configuration_inout,
                                                                    direct3d_manager_p,
                                                                    reset_token)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_MediaFramework_DirectDraw_Tools::getDevice(), aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF
  ACE_ASSERT (configuration_inout.handle);
  direct3d_manager_p->Release (); direct3d_manager_p = NULL;

  configuration_inout.handle->AddRef ();
  handle_inout = configuration_inout.handle;

  return true;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
                             MediaType>::checkCooperativeLevel (IDirect3DDevice9Ex* handle_in,
#else
                             MediaType>::checkCooperativeLevel (IDirect3DDevice9* handle_in,
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
                                                                bool& resetDevice_out,
                                                                bool& destroyDevice_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::checkCooperativeLevel"));

  // initialize return value(s)
  resetDevice_out = false;
  destroyDevice_out = false;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow);
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  ACE_ASSERT (handle_in);

  HRESULT result =
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
    handle_in->CheckDeviceState (inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow);
#else
    handle_in->TestCooperativeLevel ();
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  switch (result)
  {
    case D3D_OK:
      break;
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
    case D3DERR_DEVICEHUNG: // try reset first
      resetDevice_out = true;
      break;
    case D3DERR_DEVICEREMOVED:
      destroyDevice_out = true;
      break;
    case D3DERR_OUTOFVIDEOMEMORY:
      resetDevice_out = true;
      break;
    case S_PRESENT_MODE_CHANGED:
      resetDevice_out = true;
      break;
    case S_PRESENT_OCCLUDED:
      break;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
    case D3DERR_DEVICELOST:
      break;
    case D3DERR_DEVICENOTRESET:
      resetDevice_out = true;
      break;
    default:
      break;
  } // end SWITCH
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
HRESULT
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::resetDevice (struct Stream_MediaFramework_Direct3D_Configuration& configuration_inout,
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
                                                      IDirect3DDevice9Ex*& handle_inout,
#else
                                                      IDirect3DDevice9*& handle_inout,
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
                                                      struct _D3DPRESENT_PARAMETERS_& presentationParameters_inout,
                                                      struct tagRECT& destinationRectangle_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::resetDevice"));

  HRESULT result = D3D_OK;
  bool release_device_b = false;

  // step1: reset/initialize device
  if (handle_inout)
  {
    // sanity check(s)
    if (unlikely (!ACE_OS::thr_equal (ACE_OS::thr_self (), configuration_inout.threadId)))
    {
      ACE_DEBUG ((LM_WARNING,
                  ACE_TEXT ("%s: only the device owner thread (was: %d, current: %t) can reset it, continuing\n"),
                  inherited::mod_->name (),
                  configuration_inout.threadId));
      goto continue_;
    } // end IF

    // *NOTE*: may toggle the device between windowed/fullscreen mode
    if (unlikely (!Stream_MediaFramework_DirectDraw_Tools::reset (handle_inout,
                                                                  configuration_inout)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_MediaFramework_DirectDraw_Tools::reset(), aborting\n"),
                  inherited::mod_->name ()));
      return E_FAIL;
    } // end IF
  } // end IF
  else
  {
    if (unlikely (!initialize_Direct3D (configuration_inout,
                                        handle_inout)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::initialize_Direct3D(): \"%s\", aborting\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      return E_FAIL;
    } // end IF
    release_device_b = true;
  } // end IF
  ACE_ASSERT (handle_inout);

  // step3: update destination rectangle
continue_:
  struct tagRECT source_rectangle_s = {
    0,
    0,
    static_cast<LONG> (presentationParameters_inout.BackBufferWidth),
    static_cast<LONG> (presentationParameters_inout.BackBufferHeight)
  };
  updateDestinationRectangle (presentationParameters_inout.hDeviceWindow,
                              source_rectangle_s,
                              destinationRectangle_out);

  return result;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
tagRECT
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::letterbox_rectangle (const struct tagRECT& source_in,
                                                              const struct tagRECT& destination_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::letterbox_rectangle"));

  int source_width = (source_in.right - source_in.left);
  int source_height = (source_in.bottom - source_in.top);
  int destination_width = (destination_in.right - destination_in.left);
  int destination_height = (destination_in.bottom - destination_in.top);

  int letterbox_width, letterbox_height;
  if (MulDiv (source_width,
              destination_height,
              source_height) <= destination_width)
  {
    // column letter boxing ("pillar box")
    letterbox_width = MulDiv (destination_height,
                              source_width,
                              source_height);
    letterbox_height = destination_height;
  } // end IF
  else
  {
    // row letter boxing
    letterbox_width = destination_width;
    letterbox_height = MulDiv (destination_width,
                               source_height,
                               source_width);
  } // end ELSE

  // construct a centered rectangle within the current destination rectangle
  struct tagRECT result;// SetRectEmpty (&result);
  LONG left = destination_in.left + ((destination_width - letterbox_width) / 2);
  LONG top = destination_in.top + ((destination_height - letterbox_height) / 2);
  SetRect (&result, left, top, left + letterbox_width, top + letterbox_height);

  return result;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::updateDestinationRectangle (HWND windowHandle_in,
                                                                     const struct tagRECT& sourceRectangle_in,
                                                                     struct tagRECT& destinationRectangle_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::updateDestinationRectangle"));

  if (windowHandle_in)
  {
    if (::IsRectEmpty (&destinationRectangle_out))
      if (unlikely (!::GetClientRect (windowHandle_in,
                                      &destinationRectangle_out)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to GetClientRect(): \"%s\", continuing\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
  } // end IF
  else
    if (unlikely (!::CopyRect (&destinationRectangle_out,
                               &sourceRectangle_in)))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to CopyRect(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
  destinationRectangle_out = letterbox_rectangle (sourceRectangle_in,
                                                  destinationRectangle_out);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
HRESULT
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::setTransformation (REFGUID subType_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::setTransformation"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);

  HRESULT result = S_OK;
  transformation_ = NULL;

  for (DWORD i = 0;
       i < libacestream_vis_number_of_format_transformations;
       ++i)
  {
    //switch (mediaFramework_)
    //{
    //  case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    //  {
        if (InlineIsEqualGUID (subType_in, libacestream_vis_directshow_format_transformations[i].subType))
          transformation_ = libacestream_vis_directshow_format_transformations[i].transformationCB;
    //    break;
    //  }
    //  case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    //  {
    //    if (InlineIsEqualGUID (subType_in, libacestream_vis_mediafoundation_format_transformations[i].subType))
    //      transformation_ = libacestream_vis_mediafoundation_format_transformations[i].transformationCB;
    //    break;
    //  }
    //  default:
    //  {
    //    ACE_DEBUG ((LM_ERROR,
    //                ACE_TEXT ("%s: invalid/unknown media framework (was: %d), aborting\n"),
    //                inherited::mod_->name (),
    //                mediaFramework_));
    //    return E_FAIL;
    //  }
    //} // end SWITCH
    if (transformation_)
      return S_OK;
  } // end FOR

  ACE_DEBUG ((LM_ERROR,
              ACE_TEXT ("%s: media subtype \"%s\" is currently not supported, aborting\n"),
              inherited::mod_->name (),
              ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (subType_in, inherited::configuration_->mediaFramework).c_str ())));
  switch (inherited::configuration_->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      result = VFW_E_INVALIDMEDIATYPE;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      result = MF_E_INVALIDMEDIATYPE;
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unknown media framework (was: %d), aborting\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->mediaFramework));
      return E_FAIL;
    }
  } // end SWITCH

  return result;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
bool
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::isFormatSupported (REFGUID subType_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::isFormatSupported"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);

  for (int i = 0;
       i < libacestream_vis_number_of_format_transformations;
       ++i)
  {
    switch (inherited::configuration_->mediaFramework)
    {
      case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      {
        if (InlineIsEqualGUID (subType_in, libacestream_vis_directshow_format_transformations[i].subType))
          return true;
        break;
      }
      case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      {
        if (InlineIsEqualGUID (subType_in, libacestream_vis_mediafoundation_format_transformations[i].subType))
          return true;
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown media framework (was: %d), aborting\n"),
                    inherited::mod_->name (),
                    inherited::configuration_->mediaFramework));
        break;
      }
    } // end SWITCH
  } // end FOR

  return false;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
HRESULT
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::getFormat (DWORD index_in,
                                                    struct _GUID& subType_out) const
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::getFormat"));

  // initialize return value(s)
  subType_out = GUID_NULL;

  if (unlikely (index_in >= libacestream_vis_number_of_format_transformations))
  {
    //switch (mediaFramework_)
    //{
      //case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
        return VFW_S_NO_MORE_ITEMS;
    //  case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    //    return MF_E_NO_MORE_TYPES;
    //  default:
    //  {
    //    ACE_DEBUG ((LM_ERROR,
    //                ACE_TEXT ("%s: invalid/unknown media framework (was: %d), aborting\n"),
    //                inherited::mod_->name (),
    //                mediaFramework_));
    //    return E_FAIL;
    //  }
    //} // end SWITCH
  } // end IF

  //switch (mediaFramework_)
  //{
  //  case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
  //  {
      subType_out =
        libacestream_vis_directshow_format_transformations[index_in].subType;
  //    break;
  //  }
  //  case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
  //  {
  //    subType_out =
  //      libacestream_vis_mediafoundation_format_transformations[index_in].subType;
  //    break;
  //  }
  //  default:
  //  {
  //    ACE_DEBUG ((LM_ERROR,
  //                ACE_TEXT ("%s: invalid/unknown media framework (was: %d), aborting\n"),
  //                inherited::mod_->name (),
  //                mediaFramework_));
  //    return E_FAIL;
  //  }
  //} // end SWITCH

  return S_OK;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
int
Stream_Vis_Target_Direct3D_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType,
                             SessionDataType,
                             SessionDataContainerType,
                             MediaType>::svc ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_Target_Direct3D_T::svc"));

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0A00) // _WIN32_WINNT_WIN10
  Common_Error_Tools::setThreadName (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_RENDERER_WINDOW_DEFAULT_MESSAGE_PUMP_THREAD_NAME),
                                     NULL);
#else
  Common_Error_Tools::setThreadName (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_RENDERER_WINDOW_DEFAULT_MESSAGE_PUMP_THREAD_NAME),
                                     0);
#endif // _WIN32_WINNT_WIN10
#endif // ACE_WIN32 || ACE_WIN64
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: spawned thread (id: %t, group id: %d)\n"),
              ACE_TEXT (STREAM_VIS_RENDERER_WINDOW_DEFAULT_MESSAGE_PUMP_THREAD_NAME),
              STREAM_MODULE_TASK_GROUP_ID));

  inherited::window_ =
    inherited::createWindow (libacestream_vis_target_win32_base_window_proc_cb);
  if (unlikely (!inherited::window_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to create window, aborting\n"),
                inherited::mod_->name ()));
    return -1;
  } // end IF

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: window handle: 0x%@\n"),
              inherited::mod_->name (),
              inherited::window_));

  inherited::notify_ = true;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);

  inherited::configuration_->direct3DConfiguration->focusWindow =
    inherited::window_;
  inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow =
    inherited::window_;
  inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed =
    !Common_UI_Tools::isMaximized (inherited::window_);
  struct tagRECT source_rectangle_s = {
    0, 0,
    static_cast<LONG> (inherited::resolution_.cx),
    static_cast<LONG> (inherited::resolution_.cy)
  };
  updateDestinationRectangle ((inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed ? inherited::window_ : NULL),
                              source_rectangle_s,
                              destinationRectangle_);

  ACE_ASSERT (!inherited::configuration_->direct3DConfiguration->handle);
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
  IDirect3DDevice9Ex* handle_p = NULL;
#else
  IDirect3DDevice9* handle_p = NULL;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  if (unlikely (!initialize_Direct3D (*inherited::configuration_->direct3DConfiguration,
                                      handle_p)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to initialize_Direct3D(), aborting\n"),
                inherited::mod_->name ()));
    DestroyWindow (inherited::window_); inherited::window_ = NULL;
    return -1;
  } // end IF
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle && handle_p);
  handle_p->Release (); handle_p = NULL;
  releaseDeviceHandle_ = true;

  struct tagMSG message_s = {0};
  BOOL bRet;
  bool closed_window_b = false;
  bool dispatch_message_b = true;
  while (bRet = GetMessage (&message_s, inherited::window_, 0, 0) != 0)
  {
    if (unlikely (bRet == -1))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to GetMessage(%@): \"%s\", aborting\n"),
                  inherited::mod_->name (),
                  inherited::window_,
                  ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
      break;
    } // end IF

    switch (message_s.message)
    {
      case WM_CLOSE:
      {
        closed_window_b = true;
        break;
      }
      case WM_KEYDOWN:
      {
        char char_c;
        switch (message_s.wParam)
        {
          case VK_ESCAPE:
          {
            if (inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed == FALSE)
            {
              // *TODO*: remove ASAP
              ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, inherited::configuration_->direct3DConfiguration->lock, -1);

              inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed =
                TRUE;
              toggle ();
            } // end IF

            if (unlikely (!PostMessage (inherited::window_, WM_QUIT, 0, 0)))
              ACE_DEBUG ((LM_ERROR,
                          ACE_TEXT ("%s: failed to PostMessage(%@,WM_QUIT): \"%s\", continuing\n"),
                          inherited::mod_->name (),
                          inherited::window_,
                          ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));

            char_c = VK_ESCAPE;

            break;
          }
          default:
          {
            //HKL keyboad_layout_h = GetKeyboardLayout (0);
            //ACE_ASSERT (keyboad_layout_h);

            BYTE keyboard_state_a[256];
            bool bResult = GetKeyboardState (keyboard_state_a);
            ACE_ASSERT (bResult);
            WORD wCharacter = 0;
            int iResult = ToAscii ((UINT)message_s.wParam,
                                   0,
                                   keyboard_state_a,
                                   &wCharacter,
                                   0);
            ACE_ASSERT (iResult >= 0 && iResult <= 2);
            char_c = LOBYTE (wCharacter);

            break;
          }
        } // end SWITCH

        switch (char_c)
        {
          case 'F':
          case 'f':
          {
            // *TODO*: remove ASAP
            ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, inherited::configuration_->direct3DConfiguration->lock, -1);

            inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed =
              (inherited::configuration_->direct3DConfiguration->presentationParameters.Windowed == TRUE ? FALSE : TRUE);
            toggle ();

            if (inherited::configuration_->resize)
            {
              inherited::resizing ();

              Common_Image_Resolution_t resolution_s =
                {static_cast<LONG> (inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth),
                 static_cast<LONG> (inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight)};
              try {
                inherited::configuration_->resize->resize (resolution_s);
              } catch (...) {
                ACE_DEBUG ((LM_ERROR,
                            ACE_TEXT ("%s: failed to resize, continuing\n"),
                            inherited::mod_->name ()));
              }
            } // end IF

            break;
          }
          default:
            break;
        } // end SWITCH

        break;
      }
      case WM_SIZE:
      {
        LONG width = LOWORD (message_s.lParam);
        LONG height = HIWORD (message_s.lParam);

        //if (inherited::configuration_->resize &&
        //    (width != inherited::resolution_.cx || height != inherited::resolution_.cy))
        //{
        //  inherited::resizing ();

        //  Common_Image_Resolution_t resolution_s = {width, height};
        //  try {
        //    inherited::configuration_->resize->resize (resolution_s);
        //  } catch (...) {
        //    ACE_DEBUG ((LM_ERROR,
        //                ACE_TEXT ("%s: failed to resize, continuing\n"),
        //                inherited::mod_->name ()));
        //  }
        //} // end IF

        dispatch_message_b = false;
        break;
      }
      default:
        break;
    } // end SWITCH
    if (unlikely (closed_window_b))
      break;
    if (unlikely (!dispatch_message_b))
    {
      dispatch_message_b = true;
      continue;
    } // end IF

    TranslateMessage (&message_s);
    DispatchMessage (&message_s);
  } // end WHILE
  DestroyWindow (inherited::window_); inherited::window_ = NULL;
  inherited::configuration_->direct3DConfiguration->focusWindow = NULL;
  inherited::configuration_->direct3DConfiguration->presentationParameters.hDeviceWindow = NULL;

  if (unlikely (inherited::notify_))
    inherited::notify (STREAM_SESSION_MESSAGE_ABORT);

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: spawned thread (id: %t, group id: %d) leaving\n"),
              ACE_TEXT (STREAM_VIS_RENDERER_WINDOW_DEFAULT_MESSAGE_PUMP_THREAD_NAME),
              STREAM_MODULE_TASK_GROUP_ID));

  return 0;
}

//////////////////////////////////////////

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
  Stream_Vis_DirectShow_Target_Direct3D_T<ACE_SYNCH_USE,
                                          TimePolicyType,
                                          ConfigurationType,
                                          ControlMessageType,
                                          DataMessageType,
                                          SessionMessageType,
                                          SessionDataType,
                                          SessionDataContainerType,
                                          MediaType>::Stream_Vis_DirectShow_Target_Direct3D_T (ISTREAM_T* stream_in)
 : inherited (stream_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_DirectShow_Target_Direct3D_T::Stream_Vis_DirectShow_Target_Direct3D_T"));

}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_DirectShow_Target_Direct3D_T<ACE_SYNCH_USE,
                                        TimePolicyType,
                                        ConfigurationType,
                                        ControlMessageType,
                                        DataMessageType,
                                        SessionMessageType,
                                        SessionDataType,
                                        SessionDataContainerType,
                                        MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                                       bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_DirectShow_Target_Direct3D_T::handleDataMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  HRESULT result = E_FAIL;
  bool reset_device_b = false;
  bool unlock_rect_b = false;
  const typename DataMessageType::DATA_T& message_data_r =
    message_inout->getR ();
  IMediaSample* media_sample_p = NULL;
  BYTE* data_p = NULL;
  IDirect3DSurface9* d3d_surface_p = NULL, *d3d_surface_2 = NULL;
  BYTE* scanline0_p = NULL;
  LONG stride = 0;
  struct _D3DLOCKED_RECT d3d_locked_rectangle_s;

  // sanity check(s)
  ACE_ASSERT (inherited::handle_);
  ACE_ASSERT (inherited::swapChain_);
  ACE_ASSERT (inherited::transformation_);

  if (message_data_r.sample)
  {
    result = message_data_r.sample->GetPointer (&data_p);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IMediaSample::GetPointer(): \"%s\", returning\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      return;
    } // end IF
    ACE_ASSERT (data_p);
  } // end IF
  else
    data_p = reinterpret_cast<BYTE*> (message_inout->rd_ptr ());

  inherited::checkCooperativeLevel (inherited::handle_,
                                    reset_device_b);
  if (reset_device_b)
  {
    // sanity check(s)
    ACE_ASSERT (inherited::sessionData_);
    const typename SessionDataContainerType::DATA_T& session_data_r =
      inherited::sessionData_->getR ();
    ACE_ASSERT (session_data_r.inputFormat);

    result = inherited::resetDevice (*inherited::direct3DConfiguration_,
                                     inherited::window_,
                                     inherited::presentationParameters_,
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
                                     inherited::fullscreenDisplayMode_,
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
                                     inherited::width_,
                                     inherited::height_,
                                     inherited::inputStride_,
                                     *session_data_r.inputFormat,
                                     inherited::format_,
                                     inherited::handle_,
                                     inherited::swapChain_,
                                     inherited::destinationRectangle_);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::resetDevice(): \"%s\", aborting\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      goto error;
    } // end IF
  } // end IF

  stride = inherited::inputStride_;
  if (inherited::inputStride_ < 0)
  {
    // Bottom-up orientation. Return a pointer to the start of the last row
    // *in memory*, which is the top row of the image
    scanline0_p =
      data_p + std::abs (inherited::inputStride_) * (inherited::height_ - 1);
  } // end IF
  else
  {
    // Top-down orientation. Return a pointer to the start of the buffer
    scanline0_p = data_p;
  } // end ELSE

  result =
    inherited::swapChain_->GetBackBuffer (0,
                                          D3DBACKBUFFER_TYPE_MONO,
                                          &d3d_surface_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSwapChain9::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  result = d3d_surface_p->LockRect (&d3d_locked_rectangle_s,
                                    NULL,
                                    D3DLOCK_NOSYSLOCK);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::LockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = true;

  // *NOTE*: convert the frame (this also copies it to the Direct3D surface)
  try {
    inherited::transformation_ ((BYTE*)d3d_locked_rectangle_s.pBits,
                                d3d_locked_rectangle_s.Pitch,
                                scanline0_p,
                                stride,
                                inherited::width_,
                                inherited::height_);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: caught exception in transformation callback, continuing\n"),
                inherited::mod_->name ()));
    goto error;
  }

  result = d3d_surface_p->UnlockRect ();
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = false;

  result =
    inherited::handle_->GetBackBuffer (0,
                                       0,
                                       D3DBACKBUFFER_TYPE_MONO,
                                       &d3d_surface_2);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  //// color-fill the back buffer ?
  //result = handle_->ColorFill (d3d_surface_2,
  //                             NULL,
  //                             D3DCOLOR_XRGB (0, 0, 0x80));
  //if (FAILED (result))
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::ColorFill(): \"%s\", returning\n"),
  //              inherited::mod_->name (),
  //              ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  //  goto error;
  //} // end IF

  // blit the frame
  result =
    inherited::handle_->StretchRect (d3d_surface_p,
                                     NULL,
                                     d3d_surface_2,
                                     //&destinationRectangle_,
                                     NULL,
                                     D3DTEXF_NONE);
  if (FAILED (result)) // D3DERR_INVALIDCALL: 0x8876086c
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::StretchRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  d3d_surface_p->Release (); d3d_surface_p = NULL;
  d3d_surface_2->Release (); d3d_surface_2 = NULL;

  // present the frame
  result = inherited::handle_->Present (NULL,
                                        NULL,
                                        NULL,
                                        NULL);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::Present(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF

  return;

error:
  if (unlock_rect_b)
  {
    result = d3d_surface_p->UnlockRect ();
    if (FAILED (result))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  } // end IF
  if (d3d_surface_p)
    d3d_surface_p->Release ();
  if (d3d_surface_2)
    d3d_surface_2->Release ();

  this->notify (STREAM_SESSION_MESSAGE_ABORT, false);
}

//////////////////////////////////////////

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Vis_MediaFoundation_Target_Direct3D_T<ACE_SYNCH_USE,
                                             TimePolicyType,
                                             ConfigurationType,
                                             ControlMessageType,
                                             DataMessageType,
                                             SessionMessageType,
                                             SessionDataType,
                                             SessionDataContainerType,
                                             MediaType>::Stream_Vis_MediaFoundation_Target_Direct3D_T (ISTREAM_T* stream_in)
 : inherited (stream_in)
 , interlaceMode_ (MFVideoInterlace_Unknown)
 , pixelAspectRatio_ ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_MediaFoundation_Target_Direct3D_T::Stream_Vis_MediaFoundation_Target_Direct3D_T"));

}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_MediaFoundation_Target_Direct3D_T<ACE_SYNCH_USE,
                                             TimePolicyType,
                                             ConfigurationType,
                                             ControlMessageType,
                                             DataMessageType,
                                             SessionMessageType,
                                             SessionDataType,
                                             SessionDataContainerType,
                                             MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                                            bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_MediaFoundation_Target_Direct3D_T::handleDataMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  HRESULT result = E_FAIL;
  bool reset_device_b = false;
  bool destroy_device_b = false;
  bool unlock_rect_b = false;
  IDirect3DSurface9* d3d_surface_p = NULL, *d3d_surface_2 = NULL;
  struct _D3DLOCKED_RECT d3d_locked_rectangle_s;
  BYTE* scanline0_p = NULL;
  std::string filename_string;
  BYTE* data_p = NULL;
  bool unlock_media_buffer = false;
  const typename DataMessageType::DATA_T& message_data_container_r =
    message_inout->getR ();
  const typename DataMessageType::DATA_T::DATA_T& message_data_r =
    message_data_container_r.getR ();
  IMFMediaBuffer* media_buffer_p = NULL;

  // sanity check(s)
  //ACE_ASSERT (message_inout->length () == inherited::configuration_->format->lSampleSize);
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);
  //if (unlikely (!inherited::direct3DConfiguration_->presentationParameters.Windowed &&
  //              !inherited::direct3DConfiguration_->presentationParameters.hDeviceWindow &&
  //              !inherited::direct3DConfiguration_->focusWindow))
  //  return; // --> nothing to do

  // *TODO*: remove ASAP
  ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::configuration_->direct3DConfiguration->lock);

  if (message_data_r.sample)
  {
    //DWORD count = 0;
    //result = message_data_r.sample->GetBufferCount (&count);
    //ACE_ASSERT (SUCCEEDED (result));
    //ACE_ASSERT (count == 1);
    result = message_data_r.sample->GetBufferByIndex (0, &media_buffer_p);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IMFSample::GetBufferByIndex(): \"%s\", returning\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      return;
    } // end IF
    ACE_ASSERT (media_buffer_p);

    // *NOTE*: lock the video buffer. This method returns a pointer to the first
    //         scan line in the image, and the stride in bytes
    result = media_buffer_p->Lock (&data_p,
                                   NULL,
                                   NULL);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IMFMediaBuffer::Lock(): \"%s\", returning\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      goto error;
    } // end IF
    unlock_media_buffer = true;
  } // end IF
  else
    data_p = reinterpret_cast<BYTE*> (message_inout->rd_ptr ());

//  checkCooperativeLevel (inherited::handle_,
//                         reset_device,
//                         destroy_device);
//  if (reset_device)
//  {
//    // sanity check(s)
//    ACE_ASSERT (inherited::sessionData_);
//    const typename SessionDataContainerType::DATA_T& session_data_r =
//      inherited::sessionData_->getR ();
//    ACE_ASSERT (session_data_r.inputFormat);
//
//    result = resetDevice (*inherited::direct3DConfiguration_,
//                          *session_data_r.inputFormat,
//                          inherited::presentationParameters_,
//#if COMMON_OS_WIN32_TARGET_PLATFORM(0x0600) // _WIN32_WINNT_VISTA
//                          inherited::fullscreenDisplayMode_,
//#endif // COMMON_OS_WIN32_TARGET_PLATFORM(0x0600)
//                          inherited::inputStride_,
//                          inherited::handle_,
//                          //inherited::swapChain_,
//                          inherited::destinationRectangle_);
//    if (FAILED (result))
//    {
//      ACE_DEBUG ((LM_ERROR,
//                  ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::resetDevice(): \"%s\", aborting\n"),
//                  inherited::mod_->name (),
//                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
//      goto error;
//    } // end IF
//  } // end IF
//  else if (destroy_device)
//  { // *TODO*
//    ACE_ASSERT (false);
//    ACE_NOTSUP;
//    ACE_NOTREACHED (return;)
//  } // end ELSE IF

  if (inherited::inputStride_ < 0)
  {
    // Bottom-up orientation. Return a pointer to the start of the last row
    // *in memory*, which is the top row of the image
    scanline0_p =
      data_p + (std::abs (inherited::inputStride_) * (inherited::resolution_.cy - 1));
  } // end IF
  else
  {
    // Top-down orientation. Return a pointer to the start of the buffer
    scanline0_p = data_p;
  } // end ELSE

  // convert the frame to the display format by applying the appropriate
  // transformation (also copies it to a Direct3D surface)
  // sanity check(s)
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
  ACE_ASSERT (inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferCount >= 2);
  //ACE_ASSERT (swapChain_);
  //result = swapChain_->GetBackBuffer (0,
  //                                    D3DBACKBUFFER_TYPE_MONO,
  //                                    &d3d_surface_p);
  result =
    inherited::configuration_->direct3DConfiguration->handle->GetBackBuffer (0,                       // swap chain
                                                                             1,                       // back buffer
                                                                             D3DBACKBUFFER_TYPE_MONO, // type
                                                                             &d3d_surface_p);         // return value: handle
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                //ACE_TEXT ("%s: failed to IDirect3DSwapChain9::GetBackBuffer(): \"%s\", returning\n"),
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  ACE_ASSERT (d3d_surface_p);

  ACE_OS::memset (&d3d_locked_rectangle_s, 0, sizeof (struct _D3DLOCKED_RECT));
  result = d3d_surface_p->LockRect (&d3d_locked_rectangle_s,
                                    NULL,
                                    D3DLOCK_NOSYSLOCK);
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::LockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = true;

  // sanity check(s)
  ACE_ASSERT (inherited::transformation_);
  ACE_ASSERT (std::abs (d3d_locked_rectangle_s.Pitch) >= std::abs (inherited::inputStride_));
  try {
    inherited::transformation_ ((BYTE*)d3d_locked_rectangle_s.pBits,
                                d3d_locked_rectangle_s.Pitch,
                                scanline0_p,
                                inherited::inputStride_,
                                inherited::resolution_.cx,
                                inherited::resolution_.cy);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: caught exception in transformation callback, continuing\n"),
                inherited::mod_->name ()));
    goto error;
  }

  result = d3d_surface_p->UnlockRect ();
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  unlock_rect_b = false;

  if (unlock_media_buffer)
  {
    result = media_buffer_p->Unlock ();
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IMFMediaBuffer::Unlock(): \"%s\", returning\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
      goto error;
    } // end IF
    unlock_media_buffer = false;
    media_buffer_p->Release (); media_buffer_p = NULL;
  } // end IF

  // save the frame ?
  if (likely (!inherited::snapShotNextFrame_))
    goto continue_;
  filename_string =
    Common_File_Tools::directory (inherited::configuration_->fileIdentifier.identifier);
  filename_string += ACE_DIRECTORY_SEPARATOR_STR_A;
  filename_string +=
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_DEFAULT_SCREENSHOT_FILENAME_PREFIX_STRING);
  filename_string +=
    Stream_MediaFramework_DirectDraw_Tools::toFilenameExtension (STREAM_VIS_RENDERER_VIDEO_DIRECTDRAW_3D_SCREENSHOT_DEFAULT_FORMAT);
#if defined (DIRECTXSDK_SUPPORT)
  if (unlikely (!Common_Image_Tools::save (filename_string,
                                           STREAM_VIS_RENDERER_VIDEO_DIRECTDRAW_3D_SCREENSHOT_DEFAULT_FORMAT,
                                           d3d_surface_p)))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Common_Image_Tools::save(), continuing\n"),
                inherited::mod_->name ()));
  else
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: saved screenshot \"%s\"...\n"),
                inherited::mod_->name (),
                ACE_TEXT (filename_string.c_str ())));
#endif // DIRECTXSDK_SUPPORT
  inherited::snapShotNextFrame_ = false;

continue_:
  // stretch the frame to the output window dimensions
  result =
    inherited::configuration_->direct3DConfiguration->handle->GetBackBuffer (0,                       // swap chain
                                                                             0,                       // back buffer
                                                                             D3DBACKBUFFER_TYPE_MONO, // type
                                                                             &d3d_surface_2);         // return value: handle
  if (unlikely (FAILED (result)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::GetBackBuffer(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  ACE_ASSERT (d3d_surface_2);
  //// color-fill the back buffer ?
  //result = handle_->ColorFill (d3d_surface_2,
  //                                         NULL,
  //                                         D3DCOLOR_XRGB (0, 0, 0x80));
  //if (unlikely (FAILED (result)))
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::ColorFill(): \"%s\", returning\n"),
  //              inherited::mod_->name (),
  //              ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
  //  goto error;
  //} // end IF

  result =
    inherited::configuration_->direct3DConfiguration->handle->StretchRect (d3d_surface_p,
                                                                           NULL,
                                                                           d3d_surface_2,
                                                                           //&destinationRectangle_,
                                                                           NULL, // use window/fullscreen mode dimensions
                                                                           D3DTEXF_NONE);
  if (unlikely (FAILED (result))) // D3DERR_INVALIDCALL: 0x8876086c
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::StretchRect(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    goto error;
  } // end IF
  d3d_surface_p->Release (); d3d_surface_p = NULL;
  d3d_surface_2->Release (); d3d_surface_2 = NULL;

  // present the frame
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
  result =
    inherited::configuration_->direct3DConfiguration->handle->PresentEx (NULL, // pSourceRect
                                                                         NULL, // pDestRect
                                                                         NULL, // hDestWindowOverride
                                                                         NULL, // pDirtyRegion
                                                                         0);   // dwFlags
#else
  result =
    inherited::configuration_->direct3DConfiguration->handle->Present (NULL,  // pSourceRect
                                                                       NULL,  // pDestRect
                                                                       NULL,  // hDestWindowOverride
                                                                       NULL); // pDirtyRegion
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
  if (FAILED (result))
  {
#if COMMON_OS_WIN32_TARGET_PLATFORM(0x0600) // _WIN32_WINNT_VISTA
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9Ex::PresentEx(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
#else
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IDirect3DDevice9::Present(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
#endif // COMMON_OS_WIN32_TARGET_PLATFORM(0x0600)
    goto error;
  } // end IF

  return;

error:
  if (unlock_rect_b)
  { ACE_ASSERT (d3d_surface_p);
    result = d3d_surface_p->UnlockRect ();
    if (FAILED (result))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IDirect3DSurface9::UnlockRect(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  } // end IF
  if (d3d_surface_p)
    d3d_surface_p->Release ();
  if (d3d_surface_2)
    d3d_surface_2->Release ();

  if (unlock_media_buffer)
  {
    result = media_buffer_p->Unlock ();
    if (FAILED (result))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to IMFMediaBuffer::Unlock(): \"%s\", continuing\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
  } // end IF
  if (media_buffer_p)
    media_buffer_p->Release ();

  this->notify (STREAM_SESSION_MESSAGE_ABORT, true);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Vis_MediaFoundation_Target_Direct3D_T<ACE_SYNCH_USE,
                                             TimePolicyType,
                                             ConfigurationType,
                                             ControlMessageType,
                                             DataMessageType,
                                             SessionMessageType,
                                             SessionDataType,
                                             SessionDataContainerType,
                                             MediaType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                               bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_MediaFoundation_Target_Direct3D_T::handleSessionMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_ && inherited::configuration_->direct3DConfiguration);

  HRESULT result_2;

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      SessionDataType& session_data_r =
        const_cast<SessionDataType&> (inherited::sessionData_->getR ());

      IMFTopology* topology_p = NULL;
      IMFMediaType* media_type_p = NULL;
      enum MFSESSION_GETFULLTOPOLOGY_FLAGS flags =
        MFSESSION_GETFULLTOPOLOGY_CURRENT;
      TOPOID node_id = 0;
      bool COM_initialized = Common_Tools::initializeCOM ();
      MediaType media_type_s;
      UINT32 width_i = 0, height_i = 0;
      HRESULT result;

      // sanity check(s)
      ACE_ASSERT (session_data_r.session);
      // *NOTE*: IMFMediaSession::SetTopology() is asynchronous; subsequent calls
      //         to retrieve the topology handle may fail (MF_E_INVALIDREQUEST)
      //         --> (try to) wait for the next MESessionTopologySet event
      // *NOTE*: this procedure doesn't always work as expected (GetFullTopology()
      //         still fails with MF_E_INVALIDREQUEST)
      do
      {
        result_2 = session_data_r.session->GetFullTopology (flags,
                                                            0,
                                                            &topology_p);
      } while (result_2 == MF_E_INVALIDREQUEST);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to IMFMediaSession::GetFullTopology(): \"%s\", aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, false, false).c_str ())));
        goto error;
      } // end IF
      ACE_ASSERT (topology_p);

      if (!Stream_MediaFramework_MediaFoundation_Tools::getOutputFormat (topology_p,
                                                                         node_id,
                                                                         media_type_p))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MediaFramework_MediaFoundation_Tools::getOutputFormat(), aborting\n"),
                    inherited::mod_->name ()));
        goto error;
      } // end IF
      ACE_ASSERT (media_type_p);
      ACE_OS::memset (&media_type_s, 0, sizeof (MediaType));
      inherited::getMediaType (media_type_p,
                               STREAM_MEDIATYPE_VIDEO,
                               media_type_s);
      session_data_r.formats.push_back (media_type_s);
      struct _AMMediaType media_type_2;
      ACE_OS::memset (&media_type_2, 0, sizeof (struct _AMMediaType));
      inherited::getMediaType (media_type_s,
                               STREAM_MEDIATYPE_VIDEO,
                               media_type_2);

      // sanity check(s)
      result =
        MFGetAttributeSize (media_type_p,
                            MF_MT_FRAME_SIZE,
                            &width_i, &height_i);
      ACE_ASSERT (SUCCEEDED (result));
      inherited::resolution_.cx = static_cast<LONG> (width_i);
      inherited::resolution_.cy = static_cast<LONG> (height_i);
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferWidth =
        width_i;
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferHeight =
        height_i;
      media_type_p->Release (); media_type_p = NULL;

      inherited::inputStride_ = 0;
      if (unlikely (!SetRectEmpty (&(inherited::destinationRectangle_))))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to SetRectEmpty(): \"%s\", continuing\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));

      result = inherited::setTransformation (media_type_2.subtype);
      if (unlikely (FAILED (result)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_Vis_Target_Direct3D_T::setTransformation(%s): \"%s\", aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_type_2.subtype, STREAM_MEDIAFRAMEWORK_DIRECTSHOW).c_str ()),
                    ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
        goto error;
      } // end IF
      // *NOTE*: always set this to a 32bit format, otherwise Stream_MediaFramework_DirectDraw_Tools::getDevice() fails;
      //         input data will be transformed to the 32bit format (see setTransformation above)
      inherited::configuration_->direct3DConfiguration->presentationParameters.BackBufferFormat =
        D3DFMT_X8R8G8B8;
      //Stream_MediaFramework_DirectDraw_Tools::toFormat (media_type_2.subtype,
      //                                                  STREAM_MEDIAFRAMEWORK_DIRECTSHOW);

      if (likely (InlineIsEqualGUID (media_type_2.formattype, FORMAT_VideoInfo)))
      { ACE_ASSERT (media_type_2.cbFormat == sizeof (struct tagVIDEOINFOHEADER));
        struct tagVIDEOINFOHEADER* video_info_header_p =
          reinterpret_cast<struct tagVIDEOINFOHEADER*> (media_type_2.pbFormat);
        inherited::inputStride_ =
          ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
      } // end IF
      else
      { ACE_ASSERT (InlineIsEqualGUID (media_type_2.formattype, FORMAT_VideoInfo2));
        ACE_ASSERT (media_type_2.cbFormat == sizeof (struct tagVIDEOINFOHEADER2));
        struct tagVIDEOINFOHEADER2* video_info_header_p =
          reinterpret_cast<struct tagVIDEOINFOHEADER2*> (media_type_2.pbFormat);
        inherited::inputStride_ =
          ((((video_info_header_p->bmiHeader.biWidth * video_info_header_p->bmiHeader.biBitCount) + 31) & ~31) >> 3);
      } // end ELSE

      Stream_MediaFramework_DirectShow_Tools::free (media_type_2);

      topology_p->Release (); topology_p = NULL;

      // start message pump ?
      if (!inherited::window_)
      { // need a window/message pump
        inherited::threadCount_ = 1;
        inherited::start (NULL);
        inherited::threadCount_ = 0;

        while (inherited::thr_count_ && !inherited::window_); // *TODO*: never do this
      } // end IF
      else
      { ACE_ASSERT (false); // *TODO*
      } // end ELSE

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      break;

error:
      Stream_MediaFramework_DirectShow_Tools::free (media_type_2);

      if (topology_p)
      {
        topology_p->Release (); topology_p = NULL;
      } // end IF

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      this->notify (STREAM_SESSION_MESSAGE_ABORT, true);

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
      bool COM_initialized = Common_Tools::initializeCOM ();

      if (inherited::releaseDeviceHandle_)
      { ACE_ASSERT (inherited::configuration_->direct3DConfiguration->handle);
        inherited::configuration_->direct3DConfiguration->handle->Release (); inherited::configuration_->direct3DConfiguration->handle = NULL;
        inherited::releaseDeviceHandle_ = false;
      } // end IF

      if (inherited::window_)
      {
        inherited::notify_ = false;
        if (unlikely (!PostMessage (inherited::window_, WM_QUIT, 0, 0)))
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to PostMessage(%@): \"%s\", continuing\n"),
                      inherited::mod_->name (),
                      inherited::window_,
                      ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
      } // end IF

      if (inherited::thr_count_)
        inherited::wait ();

      if (COM_initialized)
        Common_Tools::finalizeCOM ();

      break;
    }
    default:
      break;
  } // end SWITCH
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
HRESULT
Stream_Vis_MediaFoundation_Target_Direct3D_T<ACE_SYNCH_USE,
                                             TimePolicyType,
                                             ConfigurationType,
                                             ControlMessageType,
                                             DataMessageType,
                                             SessionMessageType,
                                             SessionDataType,
                                             SessionDataContainerType,
                                             MediaType>::get_default_stride (IMFMediaType* mediaType_in,
                                                                             LONG& stride_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_MediaFoundation_Target_Direct3D_T::get_default_stride"));

  // sanity check(s)
  ACE_ASSERT (mediaType_in);

  // initialize return value(s)
  stride_out = 0;

  HRESULT result = mediaType_in->GetUINT32 (MF_MT_DEFAULT_STRIDE,
                                            (UINT32*)&stride_out);
  if (SUCCEEDED (result))
    return result;

  struct _GUID sub_type = GUID_NULL;
  result = mediaType_in->GetGUID (MF_MT_SUBTYPE, &sub_type);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IMFMediaType::GetGUID(MF_MT_SUBTYPE): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    return result;
  } // end IF

  UINT32 width = 0;
  UINT32 height = 0;
  result = MFGetAttributeSize (mediaType_in,
                               MF_MT_FRAME_SIZE,
                               &width, &height);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to MFGetAttributeSize(MF_MT_FRAME_SIZE): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    return result;
  } // end IF

  result = MFGetStrideForBitmapInfoHeader (sub_type.Data1,
                                           width,
                                           &stride_out);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to MFGetStrideForBitmapInfoHeader(): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    return result;
  } // end IF

  result = mediaType_in->SetUINT32 (MF_MT_DEFAULT_STRIDE,
                                    (UINT32)stride_out);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to IMFMediaType::SetUINT32(MF_MT_DEFAULT_STRIDE): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (Common_Error_Tools::errorToString (result, false, false).c_str ())));
    return result;
  } // end IF

  return S_OK;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename MediaType>
tagRECT
Stream_Vis_MediaFoundation_Target_Direct3D_T<ACE_SYNCH_USE,
                                             TimePolicyType,
                                             ConfigurationType,
                                             ControlMessageType,
                                             DataMessageType,
                                             SessionMessageType,
                                             SessionDataType,
                                             SessionDataContainerType,
                                             MediaType>::normalize_aspect_ratio (const struct tagRECT& rectangle_in,
                                                                                 const struct _MFRatio& pixelAspectRatio_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Vis_MediaFoundation_Target_Direct3D_T::normalize_aspect_ratio"));

  // start with a rectangle the same size as the input, but offset to the origin
  // (0,0)
  struct tagRECT result =
    { 0, 0,
      rectangle_in.right - rectangle_in.left, rectangle_in.bottom - rectangle_in.top };

  if ((pixelAspectRatio_in.Numerator != 1)  ||
      (pixelAspectRatio_in.Denominator != 1))
  {
    // adjust the PAR
    if (pixelAspectRatio_in.Numerator > pixelAspectRatio_in.Denominator)
    {
      // input has "wide" pixels --> stretch the width
      result.right = MulDiv (result.right,
                             pixelAspectRatio_in.Numerator,
                             pixelAspectRatio_in.Denominator);
    } // end IF
    else if (pixelAspectRatio_in.Numerator < pixelAspectRatio_in.Denominator)
    {
      // input has "tall" pixels --> stretch the height
      result.bottom = MulDiv (result.bottom,
                              pixelAspectRatio_in.Denominator,
                              pixelAspectRatio_in.Numerator);
    } // end ELSE IF
    // else: PAR is 1:1 --> nothing to do
  } // end IF

  return result;
}
