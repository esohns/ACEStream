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
#include "stdafx.h"

#include "test_i_avsave_gtk_callbacks.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "functiondiscoverykeys_devpkey.h"
#include "strmif.h"
#include "dvdmedia.h"
#include "mferror.h"
#undef GetObject
#include "mfidl.h"
#include "mfreadwrite.h"
// *NOTE*: uuids.h doesn't have double include protection
#if defined (UUIDS_H)
#else
#define UUIDS_H
#include "uuids.h"
#endif // UUIDS_H
#include "wmcodecdsp.h"
#else
#include "linux/videodev2.h"
#include "libv4l2.h"

#include "ace/Dirent_Selector.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "gdk/gdkkeysyms.h"

#include <limits>
#include <map>
#include <set>
#include <sstream>

#include "ace/Guard_T.h"
#include "ace/Log_Msg.h"
#include "ace/OS.h"
#include "ace/Synch_Traits.h"

#include "common_iget.h"
#include "common_os_tools.h"
#include "common_string_tools.h"

#include "common_timer_manager.h"

#include "common_ui_ifullscreen.h"
#include "common_ui_tools.h"

#include "common_ui_gtk_common.h"
#include "common_ui_gtk_defines.h"
#include "common_ui_gtk_tools.h"

#include "stream_macros.h"

#include "stream_dec_tools.h"

#include "stream_dev_defines.h"
#include "stream_dev_tools.h"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_dev_mediafoundation_tools.h"
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_lib_mediafoundation_tools.h"
#include "stream_lib_tools.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_vis_common.h"
#include "stream_vis_defines.h"
#include "stream_vis_tools.h"

#include "test_i_avsave_common.h"
#include "test_i_avsave_defines.h"
#include "test_i_avsave_stream.h"

// global variables
bool un_toggling_stream = false;

int
dirent_selector (const dirent* dirEntry_in)
{
  // *IMPORTANT NOTE*: select all files

  // sanity check --> ignore dot/double-dot
  if (ACE_OS::strncmp (dirEntry_in->d_name,
                       ACE_TEXT_ALWAYS_CHAR ("video"),
                       ACE_OS::strlen (ACE_TEXT_ALWAYS_CHAR ("video"))) != 0)
  {
//     ACE_DEBUG ((LM_DEBUG,
//                 ACE_TEXT ("ignoring \"%s\"...\n"),
//                 ACE_TEXT (dirEntry_in->d_name)));
    return 0;
  } // end IF

  return 1;
}
int
dirent_comparator (const dirent** d1,
                   const dirent** d2)
{
  return ACE_OS::strcmp ((*d1)->d_name,
                         (*d2)->d_name);
}

bool
#if defined (ACE_WIN32) || defined (ACE_WIN64)
load_video_capture_devices (enum Stream_MediaFramework_Type mediaFrameWork_in,
                            GtkListStore* listStore_in)
#else
load_video_capture_devices (GtkListStore* listStore_in)
#endif // ACE_WIN32 || ACE_WIN64
{
  STREAM_TRACE (ACE_TEXT ("::load_video_capture_devices"));

  bool result = false;

  // initialize result
  gtk_list_store_clear (listStore_in);

  std::vector<std::pair<std::string, std::string> > listbox_entries_a;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  HRESULT result_2 = E_FAIL;
  std::string friendly_name_string;

  switch (mediaFrameWork_in)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      ICreateDevEnum* enumerator_p = NULL;
      IEnumMoniker* enum_moniker_p = NULL;
      IMoniker* moniker_p = NULL;
      IPropertyBag* properties_p = NULL;
      struct tagVARIANT variant_s;

      result_2 =
        CoCreateInstance (CLSID_SystemDeviceEnum, NULL,
                          CLSCTX_INPROC_SERVER, IID_PPV_ARGS (&enumerator_p));
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to CoCreateInstance(CLSID_SystemDeviceEnum): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, false).c_str ())));
        return false;
      } // end IF
      ACE_ASSERT (enumerator_p);

      result_2 =
        enumerator_p->CreateClassEnumerator (CLSID_VideoInputDeviceCategory,
                                             &enum_moniker_p,
                                             0);
      if (result_2 != S_OK)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to ICreateDevEnum::CreateClassEnumerator(CLSID_VideoInputDeviceCategory): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, false).c_str ())));
        //result_2 = VFW_E_NOT_FOUND;  // The category is empty. Treat as an error.
        goto error;
      } // end IF
      ACE_ASSERT (enum_moniker_p);
      enumerator_p->Release (); enumerator_p = NULL;

      VariantInit (&variant_s);
      while (enum_moniker_p->Next (1, &moniker_p, NULL) == S_OK)
      { ACE_ASSERT (moniker_p);
        properties_p = NULL;
        result_2 = moniker_p->BindToStorage (NULL, // *TODO*: CreateBindCtx() here ?
                                             NULL,
                                             IID_PPV_ARGS (&properties_p));
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMoniker::BindToStorage(): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true).c_str ())));
          goto error;
        } // end IF
        ACE_ASSERT (properties_p);

        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_NAME_STRING_L,
                              &variant_s,
                              0);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", aborting\n"),
                      ACE_TEXT (STREAM_LIB_DIRECTSHOW_PROPERTIES_NAME_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true).c_str ())));
          goto error;
        } // end IF
        ACE_Wide_To_Ascii converter (variant_s.bstrVal);
        result_2 = VariantClear (&variant_s);
        ACE_ASSERT (SUCCEEDED (result_2));
        friendly_name_string = converter.char_rep ();

        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_PATH_STRING_L,
                              &variant_s,
                              0);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", aborting\n"),
                      ACE_TEXT (STREAM_LIB_DIRECTSHOW_PROPERTIES_PATH_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true).c_str ())));
          goto error;
        } // end IF
        properties_p->Release (); properties_p = NULL;
        ACE_Wide_To_Ascii converter_2 (variant_s.bstrVal);
        result_2 = VariantClear (&variant_s);
        ACE_ASSERT (SUCCEEDED (result_2));

        listbox_entries_a.push_back (std::make_pair (friendly_name_string,
                                                     converter_2.char_rep ()));

        moniker_p->Release (); moniker_p = NULL;
      } // end WHILE
      enum_moniker_p->Release (); enum_moniker_p = NULL;

error:
      if (properties_p)
        properties_p->Release ();
      if (moniker_p)
        moniker_p->Release ();
      if (enum_moniker_p)
        enum_moniker_p->Release ();
      if (enumerator_p)
        enumerator_p->Release ();

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      IMFActivate** devices_pp = NULL;
      UINT32 count = 0;
      IMFAttributes* attributes_p = NULL;
      UINT32 length = 0;
      WCHAR buffer_a[BUFSIZ];

      result_2 = MFCreateAttributes (&attributes_p, 1);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFCreateAttributes(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        goto error_2;
      } // end IF

#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
      result_2 =
        attributes_p->SetGUID (MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
                               MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to IMFAttributes::SetGUID(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        goto error_2;
      } // end IF

      result_2 = MFEnumDeviceSources (attributes_p,
                                      &devices_pp,
                                      &count);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFEnumDeviceSources(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        goto error_2;
      } // end IF
#else
      ACE_ASSERT (false); // *TODO*
      ACE_NOTSUP_RETURN (false);
      ACE_NOTREACHED (return false;)
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0601)
      attributes_p->Release (); attributes_p = NULL;
      ACE_ASSERT (devices_pp);

      for (UINT32 index = 0; index < count; index++)
      {
        ACE_OS::memset (buffer_a, 0, sizeof (WCHAR[BUFSIZ]));
        length = 0;
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
        result_2 =
          devices_pp[index]->GetString (MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME,
                                        buffer_a, sizeof (WCHAR[BUFSIZ]),
                                        &length);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMFActivate::GetString(MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
          goto error_2;
        } // end IF
        friendly_name_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (buffer_a));

        ACE_OS::memset (buffer_a, 0, sizeof (WCHAR[BUFSIZ]));
        length = 0;
        result_2 =
          devices_pp[index]->GetString (MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK,
                                        buffer_a, sizeof (WCHAR[BUFSIZ]),
                                        &length);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMFActivate::GetString(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
          goto error_2;
        } // end IF
        listbox_entries_a.push_back (std::make_pair (friendly_name_string,
                                                     ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (buffer_a))));
#else
        ACE_ASSERT (false); // *TODO*
        ACE_NOTSUP_RETURN (false);
        ACE_NOTREACHED (return false;)
#endif // _WIN32_WINNT_WIN7
      } // end FOR

error_2:
      if (attributes_p)
        attributes_p->Release ();
      if (devices_pp)
      {
        for (UINT32 i = 0; i < count; i++)
          devices_pp[i]->Release ();
        CoTaskMemFree (devices_pp);
      } // end IF

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), aborting\n"),
                  mediaFrameWork_in));
      return false;
    }
  } // end SWITCH

  result = true;
#else
  std::string directory (ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_DEVICE_DIRECTORY));
  ACE_Dirent_Selector entries;
  int result_2 = entries.open (ACE_TEXT (directory.c_str ()),
                               &dirent_selector,
                               &dirent_comparator);
  if (result_2 == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Dirent_Selector::open(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (directory.c_str ())));
    return false;
  } // end IF
  if (entries.length () == 0)
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("no video capture devices found, continuing\n")));

  struct v4l2_capability device_capabilities;
  std::string device_filename;
  ACE_DIRENT* dirent_p = NULL;
  int file_descriptor = -1;
  int open_mode = O_RDONLY;
  for (unsigned int i = 0;
       i < static_cast<unsigned int> (entries.length ());
       ++i)
  {
    dirent_p = entries[i];
    ACE_ASSERT (dirent_p);

    device_filename = directory +
                      ACE_DIRECTORY_SEPARATOR_STR_A +
                      dirent_p->d_name;
    ACE_ASSERT (Common_File_Tools::isValidFilename (device_filename));
//    ACE_ASSERT (Common_File_Tools::isReadable (device_filename));

    file_descriptor = -1;
    file_descriptor = v4l2_open (device_filename.c_str (),
                                 open_mode);
    if (file_descriptor == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to v4l2_open(\"%s\",%u): \"%m\", aborting\n"),
                  ACE_TEXT (device_filename.c_str ()), open_mode));
      goto clean;
    } // end IF

    ACE_OS::memset (&device_capabilities, 0, sizeof (struct v4l2_capability));
    result_2 = v4l2_ioctl (file_descriptor,
                           VIDIOC_QUERYCAP,
                           &device_capabilities);
    if (result_2 == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to v4l2_ioctl(%d,%u): \"%m\", continuing\n"),
                  file_descriptor, ACE_TEXT ("VIDIOC_QUERYCAP")));
      goto close;
    } // end IF

    if (device_capabilities.device_caps & V4L2_CAP_VIDEO_CAPTURE)
      listbox_entries_a.push_back (std::make_pair (reinterpret_cast<char*> (device_capabilities.card),
                                                   device_filename));

close:
    result_2 = v4l2_close (file_descriptor);
    if (result_2 == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to v4l2_close(%d): \"%m\", aborting\n"),
                  file_descriptor));
      goto clean;
    } // end IF
  } // end FOR
  result = true;

clean:
  result_2 = entries.close ();
  if (result_2 == -1)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Dirent_Selector::close(\"%s\"): \"%m\", continuing\n"),
                ACE_TEXT (directory.c_str ())));
#endif // ACE_WIN32 || ACE_WIN64

  GtkTreeIter iterator;
  for (std::vector<std::pair<std::string, std::string> >::const_iterator iterator_2 = listbox_entries_a.begin ();
       iterator_2 != listbox_entries_a.end ();
       ++iterator_2)
  {
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, ACE_TEXT ((*iterator_2).first.c_str ()),
                        1, ACE_TEXT ((*iterator_2).second.c_str ()),
                        -1);
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("found video capture device \"%s\" at \"%s\"...\n"),
                ACE_TEXT ((*iterator_2).first.c_str ()),
                ACE_TEXT ((*iterator_2).second.c_str ())));
  } // end FOR

  return result;
}

#if defined (ACE_WIN32) || defined (ACE_WIN64)
struct less_guid
{
  bool operator () (const struct _GUID& lhs_in,
                    const struct _GUID& rhs_in) const
  {
    //ACE_ASSERT (lhs_in.Data2 == rhs_in.Data2);
    //ACE_ASSERT (lhs_in.Data3 == rhs_in.Data3);
    //ACE_ASSERT (*(long long*)lhs_in.Data4 == *(long long*)rhs_in.Data4);
    return (lhs_in.Data1 < rhs_in.Data1);
  }
};
bool
load_formats (IAMStreamConfig* IAMStreamConfig_in,
              GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_formats"));

  // sanity check(s)
  ACE_ASSERT (IAMStreamConfig_in);
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = E_FAIL;
  int count = 0, size = 0;
  std::set<struct _GUID, less_guid> GUIDs;
  std::string media_subtype_string;
  std::string GUID_stdstring;
  result = IAMStreamConfig_in->GetNumberOfCapabilities (&count, &size);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IAMStreamConfig::GetNumberOfCapabilities(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  struct _AMMediaType* media_type_p = NULL;
  struct _VIDEO_STREAM_CONFIG_CAPS capabilities_s;
  struct tagVIDEOINFOHEADER* video_info_header_p = NULL;
  struct tagVIDEOINFOHEADER2* video_info_header2_p = NULL;
  for (int i = 0; i < count; ++i)
  {
    media_type_p = NULL;
    result = IAMStreamConfig_in->GetStreamCaps (i,
                                                &media_type_p,
                                                (BYTE*)&capabilities_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IAMStreamConfig::GetStreamCaps(%d): \"%s\", aborting\n"),
                  i,
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
      return false;
    } // end IF
    ACE_ASSERT (media_type_p);
    if (!InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo) &&
        !InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo2))
    {
      Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
      continue;
    } // end IF

    // *NOTE*: FORMAT_VideoInfo2 types do not work with the Video Renderer
    //         directly --> insert the Overlay Mixer
    GUIDs.insert (media_type_p->subtype);

    Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p, true);
  } // end FOR

  GtkTreeIter iterator;
  for (std::set<struct _GUID, less_guid>::const_iterator iterator_2 = GUIDs.begin ();
       iterator_2 != GUIDs.end ();
       ++iterator_2)
  {
    gtk_list_store_append (listStore_in, &iterator);
    media_subtype_string =
      Stream_MediaFramework_Tools::mediaSubTypeToString (*iterator_2,
                                                         STREAM_MEDIAFRAMEWORK_DIRECTSHOW);
    gtk_list_store_set (listStore_in, &iterator,
                        0, media_subtype_string.c_str (),
                        1, Common_OS_Tools::GUIDToString (*iterator_2).c_str (),
                        -1);
  } // end FOR

  return true;
}

bool
//load_formats (IMFSourceReader* IMFSourceReader_in,
load_formats (IMFMediaSource* IMFMediaSource_in,
              GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_formats"));

  // sanity check(s)
  //ACE_ASSERT (IMFSourceReader_in);
  ACE_ASSERT (IMFMediaSource_in);
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = S_OK;
  std::set<struct _GUID, less_guid> GUIDs;
  std::string media_subtype_string;
  std::string GUID_stdstring;
  IMFPresentationDescriptor* presentation_descriptor_p = NULL;
  result =
    IMFMediaSource_in->CreatePresentationDescriptor (&presentation_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFMediaSource::CreatePresentationDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  IMFStreamDescriptor* stream_descriptor_p = NULL;
  BOOL is_selected = FALSE;
  result =
    presentation_descriptor_p->GetStreamDescriptorByIndex (0,
                                                           &is_selected,
                                                           &stream_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFPresentationDescriptor::GetStreamDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

    // clean up
    presentation_descriptor_p->Release ();

    return false;
  } // end IF
  ACE_ASSERT (is_selected);
  presentation_descriptor_p->Release ();
  presentation_descriptor_p = NULL;
  IMFMediaTypeHandler* media_type_handler_p = NULL;
  result = stream_descriptor_p->GetMediaTypeHandler (&media_type_handler_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFStreamDescriptor::GetMediaTypeHandler(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

    // clean up
    stream_descriptor_p->Release ();

    return false;
  } // end IF
  stream_descriptor_p->Release ();
  stream_descriptor_p = NULL;

  DWORD count = 0;
  IMFMediaType* media_type_p = NULL;
  struct _GUID GUID_s = GUID_NULL;
  while (result == S_OK)
  {
    media_type_p = NULL;
    result =
      //IMFSourceReader_in->GetNativeMediaType (MF_SOURCE_READER_FIRST_VIDEO_STREAM,
      //                                        count,
      //                                        &media_type_p);
      media_type_handler_p->GetMediaTypeByIndex (count,
                                                 &media_type_p);
    if (result != S_OK)
      break;

    result = media_type_p->GetGUID (MF_MT_SUBTYPE, &GUID_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IMFMediaType::GetGUID(MF_MT_SUBTYPE): \"%s\", aborting\n"),
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

      // clean up
      media_type_handler_p->Release ();
      media_type_p->Release ();

      return false;
    } // end IF

    GUIDs.insert (GUID_s);
    media_type_p->Release ();

    ++count;
  } // end WHILE
  media_type_handler_p->Release ();
  if (result != MF_E_NO_MORE_TYPES)
  {
    ACE_DEBUG ((LM_ERROR,
                //ACE_TEXT ("failed to IMFSourceReader::GetNativeMediaType(%d): \"%s\", aborting\n"),
                ACE_TEXT ("failed to IMFMediaTypeHandler::GetMediaTypeByIndex(%d): \"%s\", aborting\n"),
                count,
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF

  GtkTreeIter iterator;
  for (std::set<struct _GUID, less_guid>::const_iterator iterator_2 = GUIDs.begin ();
       iterator_2 != GUIDs.end ();
       ++iterator_2)
  {
    gtk_list_store_append (listStore_in, &iterator);
    media_subtype_string =
      Stream_MediaFramework_Tools::mediaSubTypeToString (*iterator_2,
                                                         STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION);
    gtk_list_store_set (listStore_in, &iterator,
                        0, media_subtype_string.c_str (),
                        1, Common_OS_Tools::GUIDToString (*iterator_2).c_str (),
                        -1);
  } // end FOR

  return true;
}

bool
load_resolutions (IAMStreamConfig* IAMStreamConfig_in,
                  REFGUID mediaSubType_in,
                  GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_resolutions"));

  // sanity check(s)
  ACE_ASSERT (IAMStreamConfig_in);
  ACE_ASSERT (!InlineIsEqualGUID (mediaSubType_in, GUID_NULL));
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = E_FAIL;
  int count = 0, size = 0;
  result = IAMStreamConfig_in->GetNumberOfCapabilities (&count, &size);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IAMStreamConfig::GetNumberOfCapabilities(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  struct _AMMediaType* media_type_p = NULL;
  struct _VIDEO_STREAM_CONFIG_CAPS capabilities_s;
  struct tagVIDEOINFOHEADER* video_info_header_p = NULL;
  struct tagVIDEOINFOHEADER2* video_info_header2_p = NULL;
  std::set<std::pair<unsigned int, unsigned int> > resolutions;
  for (int i = 0; i < count; ++i)
  {
    media_type_p = NULL;
    result = IAMStreamConfig_in->GetStreamCaps (i,
                                                &media_type_p,
                                                (BYTE*)&capabilities_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IAMStreamConfig::GetStreamCaps(%d): \"%s\", aborting\n"),
                  i,
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
      return false;
    } // end IF
    ACE_ASSERT (media_type_p);
    if (!InlineIsEqualGUID (media_type_p->subtype, mediaSubType_in))
    {
      Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
      continue;
    } // end IF
    if (InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo))
    {
      video_info_header_p = (struct tagVIDEOINFOHEADER*)media_type_p->pbFormat;
      resolutions.insert (std::make_pair (video_info_header_p->bmiHeader.biWidth,
                                          video_info_header_p->bmiHeader.biHeight));
    } // end IF
    else if (InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo2))
    {
      // *NOTE*: these media subtypes do not work with the Video Renderer
      //         directly --> insert the Overlay Mixer
      video_info_header2_p =
        (struct tagVIDEOINFOHEADER2*)media_type_p->pbFormat;
      resolutions.insert (std::make_pair (video_info_header_p->bmiHeader.biWidth,
                                          video_info_header_p->bmiHeader.biHeight));
    } // end ELSE IF
    else
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media format type (was: \"%s\"), continuing\n"),
                  ACE_TEXT (Stream_MediaFramework_Tools::mediaFormatTypeToString (media_type_p->formattype).c_str ())));
      Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
      continue;
    } // end ELSE
    Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
  } // end WHILE

  GtkTreeIter iterator;
  std::ostringstream converter;
  for (std::set<std::pair<unsigned int, unsigned int> >::const_iterator iterator_2 = resolutions.begin ();
       iterator_2 != resolutions.end ();
       ++iterator_2)
  {
    converter.clear ();
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter << (*iterator_2).first;
    converter << ACE_TEXT_ALWAYS_CHAR (" x ");
    converter << (*iterator_2).second;
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, converter.str ().c_str (),
                        1, (*iterator_2).first,
                        2, (*iterator_2).second,
                        -1);
  } // end FOR

  return true;
}

bool
//load_resolutions (IMFSourceReader* IMFSourceReader_in,
load_resolutions (IMFMediaSource* IMFMediaSource_in,
                  REFGUID mediaSubType_in,
                  GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_resolutions"));

  // sanity check(s)
  //ACE_ASSERT (IMFSourceReader_in);
  ACE_ASSERT (IMFMediaSource_in);
  ACE_ASSERT (!InlineIsEqualGUID (mediaSubType_in, GUID_NULL));
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = E_FAIL;
  std::set<std::pair<unsigned int, unsigned int> > resolutions;
  IMFPresentationDescriptor* presentation_descriptor_p = NULL;
  result =
    IMFMediaSource_in->CreatePresentationDescriptor (&presentation_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFMediaSource::CreatePresentationDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  IMFStreamDescriptor* stream_descriptor_p = NULL;
  BOOL is_selected = FALSE;
  result =
    presentation_descriptor_p->GetStreamDescriptorByIndex (0,
                                                           &is_selected,
                                                           &stream_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFPresentationDescriptor::GetStreamDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    presentation_descriptor_p->Release (); presentation_descriptor_p = NULL;
    return false;
  } // end IF
  ACE_ASSERT (is_selected);
  presentation_descriptor_p->Release ();
  presentation_descriptor_p = NULL;
  IMFMediaTypeHandler* media_type_handler_p = NULL;
  result = stream_descriptor_p->GetMediaTypeHandler (&media_type_handler_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFStreamDescriptor::GetMediaTypeHandler(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    stream_descriptor_p->Release ();  stream_descriptor_p = NULL;
    return false;
  } // end IF
  stream_descriptor_p->Release (); stream_descriptor_p = NULL;

  DWORD count = 0;
  IMFMediaType* media_type_p = NULL;
  struct _GUID GUID_s = GUID_NULL;
  UINT32 width, height;
  do
  {
    media_type_p = NULL;
    result =
      //IMFSourceReader_in->GetNativeMediaType (MF_SOURCE_READER_FIRST_VIDEO_STREAM,
      //                                        count,
      //                                        &media_type_p);
      media_type_handler_p->GetMediaTypeByIndex (count,
                                                 &media_type_p);
    if (!SUCCEEDED (result))
      break;
    ACE_ASSERT (media_type_p);

    result = media_type_p->GetGUID (MF_MT_SUBTYPE, &GUID_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IMFMediaType::GetGUID(MF_MT_SUBTYPE): \"%s\", aborting\n"),
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

      // clean up
      media_type_handler_p->Release ();
      media_type_p->Release ();

      return false;
    } // end IF
    if (!InlineIsEqualGUID (GUID_s, mediaSubType_in))
    {
      media_type_p->Release ();
      ++count;
      continue;
    } // end IF

    result = MFGetAttributeSize (media_type_p,
                                 MF_MT_FRAME_SIZE,
                                 &width, &height);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to MFGetAttributeSize(MF_MT_FRAME_SIZE): \"%s\", aborting\n"),
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

      // clean up
      media_type_handler_p->Release ();
      media_type_p->Release ();

      return false;
    } // end IF
    resolutions.insert (std::make_pair (width, height));
    media_type_p->Release ();
    ++count;
  } while (true);
  media_type_handler_p->Release ();
  if (result != MF_E_NO_MORE_TYPES)
  {
    ACE_DEBUG ((LM_ERROR,
                //ACE_TEXT ("failed to IMFSourceReader::GetNativeMediaType(%d): \"%s\", aborting\n"),
                ACE_TEXT ("failed to IMFMediaTypeHandler::GetMediaTypeByIndex(%d): \"%s\", aborting\n"),
                count,
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF

  GtkTreeIter iterator;
  std::ostringstream converter;
  for (std::set<std::pair<unsigned int, unsigned int> >::const_iterator iterator_2 = resolutions.begin ();
       iterator_2 != resolutions.end ();
       ++iterator_2)
  {
    converter.clear ();
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter << (*iterator_2).first;
    converter << ACE_TEXT_ALWAYS_CHAR (" x ");
    converter << (*iterator_2).second;
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, converter.str ().c_str (),
                        1, (*iterator_2).first,
                        2, (*iterator_2).second,
                        -1);
  } // end FOR

  return true;
}

bool
load_rates (IAMStreamConfig* IAMStreamConfig_in,
            REFGUID mediaSubType_in,
            unsigned int width_in,
            GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_rates"));

  // sanity check(s)
  ACE_ASSERT (IAMStreamConfig_in);
  ACE_ASSERT (!InlineIsEqualGUID (mediaSubType_in, GUID_NULL));
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = E_FAIL;
  int count = 0, size = 0;
  result = IAMStreamConfig_in->GetNumberOfCapabilities (&count, &size);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IAMStreamConfig::GetNumberOfCapabilities(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  struct _AMMediaType* media_type_p = NULL;
  struct _VIDEO_STREAM_CONFIG_CAPS capabilities_s;
  struct tagVIDEOINFOHEADER* video_info_header_p = NULL;
  struct tagVIDEOINFOHEADER2* video_info_header2_p = NULL;
  unsigned int frame_duration;
  std::set<std::pair<unsigned int, unsigned int> > frame_rates;
  for (int i = 0; i < count; ++i)
  {
    media_type_p = NULL;
    result = IAMStreamConfig_in->GetStreamCaps (i,
                                                &media_type_p,
                                                (BYTE*)&capabilities_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IAMStreamConfig::GetStreamCaps(%d): \"%s\", aborting\n"),
                  i,
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
      return false;
    } // end IF
    ACE_ASSERT (media_type_p);
    if (!InlineIsEqualGUID (media_type_p->subtype, mediaSubType_in))
    {
      Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
      continue;
    } // end IF
    if (InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo))
    {
      video_info_header_p = (struct tagVIDEOINFOHEADER*)media_type_p->pbFormat;
      if (video_info_header_p->bmiHeader.biWidth != width_in)
      {
        Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
        continue;
      } // end IF
      frame_duration =
        static_cast<unsigned int> (video_info_header_p->AvgTimePerFrame);
    } // end IF
    else if (InlineIsEqualGUID (media_type_p->formattype, FORMAT_VideoInfo2))
    {
      video_info_header2_p = (struct tagVIDEOINFOHEADER2*)media_type_p->pbFormat;
      if (video_info_header2_p->bmiHeader.biWidth != width_in)
      {
        Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
        continue;
      } // end IF
      frame_duration =
        static_cast<unsigned int> (video_info_header2_p->AvgTimePerFrame);
    } // end ELSEIF
    else
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media format type (was: \"%s\"), continuing\n"),
                  ACE_TEXT (Stream_MediaFramework_Tools::mediaFormatTypeToString (media_type_p->formattype).c_str ())));
      Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
      continue;
    } // end IF
    frame_rates.insert (std::make_pair ((10000000 / frame_duration), 1));
    Stream_MediaFramework_DirectShow_Tools::delete_ (media_type_p);
  } // end WHILE

  std::ostringstream converter;
  GtkTreeIter iterator;
  for (std::set<std::pair<unsigned int, unsigned int> >::const_iterator iterator_2 = frame_rates.begin ();
       iterator_2 != frame_rates.end ();
       ++iterator_2)
  {
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter.clear ();
    converter << (double)(*iterator_2).first / (double)(*iterator_2).second;

    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, converter.str ().c_str (),
                        1, (*iterator_2).first,
                        2, (*iterator_2).second,
                        -1);
  } // end FOR

  return true;
}

bool
//load_rates (IMFSourceReader* IMFSourceReader_in,
load_rates (IMFMediaSource* IMFMediaSource_in,
            const struct _GUID& mediaSubType_in,
            unsigned int width_in,
            GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_rates"));

  // sanity check(s)
  //ACE_ASSERT (IMFSourceReader_in);
  ACE_ASSERT (IMFMediaSource_in);
  ACE_ASSERT (!InlineIsEqualGUID (mediaSubType_in, GUID_NULL));
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  HRESULT result = E_FAIL;
  std::set<std::pair<unsigned int, unsigned int> > frame_rates;
  IMFPresentationDescriptor* presentation_descriptor_p = NULL;
  result =
    IMFMediaSource_in->CreatePresentationDescriptor (&presentation_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFMediaSource::CreatePresentationDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF
  IMFStreamDescriptor* stream_descriptor_p = NULL;
  BOOL is_selected = FALSE;
  result =
    presentation_descriptor_p->GetStreamDescriptorByIndex (0,
                                                           &is_selected,
                                                           &stream_descriptor_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFPresentationDescriptor::GetStreamDescriptor(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

    // clean up
    presentation_descriptor_p->Release ();

    return false;
  } // end IF
  ACE_ASSERT (is_selected);
  presentation_descriptor_p->Release ();
  presentation_descriptor_p = NULL;
  IMFMediaTypeHandler* media_type_handler_p = NULL;
  result = stream_descriptor_p->GetMediaTypeHandler (&media_type_handler_p);
  if (FAILED (result))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to IMFStreamDescriptor::GetMediaTypeHandler(): \"%s\", aborting\n"),
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

    // clean up
    stream_descriptor_p->Release ();

    return false;
  } // end IF
  stream_descriptor_p->Release ();
  stream_descriptor_p = NULL;

  DWORD count = 0;
  IMFMediaType* media_type_p = NULL;
  struct _GUID GUID_s = { 0 };
  UINT32 width, height;
  UINT32 numerator, denominator;
  while (result == S_OK)
  {
    media_type_p = NULL;
    result =
      //IMFSourceReader_in->GetNativeMediaType (MF_SOURCE_READER_FIRST_VIDEO_STREAM,
      //                                        count,
      //                                        &media_type_p);
      media_type_handler_p->GetMediaTypeByIndex (count,
                                                 &media_type_p);
    if (result != S_OK)
      break;

    result = media_type_p->GetGUID (MF_MT_SUBTYPE, &GUID_s);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to IMFMediaType::GetGUID(MF_MT_SUBTYPE): \"%s\", aborting\n"),
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

      // clean up
      media_type_handler_p->Release ();
      media_type_p->Release ();

      return false;
    } // end IF
    result = MFGetAttributeSize (media_type_p,
                                 MF_MT_FRAME_SIZE,
                                 &width, &height);
    if (FAILED (result))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to MFGetAttributeSize(MF_MT_FRAME_SIZE): \"%s\", aborting\n"),
                  ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

      // clean up
      media_type_handler_p->Release ();
      media_type_p->Release ();

      return false;
    } // end IF

    if (InlineIsEqualGUID (GUID_s, mediaSubType_in) &&
        (width == width_in))
    {
      result = MFGetAttributeRatio (media_type_p,
                                    MF_MT_FRAME_RATE,
                                    &numerator, &denominator);
      if (FAILED (result))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFGetAttributeRatio(MF_MT_FRAME_RATE): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));

        // clean up
        media_type_handler_p->Release ();
        media_type_p->Release ();

        return false;
      } // end IF
      frame_rates.insert (std::make_pair (numerator, denominator));
    } // end IF
    media_type_p->Release ();
    ++count;
  } // end WHILE
  media_type_handler_p->Release ();
  if (result != MF_E_NO_MORE_TYPES)
  {
    ACE_DEBUG ((LM_ERROR,
                //ACE_TEXT ("failed to IMFSourceReader::GetNativeMediaType(%d): \"%s\", aborting\n"),
                ACE_TEXT ("failed to IMFMediaTypeHandler::GetMediaTypeByIndex(%d): \"%s\", aborting\n"),
                count,
                ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
    return false;
  } // end IF

  std::ostringstream converter;
  std::string frame_rate_string;
  GtkTreeIter iterator;
  for (std::set<std::pair<unsigned int, unsigned int> >::const_iterator iterator_2 = frame_rates.begin ();
       iterator_2 != frame_rates.end ();
       ++iterator_2)
  {
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter.clear ();
    converter << (double)(*iterator_2).first / (double)(*iterator_2).second;
    frame_rate_string = converter.str ();

    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, frame_rate_string.c_str (),
                        1, (*iterator_2).first,
                        2, (*iterator_2).second,
                        -1);
  } // end FOR

  return true;
}
#else
bool
load_formats (int fd_in,
              GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_formats"));

  // sanity check(s)
  ACE_ASSERT (fd_in != -1);
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  int result = -1;
  std::map<__u32, std::string> formats;
  struct v4l2_fmtdesc format_description;
  ACE_OS::memset (&format_description, 0, sizeof (struct v4l2_fmtdesc));
  format_description.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  do
  {
    result = v4l2_ioctl (fd_in,
                         VIDIOC_ENUM_FMT,
                         &format_description);
    if (result == -1)
    {
      int error = ACE_OS::last_error ();
      if (error != EINVAL)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to v4l2_ioctl(%d,%s): \"%m\", aborting\n"),
                    fd_in, ACE_TEXT ("VIDIOC_ENUM_FMT")));
      break;
    } // end IF
    ++format_description.index;

    formats.insert (std::make_pair (format_description.pixelformat,
                                    reinterpret_cast<char*> (format_description.description)));
  } while (true);

  std::ostringstream converter;
  GtkTreeIter iterator;
  for (std::map<__u32, std::string>::const_iterator iterator_2 = formats.begin ();
       iterator_2 != formats.end ();
       ++iterator_2)
  {
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter.clear ();
    converter << (*iterator_2).first;

    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, (*iterator_2).second.c_str (),
                        1, converter.str ().c_str (),
                        -1);
  } // end FOR

  return true;
}

bool
load_resolutions (int fd_in,
                  __u32 format_in,
                  GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_resolutions"));

  // sanity check(s)
  ACE_ASSERT (fd_in != -1);
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  int result = -1;
  std::set<std::pair<unsigned int, unsigned int> > resolutions;
  struct v4l2_frmsizeenum resolution_description;
  ACE_OS::memset (&resolution_description, 0, sizeof (struct v4l2_frmsizeenum));
  resolution_description.pixel_format = format_in;
  do
  {
    result = v4l2_ioctl (fd_in,
                         VIDIOC_ENUM_FRAMESIZES,
                         &resolution_description);
    if (result == -1)
    {
      int error = ACE_OS::last_error ();
      if (error != EINVAL)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to v4l2_ioctl(%d,%s): \"%m\", aborting\n"),
                    fd_in, ACE_TEXT ("VIDIOC_ENUM_FRAMESIZES")));
      break;
    } // end IF
    ++resolution_description.index;

    if (resolution_description.type != V4L2_FRMSIZE_TYPE_DISCRETE)
      continue;

    resolutions.insert (std::make_pair (resolution_description.discrete.width,
                                        resolution_description.discrete.height));
  } while (true);

  GtkTreeIter iterator;
  std::ostringstream converter;
  for (std::set<std::pair<unsigned int, unsigned int> >::const_iterator iterator_2 = resolutions.begin ();
       iterator_2 != resolutions.end ();
       ++iterator_2)
  {
    converter.clear ();
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter << (*iterator_2).first;
    converter << ACE_TEXT_ALWAYS_CHAR (" x ");
    converter << (*iterator_2).second;
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, converter.str ().c_str (),
                        1, (*iterator_2).first,
                        2, (*iterator_2).second,
                        -1);
  } // end FOR

  return true;
}

struct less_fract
{
  bool operator() (const struct v4l2_fract& lhs_in,
                   const struct v4l2_fract& rhs_in) const
  {
    return ((lhs_in.numerator / lhs_in.denominator) <
            (rhs_in.numerator / rhs_in.denominator));
  }
};
bool
load_rates (int fd_in,
            __u32 format_in,
            unsigned int width_in, unsigned int height_in,
            GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_rates"));

  // sanity check(s)
  ACE_ASSERT (fd_in != -1);
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  int result = -1;
  std::set<struct v4l2_fract, less_fract> frame_intervals;
  struct v4l2_frmivalenum frame_interval_description;
  ACE_OS::memset (&frame_interval_description,
                  0,
                  sizeof (struct v4l2_frmivalenum));
  frame_interval_description.pixel_format = format_in;
  frame_interval_description.width = width_in;
  frame_interval_description.height = height_in;
  do
  {
    result = v4l2_ioctl (fd_in,
                         VIDIOC_ENUM_FRAMEINTERVALS,
                         &frame_interval_description);
    if (result == -1)
    {
      int error = ACE_OS::last_error ();
      if (error != EINVAL)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to v4l2_ioctl(%d,%s): \"%m\", aborting\n"),
                    fd_in, ACE_TEXT ("VIDIOC_ENUM_FRAMEINTERVALS")));
      break;
    } // end IF
    ++frame_interval_description.index;

    if (frame_interval_description.type != V4L2_FRMIVAL_TYPE_DISCRETE)
      continue;

    frame_intervals.insert (frame_interval_description.discrete);
  } while (true);

  std::ostringstream converter;
  std::string frame_rate_string;
  GtkTreeIter iterator;
  for (std::set<struct v4l2_fract, less_fract>::const_iterator iterator_2 = frame_intervals.begin ();
       iterator_2 != frame_intervals.end ();
       ++iterator_2)
  {
    converter.str (ACE_TEXT_ALWAYS_CHAR (""));
    converter.clear ();
    converter << ((double)(*iterator_2).denominator /
                  (double)(*iterator_2).numerator);
    frame_rate_string = converter.str ();

    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, frame_rate_string.c_str (),
                        1, (*iterator_2).denominator,
                        2, (*iterator_2).numerator,
                        -1);
  } // end FOR

  return true;
}
#endif // ACE_WIN32 || ACE_WIN64

bool
#if defined (ACE_WIN32) || defined (ACE_WIN64)
load_audio_capture_devices (GtkListStore* listStore_in,
                            enum Stream_Device_Capturer capturer_in)
#else
load_audio_capture_devices (GtkListStore* listStore_in,
                            const std::string& deviceIdentifier_in)
#endif // ACE_WIN32 || ACE_WIN64
{
  STREAM_TRACE (ACE_TEXT ("::load_audio_capture_devices"));

  bool result = false;

  // initialize result
  gtk_list_store_clear (listStore_in);

  GtkTreeIter iterator;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  HRESULT result_2 = E_FAIL;
  std::string device_identifier_string;
  std::string device_friendlyname_string;
  UINT device_id_i = 0;
  switch (capturer_in)
  {
    case STREAM_DEVICE_CAPTURER_WAVEIN:
    {
      MMRESULT result_3 = MMSYSERR_NOERROR;
      WAVEINCAPS capabilities_s;
      UINT num_devices_i = waveInGetNumDevs ();
      for (UINT i = 0;
           i < num_devices_i;
           ++i)
      {
        result_3 = waveInGetDevCaps (i,
                                     &capabilities_s,
                                     sizeof (WAVEINCAPS));
        if (unlikely (result_3 != MMSYSERR_NOERROR))
        { char error_msg_a[BUFSIZ];
          waveInGetErrorTextA (result_3, error_msg_a, BUFSIZ - 1);
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to waveInGetDevCaps(%d): \"%s\", aborting\n"),
                      i,
                      ACE_TEXT (error_msg_a)));
          return false;
        } // end IF
        //ACE_DEBUG ((LM_DEBUG,
        //            ACE_TEXT ("found device \"%s\": [manufacturer id,product id]: %d/%d; [driver version]: %d.%d\n"),
        //            ACE_TEXT (capabilities_s.szPname),
        //            capabilities_s.wMid, capabilities_s.wPid,
        //            (capabilities_s.vDriverVersion & 0xFFFF0000) >> 16, (capabilities_s.vDriverVersion & 0xFFFF)));

        device_identifier_string =
          Common_OS_Tools::GUIDToString (Stream_MediaFramework_DirectSound_Tools::waveDeviceIdToDirectSoundGUID (i,
                                                                                                                 true));
        gtk_list_store_append (listStore_in, &iterator);
        gtk_list_store_set (listStore_in, &iterator,
                            0, ACE_TEXT_ALWAYS_CHAR (capabilities_s.szPname),
                            1, device_identifier_string.c_str (),
                            2, i,
                            -1);
      } // end FOR

      result = true;
      break;
    }
    case STREAM_DEVICE_CAPTURER_WASAPI:
    {
      IMMDeviceEnumerator* enumerator_p = NULL;
      result_2 =
        CoCreateInstance (__uuidof (MMDeviceEnumerator), NULL,
                          CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS (&enumerator_p));
      ACE_ASSERT (SUCCEEDED (result_2) && enumerator_p);
      IMMDeviceCollection* devices_p = NULL;
      result_2 = enumerator_p->EnumAudioEndpoints (eCapture,
                                                   DEVICE_STATE_ACTIVE,
                                                   &devices_p);
      ACE_ASSERT (SUCCEEDED (result_2) && devices_p);
      enumerator_p->Release (); enumerator_p = NULL;
      UINT num_devices_i = 0;
      result_2 = devices_p->GetCount (&num_devices_i);
      ACE_ASSERT (SUCCEEDED (result_2));
      IMMDevice* device_p = NULL;
      struct _GUID GUID_s = GUID_NULL;
      IPropertyStore* property_store_p = NULL;
      struct tagPROPVARIANT property_s;
      PropVariantInit (&property_s);
      for (UINT i = 0;
           i < num_devices_i;
           ++i)
      { ACE_ASSERT (!device_p);
        result_2 = devices_p->Item (i,
                                    &device_p);
        ACE_ASSERT (SUCCEEDED (result_2) && device_p);
        result_2 = device_p->OpenPropertyStore (STGM_READ,
                                                &property_store_p);
        ACE_ASSERT (SUCCEEDED (result_2) && property_store_p);
        device_p->Release (); device_p = NULL;

        result_2 = property_store_p->GetValue (PKEY_Device_FriendlyName,
                                               &property_s);
        ACE_ASSERT (SUCCEEDED (result_2));
        ACE_ASSERT (property_s.vt == VT_LPWSTR);
        device_friendlyname_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (property_s.pwszVal));
        PropVariantClear (&property_s);
        result_2 = property_store_p->GetValue (PKEY_AudioEndpoint_GUID,
                                               &property_s);
        ACE_ASSERT (SUCCEEDED (result_2));
        property_store_p->Release (); property_store_p = NULL;
        ACE_ASSERT (property_s.vt == VT_LPWSTR);
        device_identifier_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (property_s.pwszVal));
        PropVariantClear (&property_s);
        GUID_s = Common_OS_Tools::StringToGUID (device_identifier_string);
        device_id_i =
          Stream_MediaFramework_DirectSound_Tools::directSoundGUIDToWaveDeviceId (GUID_s);

        gtk_list_store_append (listStore_in, &iterator);
        gtk_list_store_set (listStore_in, &iterator,
                            0, device_friendlyname_string.c_str (),
                            1, device_identifier_string.c_str (),
                            2, device_id_i,
                            -1);
      } // end FOR
      devices_p->Release (); devices_p = NULL;

      result = true;
      break;
    }
    case STREAM_DEVICE_CAPTURER_DIRECTSHOW:
    {
      ICreateDevEnum* enumerator_p = NULL;
      IEnumMoniker* enum_moniker_p = NULL;
      IMoniker* moniker_p = NULL;
      IPropertyBag* properties_p = NULL;
      struct tagVARIANT variant_s;
      std::string description_string, device_path;

      result_2 =
        CoCreateInstance (CLSID_SystemDeviceEnum, NULL,
                          CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS (&enumerator_p));
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to CoCreateInstance(CLSID_SystemDeviceEnum): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, false, false).c_str ())));
        goto error;
      } // end IF
      ACE_ASSERT (enumerator_p);
      result_2 =
        enumerator_p->CreateClassEnumerator (CLSID_AudioInputDeviceCategory,
                                             &enum_moniker_p,
                                             0);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to ICreateDevEnum::CreateClassEnumerator(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));
        //result = VFW_E_NOT_FOUND;  // The category is empty. Treat as an error.
        goto error;
      } // end IF
      ACE_ASSERT (enum_moniker_p);
      enumerator_p->Release (); enumerator_p = NULL;

      while (S_OK == enum_moniker_p->Next (1, &moniker_p, NULL))
      { ACE_ASSERT (moniker_p);
        properties_p = NULL;
        result_2 = moniker_p->BindToStorage (NULL, NULL,
                                             IID_PPV_ARGS (&properties_p));
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMoniker::BindToStorage(): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, false, false).c_str ())));
          goto error;
        } // end IF
        moniker_p->Release (); moniker_p = NULL;
        ACE_ASSERT (properties_p);

        VariantInit (&variant_s);
        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_NAME_STRING_L,
                              &variant_s,
                              0);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", aborting\n"),
                      ACE_TEXT_WCHAR_TO_TCHAR (STREAM_LIB_DIRECTSHOW_PROPERTIES_NAME_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, false, false).c_str ())));
          goto error;
        } // end IF
        device_friendlyname_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (variant_s.bstrVal));
        VariantClear (&variant_s);
        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_DESCRIPTION_STRING_L,
                              &variant_s,
                              0);
        if (SUCCEEDED (result_2))
        {
          description_string =
            ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (variant_s.bstrVal));
          VariantClear (&variant_s);
        } // end IF
        else // 0x80070002 : ERROR_FILE_NOT_FOUND
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", continuing\n"),
                      ACE_TEXT_WCHAR_TO_TCHAR (STREAM_LIB_DIRECTSHOW_PROPERTIES_DESCRIPTION_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));

        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_PATH_STRING_L,
                              &variant_s,
                              0);
        if (SUCCEEDED (result_2))
        {
          device_path =
            ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (variant_s.bstrVal));
          VariantClear (&variant_s);
        } // end IF
        else
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", continuing\n"),
                      ACE_TEXT_WCHAR_TO_TCHAR (STREAM_LIB_DIRECTSHOW_PROPERTIES_PATH_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));

        result_2 =
          properties_p->Read (STREAM_LIB_DIRECTSHOW_PROPERTIES_ID_STRING_L,
                              &variant_s,
                              0);
        if (SUCCEEDED (result_2))
        {
          device_id_i = variant_s.lVal;
          VariantClear (&variant_s);
        } // end IF
        else
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IPropertyBag::Read(%s): \"%s\", continuing\n"),
                      ACE_TEXT_WCHAR_TO_TCHAR (STREAM_LIB_DIRECTSHOW_PROPERTIES_ID_STRING_L),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));
        properties_p->Release (); properties_p = NULL;
        //ACE_DEBUG ((LM_DEBUG,
        //            ACE_TEXT ("found device \"%s\": \"%s\" @ %s (id: %d)\n"),
        //            ACE_TEXT (device_friendlyname_string.c_str ()),
        //            ACE_TEXT (description_string.c_str ()),
        //            ACE_TEXT (device_path.c_str ()),
        //            device_id_i));

        gtk_list_store_append (listStore_in, &iterator);
        gtk_list_store_set (listStore_in, &iterator,
                            0, device_friendlyname_string.c_str (),
                            1, device_path.c_str (),
                            2, device_id_i,
                            -1);
      } // end WHILE
      enum_moniker_p->Release (); enum_moniker_p = NULL;

      result = true;
      break;

error:
      if (enumerator_p)
        enumerator_p->Release ();
      if (enum_moniker_p)
        enum_moniker_p->Release ();
      if (moniker_p)
        moniker_p->Release ();
      if (properties_p)
        properties_p->Release ();
      VariantClear (&variant_s);
      break;
    }
    case STREAM_DEVICE_CAPTURER_MEDIAFOUNDATION:
    {
      IMFAttributes* attributes_p = NULL;
      IMFActivate** devices_pp = NULL;
      UINT32 item_count = 0;
      WCHAR buffer_a[BUFSIZ];
      UINT32 length = 0;
      std::string device_endpointid_string;

      result_2 = MFCreateAttributes (&attributes_p, 1);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFCreateAttributes(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));
        return false;
      } // end IF
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
      result_2 =
        attributes_p->SetGUID (MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
                               MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_AUDCAP_GUID);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to IMFAttributes::SetGUID(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));
        goto error_2;
      } // end IF
      result_2 = MFEnumDeviceSources (attributes_p,
                                      &devices_pp,
                                      &item_count);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFEnumDeviceSources(): \"%s\", aborting\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2, true, false).c_str ())));
        goto error_2;
      } // end IF
#else
      ACE_ASSERT (false);
      ACE_NOTSUP_RETURN (false);
      ACE_NOTREACHED (return false;)
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0601)
      attributes_p->Release (); attributes_p = NULL;
      ACE_ASSERT (devices_pp);
      for (UINT32 index = 0; index < item_count; index++)
      {
        ACE_OS::memset (buffer_a, 0, sizeof (WCHAR[BUFSIZ]));
        length = 0;
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0602) // _WIN32_WINNT_WIN8
        result_2 =
          devices_pp[index]->GetString (MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME,
                                        buffer_a,
                                        sizeof (WCHAR[BUFSIZ]),
                                        &length);
#else
        ACE_ASSERT (false); // *TODO*
        ACE_NOTSUP_RETURN (false);
        ACE_NOTREACHED (return false;)
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0602)
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMFActivate::GetString(MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
          goto error_2;
        } // end IF
        device_friendlyname_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (buffer_a));
        length = 0;
        result_2 =
          devices_pp[index]->GetString (MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_AUDCAP_ENDPOINT_ID,
                                        buffer_a,
                                        sizeof (WCHAR[BUFSIZ]),
                                        &length);
        if (FAILED (result_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to IMFActivate::GetString(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_AUDCAP_ENDPOINT_ID): \"%s\", aborting\n"),
                      ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
          goto error_2;
        } // end IF
        device_endpointid_string =
          ACE_TEXT_ALWAYS_CHAR (ACE_TEXT_WCHAR_TO_TCHAR (buffer_a));
        device_id_i =
          Stream_MediaFramework_DirectSound_Tools::directSoundGUIDToWaveDeviceId (Stream_MediaFramework_DirectSound_Tools::endpointIdToDirectSoundGUID (device_endpointid_string));
        //ACE_DEBUG ((LM_DEBUG,
        //            ACE_TEXT ("found device \"%s\": \"%s\"\n"),
        //            ACE_TEXT (device_friendlyname_string.c_str ()),
        //            ACE_TEXT (device_endpointid_string.c_str ())));

        gtk_list_store_append (listStore_in, &iterator);
        gtk_list_store_set (listStore_in, &iterator,
                            0, device_friendlyname_string.c_str (),
                            1, device_endpointid_string.c_str (),
                            2, device_id_i,
                            -1);
      } // end FOR

      for (UINT32 i = 0; i < item_count; i++)
        devices_pp[i]->Release ();
      CoTaskMemFree (devices_pp); devices_pp = NULL;

      result = true;
      break;

error_2:
      if (attributes_p)
        attributes_p->Release ();
      if (devices_pp)
      {
        for (UINT32 i = 0; i < item_count; i++)
          devices_pp[i]->Release ();
        CoTaskMemFree (devices_pp); devices_pp = NULL;
      } // end IF

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown capturer type (was: %d), aborting\n"),
                  capturer_in));
      return false;
    }
  } // end SWITCH
#else
  int card_i = -1;
  int result_2 = -1;
  char* string_p = NULL, *string_2 = NULL;
  void** hints_p = NULL;
  std::string device_name_string;

  if (!deviceIdentifier_in.empty ())
  {
    card_i = Stream_MediaFramework_ALSA_Tools::getCardNumber (deviceIdentifier_in);
    if (unlikely (card_i == -1))
    { // *NOTE*: might be a virtual device like "default"
      ACE_DEBUG ((LM_WARNING,
                  ACE_TEXT ("failed to Stream_MediaFramework_ALSA_Tools::getCardNumber(\"%s\"), continuing\n"),
                  ACE_TEXT (deviceIdentifier_in.c_str ())));
      goto do_loop;
    } // end IF
    result_2 = snd_card_get_longname (card_i, &string_p);
    if (result_2 || !string_p)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to snd_card_get_longname(%d): \"%s\", aborting\n"),
                  card_i,
                  ACE_TEXT (snd_strerror (result_2))));
      return false;
    } // end IF
    result_2 =
      snd_device_name_hint (card_i,
                            ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_ALSA_PCM_INTERFACE_NAME),
                            &hints_p);
    if (unlikely (result_2 < 0))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to snd_device_name_hint(%d): \"%s\", aborting\n"),
                  card_i,
                  ACE_TEXT (snd_strerror (result_2))));
      free (string_p);
      return false;
    } // end IF
    for (void** i = hints_p;
         *i;
         ++i)
    {
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("IOID"));
      if (!string_2) // NULL --> both
        goto continue_;
      if (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("Input")))
      {
        free (string_2); string_2 = NULL;
        continue;
      } // end IF
      free (string_2); string_2 = NULL;
continue_:
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("NAME"));
      if (!string_2)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to snd_device_name_get_hint(NAME): \"%m\", continuing\n")));
        continue;
      } // end IF
      if (//(ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("default")) == 0)             ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("dmix:"), 5) == 0)           ||
          //(ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("dsnoop:"), 7) == 0)         ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("front:"), 6) == 0)          ||
          (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("null")) == 0)                ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("plughw:"), 7) == 0)         ||
          //(ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("pipewire")) == 0)            ||
          (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("pulse")) == 0)               ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround21:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround40:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround41:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround50:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround51:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround71:"), 11) == 0))
      {
        free (string_2); string_2 = NULL;
        continue;
      } // end IF
      device_name_string = string_2;
      // std::string::size_type position_i = device_name_string.find (':', 0);
      // if (position_i != std::string::npos)
      //   device_name_string.erase (position_i, std::string::npos);
      free (string_2); string_2 = NULL;
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("DESC"));
      if (!string_2)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to snd_device_name_get_hint(DESC): \"%m\", continuing\n")));
        continue;
      } // end IF

      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("found device \"%s\"/\"%s\": \"%s\"\n"),
                  ACE_TEXT (string_p),
                  ACE_TEXT (device_name_string.c_str ()),
                  ACE_TEXT (string_2)));

      gtk_list_store_append (listStore_in, &iterator);
      gtk_list_store_set (listStore_in, &iterator,
                          0, ACE_TEXT_ALWAYS_CHAR (string_2),
                          1, ACE_TEXT_ALWAYS_CHAR (device_name_string.c_str ()),
                          2, card_i,
                          -1);

      free (string_2); string_2 = NULL;
      snd_device_name_free_hint (hints_p); hints_p = NULL;
      free (string_p); string_p = NULL;

      break;
    } // end FOR

    return true;
  } // end IF

do_loop:
  do
  {
    result_2 = snd_card_next (&card_i);
    if (result_2 || (card_i == -1))
      break;
    if (snd_card_get_longname (card_i, &string_p) || !string_p)
      continue;
    result_2 =
      snd_device_name_hint (card_i,
                            ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_ALSA_PCM_INTERFACE_NAME),
                            &hints_p);
    if (result_2 < 0)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to snd_device_name_hint(): \"%s\", continuing\n"),
                  ACE_TEXT (snd_strerror (result_2))));
      free (string_p); string_p = NULL;
      continue;
    } // end IF
    for (void** i = hints_p;
         *i;
         ++i)
    {
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("IOID"));
      if (!string_2) // NULL --> both
        goto continue_2;
      if (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("Input")))
      {
        free (string_2); string_2 = NULL;
        continue;
      } // end IF
      free (string_2); string_2 = NULL;
continue_2:
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("NAME"));
      if (!string_2)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to snd_device_name_get_hint(): \"%m\", continuing\n")));
        continue;
      } // end IF
      if (//(ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("default")) == 0)             ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("dmix:"), 5) == 0)           ||
          //(ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("dsnoop:"), 7) == 0)         ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("front:"), 6) == 0)          ||
          (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("null")) == 0)                ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("plughw:"), 7) == 0)         ||
          //(ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("pipewire")) == 0)            ||
          (ACE_OS::strcmp (string_2, ACE_TEXT_ALWAYS_CHAR ("pulse")) == 0)               ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround21:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround40:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround41:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround50:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround51:"), 11) == 0)    ||
          (ACE_OS::strncmp (string_2, ACE_TEXT_ALWAYS_CHAR ("surround71:"), 11) == 0))
      {
        free (string_2); string_2 = NULL;
        continue;
      } // end IF
      device_name_string = string_2;
      // std::string::size_type position_i = device_name_string.find (':', 0);
      // if (position_i != std::string::npos)
      //   device_name_string.erase (position_i, std::string::npos);
      free (string_2); string_2 = NULL;
      string_2 = snd_device_name_get_hint (*i, ACE_TEXT_ALWAYS_CHAR ("DESC"));
      if (!string_2)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to snd_device_name_get_hint(): \"%m\", continuing\n")));
        continue;
      } // end IF

      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("found device \"%s\"/\"%s\": \"%s\"\n"),
                  ACE_TEXT (string_p),
                  ACE_TEXT (device_name_string.c_str ()),
                  ACE_TEXT (string_2)));

      gtk_list_store_append (listStore_in, &iterator);
      gtk_list_store_set (listStore_in, &iterator,
                          0, ACE_TEXT_ALWAYS_CHAR (string_2),
                          1, ACE_TEXT_ALWAYS_CHAR (device_name_string.c_str ()),
                          2, card_i,
                          -1);

      free (string_2); string_2 = NULL;
    } // end FOR
    snd_device_name_free_hint (hints_p); hints_p = NULL;
    free (string_p); string_p = NULL;
  } while (true);

  result = true;
#endif // ACE_WIN32 || ACE_WIN64

  return result;
}

bool
load_save_formats (GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_save_formats"));

  // sanity check(s)
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  GtkTreeIter iterator;
#if defined (FFMPEG_SUPPORT)
  gtk_list_store_append (listStore_in, &iterator);
  gtk_list_store_set (listStore_in, &iterator,
                      0, ACE_TEXT_ALWAYS_CHAR ("AVI"),
                      1, AV_CODEC_ID_RAWVIDEO,
                      -1);
  gtk_list_store_append (listStore_in, &iterator);
  gtk_list_store_set (listStore_in, &iterator,
                      0, ACE_TEXT_ALWAYS_CHAR ("MP4"),
                      1, AV_CODEC_ID_H264,
                      -1);
#endif // FFMPEG_SUPPORT

  return true;
}

bool
load_display_adapters (GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_display_adapters"));

  // sanity check(s)
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  Common_UI_DisplayAdapters_t display_adapters_a =
    Common_UI_Tools::getAdapters();
  GtkTreeIter iterator;
  for (Common_UI_DisplayAdaptersIterator_t iterator_2 = display_adapters_a.begin ();
       iterator_2 != display_adapters_a.end ();
       ++iterator_2)
  {
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
                        0, (*iterator_2).description.c_str (),
                        1, (*iterator_2).device.c_str (),
                        -1);
  } // end FOR

  return true;
}

bool
load_display_devices (GtkListStore* listStore_in)
{
  STREAM_TRACE (ACE_TEXT ("::load_display_devices"));

  // sanity check(s)
  ACE_ASSERT (listStore_in);

  // initialize result
  gtk_list_store_clear (listStore_in);

  Common_UI_DisplayDevices_t display_devices_a =
    Common_UI_Tools::getDisplays ();
  GtkTreeIter iterator;
  for (Common_UI_DisplayDevicesIterator_t iterator_2 = display_devices_a.begin ();
       iterator_2 != display_devices_a.end ();
       ++iterator_2)
  {
    gtk_list_store_append (listStore_in, &iterator);
    gtk_list_store_set (listStore_in, &iterator,
//                        0, (*iterator_2).description.c_str (),
                        0, (*iterator_2).device.c_str (),
                        1, (*iterator_2).device.c_str (),
                        -1);
  } // end FOR

  return true;
}

void
set_capture_format (struct Stream_AVSave_UI_CBData* CBData_in)
{
  STREAM_TRACE (ACE_TEXT ("::set_capture_format"));

  // sanity check(s)
  ACE_ASSERT (CBData_in);

  Common_UI_GTK_BuildersIterator_t iterator =
    CBData_in->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != CBData_in->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (CBData_in->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (CBData_in);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (CBData_in);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  CBData_in->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (CBData_in);
  ACE_ASSERT (cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64

  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
    return; // <-- nothing selected
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);

#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_HOLDS (&value, G_TYPE_STRING));
  std::string format_string = g_value_get_string (&value);
  g_value_unset (&value);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID media_subtype = Common_OS_Tools::StringToGUID (format_string);
  ACE_ASSERT (!InlineIsEqualGUID (media_subtype, GUID_NULL));
  Common_Image_Resolution_t resolution_s;
#else
  struct v4l2_pix_format pixel_format_s;
  ACE_OS::memset (&pixel_format_s, 0, sizeof (struct v4l2_pix_format));
  std::istringstream converter;
  converter.str (format_string.c_str ());
  converter >> pixel_format_s.pixelformat;
#endif // ACE_WIN32 || ACE_WIN64
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (combo_box_p);
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
    return; // <-- nothing selected
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  GValue value_2 = G_VALUE_INIT;
#else
  GValue value_2;
  ACE_OS::memset (&value_2, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            2, &value_2);
  ACE_ASSERT (G_VALUE_TYPE (&value_2) == G_TYPE_UINT);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  resolution_s.cx = g_value_get_uint (&value);
#else
  pixel_format_s.width = g_value_get_uint (&value);
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  resolution_s.cy = g_value_get_uint (&value_2);
#else
  pixel_format_s.height = g_value_get_uint (&value_2);
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value_2);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (combo_box_p);
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
    return; // <-- nothing selected
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (list_store_p);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            2, &value_2);
  ACE_ASSERT (G_VALUE_TYPE (&value_2) == G_TYPE_UINT);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  unsigned int framerate_numerator_i = 0, framerate_denominator_i = 0;
  framerate_numerator_i = g_value_get_uint (&value);
  framerate_denominator_i = g_value_get_uint (&value_2);
#else
  struct v4l2_fract framerate_s;
  framerate_s.numerator = g_value_get_uint (&value);
  framerate_s.denominator = g_value_get_uint (&value_2);
#endif // ACE_WIN32 || ACE_WIN64
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (CBData_in->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    { ACE_ASSERT ((*directshow_stream_iterator).second.second->builder);
      // step1: set capture format
      Stream_MediaFramework_DirectShow_Tools::free (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      if (!Stream_Device_DirectShow_Tools::getVideoCaptureFormat ((*directshow_stream_iterator).second.second->builder,
                                                                  media_subtype,
                                                                  resolution_s.cx, resolution_s.cy,
                                                                  framerate_numerator_i / framerate_denominator_i,
                                                                  directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_DirectShow_Tools::getVideoCaptureFormat(%s,%u,%u,%u), returning\n"),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_subtype, STREAM_MEDIAFRAMEWORK_DIRECTSHOW).c_str ()),
                    resolution_s.cx, resolution_s.cy,
                    framerate_numerator_i / framerate_denominator_i));
        return;
      } // end IF
      // *IMPORTANT NOTE*: this is set in Stream_AVSave_DirectShow_Stream::initialize()
      //if (!Stream_Device_DirectShow_Tools::setCaptureFormat ((*directshow_stream_iterator).second.second->builder,
      //                                                       CLSID_VideoInputDeviceCategory,
      //                                                       directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video))
      //{
      //  ACE_DEBUG ((LM_ERROR,
      //              ACE_TEXT ("failed to Stream_Device_DirectShow_Tools::setCaptureFormat(), returning\n")));
      //  return;
      //} // end IF

      // step2: adjust output format
      // sanity check(s)
      if (InlineIsEqualGUID (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.formattype, FORMAT_VideoInfo))
      { ACE_ASSERT (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.cbFormat == sizeof (struct tagVIDEOINFOHEADER));
        ACE_ASSERT (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.pbFormat);
        struct tagVIDEOINFOHEADER* video_info_header_p =
          reinterpret_cast<struct tagVIDEOINFOHEADER*> (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.pbFormat);
        video_info_header_p->bmiHeader.biWidth = resolution_s.cx;
        video_info_header_p->bmiHeader.biHeight = resolution_s.cy;
        video_info_header_p->bmiHeader.biSizeImage =
          DIBSIZE (video_info_header_p->bmiHeader);
        ACE_ASSERT (video_info_header_p->AvgTimePerFrame);
        video_info_header_p->dwBitRate =
          (video_info_header_p->bmiHeader.biSizeImage * 8) *                      // bits / frame
          (10000000 / static_cast<DWORD> (video_info_header_p->AvgTimePerFrame)); // fps
        directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.lSampleSize =
          video_info_header_p->bmiHeader.biSizeImage;
      } // end IF
      else if (InlineIsEqualGUID (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.formattype, FORMAT_VideoInfo2))
      { ACE_ASSERT (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.cbFormat == sizeof (struct tagVIDEOINFOHEADER2));
        ACE_ASSERT (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.pbFormat);
        struct tagVIDEOINFOHEADER2* video_info_header_p =
          reinterpret_cast<struct tagVIDEOINFOHEADER2*> (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.pbFormat);
        video_info_header_p->bmiHeader.biWidth = resolution_s.cx;
        video_info_header_p->bmiHeader.biHeight = resolution_s.cy;
        video_info_header_p->bmiHeader.biSizeImage =
          DIBSIZE (video_info_header_p->bmiHeader);
        ACE_ASSERT (video_info_header_p->AvgTimePerFrame);
        video_info_header_p->dwBitRate =
          (video_info_header_p->bmiHeader.biSizeImage * 8) *                      // bits / frame
          (10000000 / static_cast<DWORD> (video_info_header_p->AvgTimePerFrame)); // fps

        directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.lSampleSize =
          video_info_header_p->bmiHeader.biSizeImage;
      } // end IF
      else
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("invalid/unknown media format type (was: \"%s\"), aborting\n"),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaFormatTypeToString (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.formattype).c_str ())));
        return;
      } // end ELSE

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  CBData_in->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  Stream_Device_Tools::setFormat ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                                  pixel_format_s);
  Stream_Device_Tools::setFrameRate ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                                     framerate_s);
#endif // ACE_WIN32 || ACE_WIN64
}

void
update_buffer_size (struct Stream_AVSave_UI_CBData* CBData_in)
{
  STREAM_TRACE (ACE_TEXT ("::update_buffer_size"));

  // sanity check(s)
  ACE_ASSERT (CBData_in);

  Common_UI_GTK_BuildersIterator_t iterator =
    CBData_in->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != CBData_in->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (CBData_in->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (CBData_in);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (CBData_in);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  CBData_in->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (CBData_in);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif

  //GtkSpinButton* spin_button_p =
  //  GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
  //                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_BUFFERSIZE_NAME)));
  //ACE_ASSERT (spin_button_p);
  unsigned int frame_size_i = 0;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (CBData_in->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      frame_size_i = 
        Stream_MediaFramework_Tools::frameSize (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      (*directshow_stream_iterator).second.second->allocatorConfiguration->defaultBufferSize =
        frame_size_i;
      directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->allocatorConfiguration->defaultBufferSize =
        frame_size_i;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    { ACE_ASSERT (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      struct _GUID media_subtype = GUID_NULL;
      HRESULT result =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->GetGUID (MF_MT_SUBTYPE,
                                                                                                                  &media_subtype);
      ACE_ASSERT (SUCCEEDED (result));
      UINT32 width, height;
      result =
        MFGetAttributeSize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video,
                            MF_MT_FRAME_SIZE,
                            &width, &height);
      // *IMPORTANT NOTE*: no matter what the capture device outputs, the format captured by the sample grabber is
      //                   always MFVideoFormat_RGB32
      result = MFCalculateImageSize (MFVideoFormat_RGB32,
                                     width, height,
                                     &frame_size_i);
      if (FAILED (result))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFCalculateImageSize(\"%s\",%u,%u): \"%s\", aborting\n"),
                    ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (media_subtype, STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION).c_str ()),
                    width, height,
                    ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
        return;
      } // end IF
      (*mediafoundation_stream_iterator).second.second->allocatorConfiguration->defaultBufferSize =
        frame_size_i;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  CBData_in->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  frame_size_i =
      ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.sizeimage;
  (*iterator_2).second.second->allocatorConfiguration->defaultBufferSize = frame_size_i;
#endif // ACE_WIN32 || ACE_WIN64
  //gtk_spin_button_set_value (spin_button_p,
  //                           static_cast<gdouble> (frame_size_i));
}

//////////////////////////////////////////

ACE_THR_FUNC_RETURN
stream_processing_function (void* arg_in)
{
  STREAM_TRACE (ACE_TEXT ("::stream_processing_function"));

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("processing thread (id: %t) starting\n")));

  ACE_THR_FUNC_RETURN result;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  result = std::numeric_limits<unsigned long>::max ();
#else
  result = arg_in;
#endif // ACE_WIN32 || ACE_WIN64

  // sanity check(s)
  struct Stream_AVSave_UI_ThreadData* thread_data_p =
      static_cast<struct Stream_AVSave_UI_ThreadData*> (arg_in);
  ACE_ASSERT (thread_data_p);
  ACE_ASSERT (thread_data_p->CBData);

  Common_UI_GTK_BuildersIterator_t iterator;
    //  GtkProgressBar* progress_bar_p = NULL;
  GtkStatusbar* statusbar_p = NULL;
  std::ostringstream converter;
  //ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, data_p->CBData->UIState->lock);
  Stream_IStreamControlBase* stream_p = NULL, *stream_2 = NULL;
  Stream_Module_t* module_p = NULL;
  bool result_2 = false;
  guint event_source_id;

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  const Stream_AVSave_DirectShow_SessionData* directshow_session_data_p = NULL;
  const Stream_AVSave_MediaFoundation_SessionData* mediafoundation_session_data_p =
    NULL;
  switch (thread_data_p->CBData->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (thread_data_p->CBData);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      ACE_ASSERT (directshow_cb_data_p->videoStream);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (thread_data_p->CBData);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      ACE_ASSERT (mediafoundation_cb_data_p->videoStream);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  thread_data_p->CBData->mediaFramework));
      goto error;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (thread_data_p->CBData);
  ACE_ASSERT (cb_data_p->configuration);
  ACE_ASSERT (cb_data_p->audioStream);
  ACE_ASSERT (cb_data_p->videoStream);

  const Stream_AVSave_ALSA_V4L_SessionData* session_data_p = NULL;
#endif // ACE_WIN32 || ACE_WIN64

  iterator =
    thread_data_p->CBData->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != thread_data_p->CBData->UIState->builders.end ());

  // retrieve progress bar handle
//  gdk_threads_enter ();
//    progress_bar_p =
//      GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
//                                                ACE_TEXT_ALWAYS_CHAR (TEST_USTREAM_UI_GTK_PROGRESSBAR_NAME)));
//    ACE_ASSERT (progress_bar_p);

  // generate context id
  statusbar_p =
    GTK_STATUSBAR (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_STATUSBAR_NAME)));
  ACE_ASSERT (statusbar_p);

//  gdk_threads_leave ();

  converter.clear ();
  converter.str (ACE_TEXT_ALWAYS_CHAR (""));
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (thread_data_p->CBData->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      if (!directshow_cb_data_p->audioStream->initialize (directshow_cb_data_p->configuration->audioStreamConfiguration))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize stream, aborting\n")));
        goto error;
      } // end IF
      if (!directshow_cb_data_p->videoStream->initialize (directshow_cb_data_p->configuration->videoStreamConfiguration))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize stream, aborting\n")));
        goto error;
      } // end IF
      stream_p = directshow_cb_data_p->videoStream;
      stream_2 = directshow_cb_data_p->audioStream;
      directshow_session_data_p =
        &directshow_cb_data_p->videoStream->getR_2 ();
      // *TODO*: this is too early; the session id is generated/incremented in Stream_Base::start() !
      directshow_cb_data_p->progressData.sessionId =
        directshow_session_data_p->sessionId;
      converter << directshow_session_data_p->sessionId;

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      if (!mediafoundation_cb_data_p->audioStream->initialize (mediafoundation_cb_data_p->configuration->audioStreamConfiguration))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize stream, aborting\n")));
        goto error;
      } // end IF
      if (!mediafoundation_cb_data_p->videoStream->initialize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize stream, aborting\n")));
        goto error;
      } // end IF

      stream_p = mediafoundation_cb_data_p->videoStream;
      mediafoundation_session_data_p =
        &mediafoundation_cb_data_p->videoStream->getR_2 ();
      // *TODO*: this is too early; the session id is generated/incremented in Stream_Base::start() !
      mediafoundation_cb_data_p->progressData.sessionId =
        mediafoundation_session_data_p->sessionId;
      converter << mediafoundation_session_data_p->sessionId;

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  thread_data_p->CBData->mediaFramework));
      goto error;
    }
  } // end SWITCH
#else
  if (!cb_data_p->audioStream->initialize (cb_data_p->configuration->audioStreamConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_AVSave_ALSA_Stream::initialize(), aborting\n")));
    goto error;
  } // end IF
  if (!cb_data_p->videoStream->initialize (cb_data_p->configuration->videoStreamConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_AVSave_V4L_Stream::initialize(), aborting\n")));
    goto error;
  } // end IF

  stream_p = cb_data_p->videoStream;
  stream_2 = cb_data_p->audioStream;
  session_data_p = &cb_data_p->videoStream->getR_2 ();
  // *TODO*: this is too early; the session id is generated/incremented in Stream_Base::start() !
  cb_data_p->progressData.sessionId = session_data_p->sessionId;
  converter << session_data_p->sessionId;

//  module_p =
//    const_cast<Stream_Module_t*> (cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING),
//                                                                false,  // do not sanitize module names
//                                                                false)); // do not recurse upstream
//  module_2 =
//    const_cast<Stream_Module_t*> (cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING),
//                                                                false,  // do not sanitize module names
//                                                                false)); // do not recurse upstream
#endif // ACE_WIN32 || ACE_WIN64

  // generate context id
#if GTK_CHECK_VERSION (3,6,0)
#else
  gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
  thread_data_p->CBData->UIState->contextIds.insert (std::make_pair (COMMON_UI_GTK_STATUSCONTEXT_INFORMATION,
                                                                     gtk_statusbar_get_context_id (statusbar_p,
                                                                                                   converter.str ().c_str ())));
#if GTK_CHECK_VERSION (3,6,0)
#else
  gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)

  ACE_ASSERT (stream_p && stream_2);
  stream_p->start ();
  stream_2->start ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (thread_data_p->CBData->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      module_p =
        const_cast<Stream_Module_t*> (directshow_cb_data_p->videoStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      directshow_cb_data_p->dispatch =
        dynamic_cast<Common_IDispatch*> (module_p->writer ());
      ACE_ASSERT (directshow_cb_data_p->dispatch);
      module_p =
        const_cast<Stream_Module_t*> (directshow_cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      directshow_cb_data_p->dispatch_2 = dynamic_cast<Common_IDispatch*> (module_p->writer ());
      ACE_ASSERT (directshow_cb_data_p->dispatch_2);

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      module_p =
        const_cast<Stream_Module_t*> (mediafoundation_cb_data_p->videoStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      mediafoundation_cb_data_p->dispatch =
        dynamic_cast<Common_IDispatch*> (module_p->writer ());
      ACE_ASSERT (mediafoundation_cb_data_p->dispatch);
      module_p =
        const_cast<Stream_Module_t*> (mediafoundation_cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      mediafoundation_cb_data_p->dispatch_2 = dynamic_cast<Common_IDispatch*> (module_p->writer ());
      ACE_ASSERT (mediafoundation_cb_data_p->dispatch_2);

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  thread_data_p->CBData->mediaFramework));
      goto error;
    }
  } // end SWITCH
#else
  module_p =
    const_cast<Stream_Module_t*> (cb_data_p->videoStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING)));
  ACE_ASSERT (module_p);
  cb_data_p->dispatch = dynamic_cast<Common_IDispatch*> (module_p->writer ());
  ACE_ASSERT (cb_data_p->dispatch);
  module_p =
    const_cast<Stream_Module_t*> (cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING)));
  ACE_ASSERT (module_p);
  cb_data_p->dispatch_2 = dynamic_cast<Common_IDispatch*> (module_p->writer ());
  ACE_ASSERT (cb_data_p->dispatch_2);
#endif // ACE_WIN32 || ACE_WIN64

  stream_p->wait (true, false, false);
  stream_2->wait (true, false, false);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (thread_data_p->CBData->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      module_p =
        const_cast<Stream_Module_t*> (directshow_cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      result_2 = directshow_cb_data_p->audioStream->remove (module_p,
                                                            true,
                                                            true);
      ACE_ASSERT (result_2);
      result_2 = directshow_cb_data_p->videoStream->remove (module_p,
                                                            true,
                                                            true);
      ACE_ASSERT (result_2);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      module_p =
        const_cast<Stream_Module_t*> (mediafoundation_cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING)));
      ACE_ASSERT (module_p);
      result_2 = mediafoundation_cb_data_p->audioStream->remove (module_p,
                                                                 true,
                                                                 true);
      ACE_ASSERT (result_2);
      result_2 = mediafoundation_cb_data_p->videoStream->remove (module_p,
                                                                 true,
                                                                 true);
      ACE_ASSERT (result_2);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  thread_data_p->CBData->mediaFramework));
      goto error;
    }
  } // end SWITCH

  result = 0;
#else
  module_p =
    const_cast<Stream_Module_t*> (cb_data_p->audioStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING)));
  ACE_ASSERT (module_p);
  result_2 = cb_data_p->audioStream->remove (module_p,
                                             true,
                                             true);
  ACE_ASSERT (result_2);
  result_2 = cb_data_p->videoStream->remove (module_p,
                                             true,
                                             true);
  ACE_ASSERT (result_2);

  result = NULL;
#endif // ACE_WIN32 || ACE_WIN64

  goto continue_;

error:
  event_source_id = g_idle_add (idle_session_end_cb,
                                thread_data_p->CBData);
  if (event_source_id == 0)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to g_idle_add(idle_session_end_cb): \"%m\", continuing\n")));
  else
    thread_data_p->CBData->UIState->eventSourceIds.insert (event_source_id);

continue_:
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, thread_data_p->CBData->UIState->lock, -1);
#else
  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, thread_data_p->CBData->UIState->lock, std::numeric_limits<void*>::max ());
#endif // ACE_WIN32 || ACE_WIN64
    thread_data_p->CBData->progressData.completedActions.insert (thread_data_p->eventSourceId);
  } // end lock scope

  thread_data_p->CBData->dispatch = NULL;
  if (unlikely (!g_source_remove (thread_data_p->CBData->eventSourceId)))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to g_source_remove(%u), continuing\n"),
                thread_data_p->CBData->eventSourceId));
  thread_data_p->CBData->eventSourceId = 0;

  // clean up
  delete thread_data_p; thread_data_p = NULL;

  return result;
}

/////////////////////////////////////////

gboolean
idle_initialize_UI_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_initialize_UI_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  std::string audio_device_identifier_string;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_ui_cb_data_p = NULL;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_ui_cb_data_p =
    NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_modulehandler_configuration_iterator;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_modulehandler_configuration_iterator_2;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_modulehandler_configuration_iterator;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_modulehandler_configuration_iterator_2;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      // sanity check(s)
      directshow_ui_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (userData_in);
      ACE_ASSERT (directshow_ui_cb_data_p);
      directshow_modulehandler_configuration_iterator =
        directshow_ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_modulehandler_configuration_iterator != directshow_ui_cb_data_p->configuration->audioStreamConfiguration.end ());
      directshow_modulehandler_configuration_iterator_2 =
        directshow_ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_modulehandler_configuration_iterator_2 != directshow_ui_cb_data_p->configuration->videoStreamConfiguration.end ());


      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      // sanity check(s)
      mediafoundation_ui_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (userData_in);
      ACE_ASSERT (mediafoundation_ui_cb_data_p);
      mediafoundation_modulehandler_configuration_iterator =
        mediafoundation_ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_modulehandler_configuration_iterator != mediafoundation_ui_cb_data_p->configuration->audioStreamConfiguration.end ());
      mediafoundation_modulehandler_configuration_iterator_2 =
        mediafoundation_ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_modulehandler_configuration_iterator_2 != mediafoundation_ui_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), aborting\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  // sanity check(s)
  struct Stream_AVSave_ALSA_V4L_UI_CBData* data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T modulehandler_configuration_iterator =
    data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (modulehandler_configuration_iterator != data_p->configuration->audioStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T modulehandler_configuration_iterator_2 =
    data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (modulehandler_configuration_iterator_2 != data_p->configuration->videoStreamConfiguration.end ());

  audio_device_identifier_string =
    (*modulehandler_configuration_iterator).second.second->deviceIdentifier.identifier;
#endif // ACE_WIN32 || ACE_WIN64

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  enum Stream_Device_Capturer capturer_e = STREAM_DEVICE_CAPTURER_INVALID;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      capturer_e =
        directshow_ui_cb_data_p->configuration->audioStreamConfiguration.configuration_->capturer;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      capturer_e =
        mediafoundation_ui_cb_data_p->configuration->audioStreamConfiguration.configuration_->capturer;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), aborting\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#endif // ACE_WIN32 || ACE_WIN64

  // step1: initialize dialog window(s)
  GtkWidget* dialog_p =
    GTK_WIDGET (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_MAIN_NAME)));
  ACE_ASSERT (dialog_p);
  //  GtkWidget* image_icon_p = gtk_image_new_from_file (path.c_str ());
  //  ACE_ASSERT (image_icon_p);
  //  gtk_window_set_icon (GTK_WINDOW (dialog_p),
  //                       gtk_image_get_pixbuf (GTK_IMAGE (image_icon_p)));
  //GdkWindow* dialog_window_p = gtk_widget_get_window (dialog_p);
  //gtk_window4096_set_title (,
  //                      caption.c_str ());

  GtkWidget* about_dialog_p =
    GTK_WIDGET (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
  ACE_ASSERT (about_dialog_p);

  GtkSpinButton* spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_AUDIO_MESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             std::numeric_limits<ACE_UINT32>::max ());
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_VIDEO_MESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             std::numeric_limits<ACE_UINT32>::max ());
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             std::numeric_limits<ACE_UINT32>::max ());

  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             static_cast<gdouble> (std::numeric_limits<ACE_UINT64>::max ()));

  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_AUDIO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
  gint sort_column_id = 1; // device
  GtkSortType sort_order = GTK_SORT_DESCENDING;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (capturer_e == STREAM_DEVICE_CAPTURER_WAVEIN)
  {
    sort_column_id = 2; // card
    sort_order = GTK_SORT_ASCENDING;
  } // end IF
#endif // ACE_WIN32 || ACE_WIN64
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        sort_column_id, sort_order);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (!load_audio_capture_devices (list_store_p,
                                   capturer_e))
#else
  if (!load_audio_capture_devices (list_store_p,
                                   audio_device_identifier_string))
#endif // ACE_WIN32 || ACE_WIN64
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_audio_capture_devices(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_AUDIO_SOURCE_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkCellRenderer* cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              TRUE);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_DESCENDING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (!load_video_capture_devices (ui_cb_data_base_p->mediaFramework,
                                   list_store_p))
#else
  if (!load_video_capture_devices (list_store_p))
#endif
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_video_capture_devices(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              TRUE);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  GtkEntry* entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_SAVE_NAME)));
  ACE_ASSERT (entry_p);
  GtkFileChooserButton* file_chooser_button_p =
    GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
  ACE_ASSERT (file_chooser_button_p);
  //GtkFileChooserDialog* file_chooser_dialog_p =
  //  GTK_FILE_CHOOSER_DIALOG (gtk_builder_get_object ((*iterator).second.second,
  //                                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERDIALOG_SAVE_NAME)));
  //ACE_ASSERT (file_chooser_dialog_p);
  GtkFileFilter* file_filter_p =
    GTK_FILE_FILTER (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILEFILTER_AVI_NAME)));
  ACE_ASSERT (file_filter_p);
  gtk_file_filter_add_mime_type (file_filter_p,
                                 ACE_TEXT_ALWAYS_CHAR ("application/x-troff-msvideo"));
  gtk_file_filter_add_mime_type (file_filter_p,
                                 ACE_TEXT_ALWAYS_CHAR ("video/avi"));
  gtk_file_filter_add_mime_type (file_filter_p,
                                 ACE_TEXT_ALWAYS_CHAR ("video/msvideo"));
  gtk_file_filter_add_mime_type (file_filter_p,
                                 ACE_TEXT_ALWAYS_CHAR ("video/x-msvideo"));
  gtk_file_filter_add_pattern (file_filter_p,
                               ACE_TEXT_ALWAYS_CHAR ("*.avi"));
  gtk_file_filter_set_name (file_filter_p,
                            ACE_TEXT_ALWAYS_CHAR ("AVI files"));
  Common_Image_Resolution_t resolution_s;
  unsigned int framerate_i = 0;
  std::string filename_string;
  bool is_display_b = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID format_s = GUID_NULL;
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_2; // analyzer
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_3; // window
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_4; // video resize
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator_2;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator_2 =
        directshow_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator_2 != directshow_cb_data_p->configuration->audioStreamConfiguration.end ());
      directshow_stream_iterator_3 =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator_3 != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      directshow_stream_iterator_4 =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator_4 != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());

      format_s =
        directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.subtype;
      resolution_s =
        Stream_MediaFramework_DirectShow_Tools::toResolution (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      framerate_i =
        static_cast<unsigned int> (std::round (Stream_MediaFramework_DirectShow_Tools::toFramerate (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video)));
      
      is_display_b =
        !(*directshow_modulehandler_configuration_iterator_2).second.second->display.device.empty ();
      filename_string =
        (*directshow_modulehandler_configuration_iterator_2).second.second->targetFileName;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      mediafoundation_stream_iterator_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_MEDIAFOUNDATION_DEFAULT_NAME_STRING));
      ACE_ASSERT (mediafoundation_stream_iterator_2 != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());

      format_s =
        Stream_MediaFramework_MediaFoundation_Tools::toFormat (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      resolution_s =
        Stream_MediaFramework_MediaFoundation_Tools::toResolution (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      framerate_i =
        Stream_MediaFramework_MediaFoundation_Tools::toFramerate (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      filename_string =
        (*mediafoundation_stream_iterator).second.second->targetFileName;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING)); // resize --> display
  ACE_ASSERT (iterator_3 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_4 =
    ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING));
  ACE_ASSERT (iterator_4 != ui_cb_data_p->configuration->audioStreamConfiguration.end ());

  resolution_s.width =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.width;
  resolution_s.height =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.height;
  framerate_i =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.frameRate.numerator;
  ACE_ASSERT (ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.frameRate.denominator == 1);
  is_display_b = !(*iterator_2).second.second->display.device.empty ();
  filename_string = (*iterator_2).second.second->targetFileName;
#endif // ACE_WIN32 || ACE_WIN64
  gtk_entry_set_text (entry_p,
                      (filename_string.empty () ? ACE_TEXT_ALWAYS_CHAR ("")
                                                : ACE_TEXT_ALWAYS_CHAR (ACE::basename (filename_string.c_str (), ACE_DIRECTORY_SEPARATOR_CHAR))));
  std::string file_uri =
    ACE_TEXT_ALWAYS_CHAR ("file://") +
    (filename_string.empty () ? Common_File_Tools::getTempDirectory () : filename_string);
  if (!gtk_file_chooser_set_current_folder_uri (GTK_FILE_CHOOSER (file_chooser_button_p),
                                                file_uri.c_str ()))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_file_chooser_set_current_folder_uri (\"%s\"): \"%s\", aborting\n"),
                ACE_TEXT (file_uri.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_DESCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p),
                              cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (list_store_p);
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_ASCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (list_store_p);
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_DESCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_SAVE_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_toggle_button_set_active (toggle_button_p,
                                !filename_string.empty ());

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_SAVE_NAME)));
  ACE_ASSERT (list_store_p);
  if (!load_save_formats (list_store_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_save_formats(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        0, GTK_SORT_ASCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_SAVE_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p),
                              cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p),
                                  cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_DISPLAY_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_toggle_button_set_active (toggle_button_p,
                                is_display_b);

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_ADAPTER_NAME)));
  ACE_ASSERT (list_store_p);
  if (!load_display_adapters (list_store_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_display_adapters(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_DESCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_ADAPTER_NAME)));
  ACE_ASSERT (combo_box_p);
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_DISPLAY_NAME)));
  ACE_ASSERT (list_store_p);
  if (!load_display_devices (list_store_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_display_devices(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_tree_sortable_set_sort_column_id (GTK_TREE_SORTABLE (list_store_p),
                                        1, GTK_SORT_DESCENDING);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_DISPLAY_NAME)));
  ACE_ASSERT (combo_box_p);
  //gtk_combo_box_set_model (combo_box_p,
  //                         GTK_TREE_MODEL (list_store_p));
  cell_renderer_p = gtk_cell_renderer_text_new ();
  if (!cell_renderer_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to gtk_cell_renderer_text_new(), aborting\n")));
    return G_SOURCE_REMOVE;
  } // end IF
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                              true);
  // *NOTE*: cell_renderer_p does not need to be g_object_unref()ed because it
  //         is GInitiallyUnowned and the floating reference has been
  //         passed to combo_box_p by the gtk_cell_layout_pack_start() call
  gtk_cell_layout_set_attributes (GTK_CELL_LAYOUT (combo_box_p), cell_renderer_p,
                                  ACE_TEXT_ALWAYS_CHAR ("text"), 0,
                                  NULL);

  toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_FULLSCREEN_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_toggle_button_set_active (toggle_button_p,
                                false);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    { ACE_ASSERT (directshow_cb_data_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      //buffer_size_i =
      //  directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->allocatorConfiguration->defaultBufferSize;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    { ACE_ASSERT (mediafoundation_cb_data_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      //buffer_size_i =
      //  mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->allocatorConfiguration->defaultBufferSize;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  ACE_ASSERT (ui_cb_data_p);
  ACE_ASSERT (ui_cb_data_p->configuration);

//  buffer_size_i =
//    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->allocatorConfiguration->defaultBufferSize;
#endif // ACE_WIN32 || ACE_WIN64

  GtkProgressBar* progress_bar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progress_bar_p);
  gint width, height;
  gtk_widget_get_size_request (GTK_WIDGET (progress_bar_p), &width, &height);
  gtk_progress_bar_set_pulse_step (progress_bar_p,
                                   1.0 / static_cast<double> (width));
  gtk_progress_bar_set_text (progress_bar_p,
                             ACE_TEXT_ALWAYS_CHAR (""));

  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_VIDEO_NAME)));
  ACE_ASSERT (drawing_area_p);
  GtkDrawingArea* drawing_area_2 =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_AUDIO_NAME)));
  ACE_ASSERT (drawing_area_2);

  // step5: initialize updates
  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, ui_cb_data_base_p->UIState->lock, G_SOURCE_REMOVE);
    // schedule asynchronous updates of the log views
    guint event_source_id =
//        g_timeout_add_seconds (1,
//                               idle_update_log_display_cb,
//                               userData_in);
//    if (event_source_id > 0)
//      ui_cb_data_base_p->UIState->eventSourceIds.insert (event_source_id);
//    else
//    {
//      ACE_DEBUG ((LM_ERROR,
//                  ACE_TEXT ("failed to g_timeout_add_seconds(): \"%m\", aborting\n")));
//      return G_SOURCE_REMOVE;
//    } // end ELSE
//    // schedule asynchronous updates of the info view
//    event_source_id =
      g_timeout_add (COMMON_UI_REFRESH_DEFAULT_WIDGET_MS,
                     idle_update_info_display_cb,
                     userData_in);
    if (event_source_id > 0)
      ui_cb_data_base_p->UIState->eventSourceIds.insert (event_source_id);
    else
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to g_timeout_add(): \"%m\", aborting\n")));
      return G_SOURCE_REMOVE;
    } // end ELSE
  } // end lock scope

  // step6: disable some functions ?
  GtkButton* button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_CUT_NAME)));
  ACE_ASSERT (button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (button_p),
                            FALSE);

  // step2: (auto-)connect signals/slots
  gtk_builder_connect_signals ((*iterator).second.second,
                               ui_cb_data_base_p);

  // step6a: connect default signals
  gulong result_2 =
    g_signal_connect (dialog_p,
                      ACE_TEXT_ALWAYS_CHAR ("destroy"),
                      G_CALLBACK (gtk_widget_destroyed),
                      NULL);
  ACE_ASSERT (result_2);

  result_2 = g_signal_connect_swapped (G_OBJECT (about_dialog_p),
                                       ACE_TEXT_ALWAYS_CHAR ("response"),
                                       G_CALLBACK (gtk_widget_hide),
                                       about_dialog_p);
  ACE_ASSERT (result_2);

  // set defaults
  //file_chooser_button_p =
  //  GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
  //                                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
  ACE_ASSERT (file_chooser_button_p);
  gboolean result =
    gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (file_chooser_button_p),
                                         Common_File_Tools::directory (filename_string).c_str ());
  if (!result)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_file_chooser_set_current_folder(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (Common_File_Tools::directory (filename_string).c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  //   // step8: use correct screen
  //   if (parentWidget_in)
  //     gtk_window_set_screen (GTK_WINDOW (dialog_p),
  //                            gtk_widget_get_screen (const_cast<GtkWidget*> (//parentWidget_in)));

  // step9: draw main dialog
  gtk_widget_show_all (dialog_p);

  // step10: retrieve canvas coordinates, window handle and pixel buffer
  GtkAllocation allocation, allocation_2;
  ACE_OS::memset (&allocation, 0, sizeof (GtkAllocation));
  ACE_OS::memset (&allocation_2, 0, sizeof (GtkAllocation));
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
                             &allocation);
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_2),
                             &allocation_2);
  GdkWindow* window_p = gtk_widget_get_window (GTK_WIDGET (drawing_area_p)); // video
  GdkWindow* window_2 = gtk_widget_get_window (GTK_WIDGET (drawing_area_2)); // audio
  ACE_ASSERT (window_p && window_2);
  ui_cb_data_base_p->spectrumAnalyzerCBData.window = window_2;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    { ACE_ASSERT (!(*directshow_stream_iterator_3).second.second->window.gdk_window);
      (*directshow_stream_iterator_3).second.second->window.gdk_window =
        window_p;
      (*directshow_stream_iterator_3).second.second->window.type = Common_UI_Window::TYPE_GTK;

      ACE_ASSERT (!(*directshow_stream_iterator_2).second.second->spectrumAnalyzerConfiguration->window);
      (*directshow_stream_iterator_2).second.second->spectrumAnalyzerConfiguration->window =
        window_2;
      //(*directshow_stream_iterator_2).second.second->window.type = Common_UI_Window::TYPE_GTK;

      Common_Image_Resolution_t resolution_s;
      resolution_s.cx = allocation.width;
      resolution_s.cy = allocation.height;
      //Stream_MediaFramework_DirectShow_Tools::setResolution (resolution_s,
      //                                                       (*directshow_stream_iterator).second.second->outputFormat);
      Stream_MediaFramework_DirectShow_Tools::setResolution (resolution_s,
                                                             (*directshow_stream_iterator_4).second.second->outputFormat);

      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("drawing area video handle: %@; size: %dx%d; audio handle: %@; size: %dx%d\n"),
                  window_p, allocation.width, allocation.height,
                  window_2, allocation_2.width, allocation_2.height));
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    { ACE_ASSERT (!(*mediafoundation_stream_iterator).second.second->window.gdk_window);
      (*mediafoundation_stream_iterator).second.second->window.gdk_window =
        window_p;
      (*mediafoundation_stream_iterator).second.second->window.type = Common_UI_Window::TYPE_GTK;

      HRESULT result_3 =
        MFSetAttributeSize ((*mediafoundation_stream_iterator).second.second->outputFormat,
                            MF_MT_FRAME_SIZE,
                            allocation.width, allocation.height);
      ACE_ASSERT (SUCCEEDED (result_3));
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->window.gdk_window = window_p;
  (*iterator_2).second.second->window.type = Common_UI_Window::TYPE_GTK;
  (*iterator_4).second.second->spectrumAnalyzerConfiguration->window = window_2;
  //(*iterator_4).second.second->window.type = Common_UI_Window::TYPE_GTK;

  (*iterator_3).second.second->outputFormat.video.format.height =
    static_cast<__u32> (allocation.height);
  (*iterator_3).second.second->outputFormat.video.format.width =
    static_cast<__u32> (allocation.width);
#endif // ACE_WIN32 || ACE_WIN64

#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  g_value_init (&value, G_TYPE_STRING);

  // step11: select default capture source (if any)
  //         --> populate the options comboboxes
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_AUDIO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
  gint n_rows =
    gtk_tree_model_iter_n_children (GTK_TREE_MODEL (list_store_p), NULL);
  if (n_rows)
  {
    combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_AUDIO_SOURCE_NAME)));
    ACE_ASSERT (combo_box_p);
    gtk_widget_set_sensitive (GTK_WIDGET (combo_box_p), TRUE);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
    switch (ui_cb_data_base_p->mediaFramework)
    {
      case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      { ACE_ASSERT ((*directshow_modulehandler_configuration_iterator).second.second->deviceIdentifier.identifierDiscriminator == Stream_Device_Identifier::GUID);
        audio_device_identifier_string =
          Common_OS_Tools::GUIDToString ((*directshow_modulehandler_configuration_iterator).second.second->deviceIdentifier.identifier._guid);
        g_value_set_string (&value,
                            audio_device_identifier_string.c_str ());
        break;
      }
      case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      { ACE_ASSERT ((*mediafoundation_modulehandler_configuration_iterator).second.second->deviceIdentifier.identifierDiscriminator == Stream_Device_Identifier::GUID);
        audio_device_identifier_string =
          Common_OS_Tools::GUIDToString ((*mediafoundation_modulehandler_configuration_iterator).second.second->deviceIdentifier.identifier._guid);
        g_value_set_string (&value,
                            audio_device_identifier_string.c_str ());
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                    ui_cb_data_base_p->mediaFramework));
        return G_SOURCE_REMOVE;
      }
    } // end SWITCH
#else
    g_value_set_string (&value,
                        audio_device_identifier_string.c_str ());
#endif // ACE_WIN32 || ACE_WIN64
    Common_UI_GTK_Tools::selectValue (combo_box_p,
                                      value,
                                      1);
  } // end IF

  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
  n_rows =
    gtk_tree_model_iter_n_children (GTK_TREE_MODEL (list_store_p), NULL);
  if (n_rows)
  {
    combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_SOURCE_NAME)));
    ACE_ASSERT (combo_box_p);
    gtk_widget_set_sensitive (GTK_WIDGET (combo_box_p), TRUE);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
    switch (ui_cb_data_base_p->mediaFramework)
    {
      case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      { ACE_ASSERT ((*directshow_modulehandler_configuration_iterator_2).second.second->deviceIdentifier.identifierDiscriminator == Stream_Device_Identifier::STRING);
        g_value_set_string (&value,
                            (*directshow_modulehandler_configuration_iterator_2).second.second->deviceIdentifier.identifier._string);
        break;
      }
      case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      { ACE_ASSERT ((*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifierDiscriminator == Stream_Device_Identifier::STRING);
        g_value_set_string (&value,
                            (*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifier._string);
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                    ui_cb_data_base_p->mediaFramework));
        return G_SOURCE_REMOVE;
      }
    } // end SWITCH
#else
    g_value_set_string (&value,
                        (*iterator_2).second.second->deviceIdentifier.identifier.c_str ());
#endif // ACE_WIN32 || ACE_WIN64
    Common_UI_GTK_Tools::selectValue (combo_box_p,
                                      value,
                                      1);
  } // end IF

  // select default capture format
  std::ostringstream converter;
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (combo_box_p);
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);
  g_value_unset (&value);
  g_value_init (&value, G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  g_value_set_string (&value,
                      Common_OS_Tools::GUIDToString (format_s).c_str ());
#else
  converter.str (ACE_TEXT_ALWAYS_CHAR (""));
  converter << ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.pixelformat;
  g_value_set_string (&value,
                      converter.str ().c_str ());
#endif // ACE_WIN32 || ACE_WIN64
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    1);

  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (combo_box_p);
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (list_store_p);
  g_value_unset (&value);
  g_value_init (&value, G_TYPE_STRING);
  converter.str (ACE_TEXT_ALWAYS_CHAR (""));
  converter.clear ();
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  converter << resolution_s.cx;
#else
  converter << resolution_s.width;
#endif // ACE_WIN32 || ACE_WIN64
  converter << ACE_TEXT_ALWAYS_CHAR (" x ");
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  converter << resolution_s.cy;
#else
  converter << resolution_s.height;
#endif // ACE_WIN32 || ACE_WIN64
  g_value_set_string (&value,
                      converter.str ().c_str ());
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    0);

  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (combo_box_p);
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (list_store_p);
  g_value_unset (&value);
  g_value_init (&value, G_TYPE_STRING);
  converter.str (ACE_TEXT_ALWAYS_CHAR (""));
  converter.clear ();
  converter << (double)framerate_i / (double)1.0;
  std::string framerate_string = converter.str ();
  g_value_set_string (&value,
                      framerate_string.c_str ());
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    0);
  g_value_unset (&value);

  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_SAVE_NAME)));
  ACE_ASSERT (combo_box_p);
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_SAVE_NAME)));
  ACE_ASSERT (list_store_p);
  g_value_unset (&value);
  g_value_init (&value, G_TYPE_STRING);
  std::string format_string =
    Common_String_Tools::toupper (Common_File_Tools::fileExtension (filename_string, false));
  g_value_set_string (&value,
                      format_string.c_str ());
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    0);
  g_value_unset (&value);

  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_DISPLAY_NAME)));
  ACE_ASSERT (combo_box_p);
  g_value_unset (&value);
  g_value_init (&value, G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      g_value_set_string (&value,
                          (*directshow_modulehandler_configuration_iterator_2).second.second->display.device.c_str ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      g_value_set_string (&value,
                          (*mediafoundation_stream_iterator).second.second->display.device.c_str ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  g_value_set_string (&value,
                      (*iterator_2).second.second->display.device.c_str ());
#endif // ACE_WIN32 || ACE_WIN64
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    1);

  return G_SOURCE_REMOVE;
}

gboolean
idle_finalize_UI_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_finalize_UI_cb"));

//  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
//    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

//  // sanity check(s)
//  ACE_ASSERT (ui_cb_data_base_p);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());

  // clean up
  int result = -1;
  if ((*iterator_2).second.second->deviceIdentifier.fileDescriptor != -1)
  {
    result = v4l2_close ((*iterator_2).second.second->deviceIdentifier.fileDescriptor);
    if (result == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to v4l2_close(%d): \"%m\", continuing\n"),
                  (*iterator_2).second.second->deviceIdentifier.fileDescriptor));
    (*iterator_2).second.second->deviceIdentifier.fileDescriptor = -1;
  } // end IF
#endif // ACE_WIN32 || ACE_WIN64

  // leave GTK
  gtk_main_quit ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  CoUninitialize ();
#endif // ACE_WIN32 || ACE_WIN64

  return G_SOURCE_REMOVE;
}

gboolean
idle_session_end_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_session_end_cb"));

  // sanity check(s)
  ACE_ASSERT (userData_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // synch access
  ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, ui_cb_data_p->UIState->lock, G_SOURCE_REMOVE);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_p->UIState->builders.end ());

  // *IMPORTANT NOTE*: there are two major reasons for being here that are not
  //                   mutually exclusive, so there could be a race:
  //                   - user pressed stop
  //                   - there was an asynchronous error on the stream
  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_RECORD_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_button_set_label (GTK_BUTTON (toggle_button_p),
                        GTK_STOCK_MEDIA_RECORD);
  if (gtk_toggle_button_get_active (toggle_button_p))
  {
    un_toggling_stream = true;
    gtk_toggle_button_set_active (toggle_button_p,
                                  FALSE);
  } // end IF
  GtkButton* button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_CUT_NAME)));
  ACE_ASSERT (button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (button_p), FALSE);
  button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_SNAPSHOT_NAME)));
  ACE_ASSERT (button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (button_p), FALSE);

  GtkFrame* frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_VIDEO_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), TRUE);
  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_SAVE_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), TRUE);
  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_DISPLAY_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), TRUE);

  GtkProgressBar* progressbar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progressbar_p);
  // *NOTE*: this disables "activity mode" (in Gtk2)
  gtk_progress_bar_set_fraction (progressbar_p, 0.0);
  gtk_progress_bar_set_text (progressbar_p, ACE_TEXT_ALWAYS_CHAR (""));
  gtk_widget_set_sensitive (GTK_WIDGET (progressbar_p), false);

  return G_SOURCE_REMOVE;
}

//gboolean
//idle_update_log_display_cb (gpointer userData_in)
//{
//  STREAM_TRACE (ACE_TEXT ("::idle_update_log_display_cb"));

//  struct Stream_AVSave_UI_CBData* ui_cb_data_p =
//    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

//  // sanity check(s)
//  ACE_ASSERT (ui_cb_data_p);
//  Common_UI_GTK_BuildersIterator_t iterator =
//    ui_cb_data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
//  ACE_ASSERT (iterator != ui_cb_data_p->UIState->builders.end ());

//  GtkTextView* view_p =
//      GTK_TEXT_VIEW (gtk_builder_get_object ((*iterator).second.second,
//                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TEXTVIEW_NAME)));
//  ACE_ASSERT (view_p);
//  GtkTextBuffer* buffer_p = gtk_text_view_get_buffer (view_p);
//  ACE_ASSERT (buffer_p);

//  GtkTextIter text_iterator;
//  gtk_text_buffer_get_end_iter (buffer_p,
//                                &text_iterator);

//  gchar* converted_text = NULL;
//  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, ui_cb_data_p->UIState->lock, G_SOURCE_REMOVE);
//    if (ui_cb_data_p->UIState->logStack.empty ())
//      return G_SOURCE_CONTINUE;

//    // step1: convert text
//    for (Common_MessageStackConstIterator_t iterator_2 = ui_cb_data_p->UIState->logStack.begin ();
//         iterator_2 != ui_cb_data_p->UIState->logStack.end ();
//         ++iterator_2)
//    {
//      converted_text = Common_UI_GTK_Tools::localeToUTF8 (*iterator_2);
//      if (!converted_text)
//      {
//        ACE_DEBUG ((LM_ERROR,
//                    ACE_TEXT ("failed to Common_UI_GTK_Tools::localeToUTF8(\"%s\"), aborting\n"),
//                    ACE_TEXT ((*iterator_2).c_str ())));
//        return G_SOURCE_REMOVE;
//      } // end IF

//      // step2: display text
//      gtk_text_buffer_insert (buffer_p,
//                              &text_iterator,
//                              converted_text,
//                              -1);

//      g_free (converted_text); converted_text = NULL;
//    } // end FOR
//    ui_cb_data_p->UIState->logStack.clear ();
//  } // end lock scope

//  // step3: scroll the view accordingly
////  // move the iterator to the beginning of line, so it doesn't scroll
////  // in horizontal direction
////  gtk_text_iter_set_line_offset (&text_iterator, 0);

////  // ...and place the mark at iter. The mark will stay there after insertion
////  // because it has "right" gravity
////  GtkTextMark* text_mark_p =
////      gtk_text_buffer_get_mark (buffer_p,
////                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SCROLLMARK_NAME));
//////  gtk_text_buffer_move_mark (buffer_p,
//////                             text_mark_p,
//////                             &text_iterator);

////  // scroll the mark onscreen
////  gtk_text_view_scroll_mark_onscreen (view_p,
////                                      text_mark_p);
//  GtkAdjustment* adjustment_p =
//      GTK_ADJUSTMENT (gtk_builder_get_object ((*iterator).second.second,
//                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ADJUSTMENT_NAME)));
//  ACE_ASSERT (adjustment_p);
//  gtk_adjustment_set_value (adjustment_p,
//                            gtk_adjustment_get_upper (adjustment_p));

//  return G_SOURCE_CONTINUE;
//}

gboolean
idle_update_info_display_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_update_info_display_cb"));

  // sanity check(s)
  ACE_ASSERT (userData_in);
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
      static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkSpinButton* spin_button_p = NULL;
  bool is_session_message = false;
  enum Stream_AVSave_UI_EventType* event_p = NULL;
  int result = -1;
  enum Stream_AVSave_UI_EventType event_e = STREAM_AV_UI_EVENT_INVALID;
  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, ui_cb_data_base_p->UIState->lock, G_SOURCE_REMOVE);
    for (Stream_AVSave_UI_EventsIterator_t iterator_2 (ui_cb_data_base_p->UIState->eventStack);
         iterator_2.next (event_p);
         iterator_2.advance ())
    { ACE_ASSERT (event_p);
      switch (*event_p)
      {
        case COMMON_UI_EVENT_STARTED:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_AUDIO_MESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_VIDEO_MESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);

          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_FINISHED:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_ABORT:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_STATISTIC:
        {
//#if defined (ACE_WIN32) || defined (ACE_WIN64)
//          spin_button_p =
//            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
//                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_CAPTUREDFRAMES_NAME)));
//          ACE_ASSERT (spin_button_p);
//          gtk_spin_button_set_value (spin_button_p,
//                                     static_cast<gdouble> (ui_cb_data_base_p->progressData.statistic.capturedFrames));
//#endif
//
//          spin_button_p =
//            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
//                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DROPPEDFRAMES_NAME)));
//          ACE_ASSERT (spin_button_p);
//          gtk_spin_button_set_value (spin_button_p,
//                                     static_cast<gdouble> (ui_cb_data_base_p->progressData.statistic.droppedFrames));

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_RESIZE:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          is_session_message = true;
          break;
        }
        case STREAM_AV_UI_EVENT_DATA_AUDIO:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p,
                                     static_cast<gdouble> (ui_cb_data_base_p->progressData.statistic.bytes));

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_AUDIO_MESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          break;
        }
        case STREAM_AV_UI_EVENT_DATA_VIDEO:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p,
                                     static_cast<gdouble> (ui_cb_data_base_p->progressData.statistic.bytes));

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_VIDEO_MESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("invalid/unknown event type (was: %d), continuing\n"),
                      event_e));
          break;
        }
      } // end SWITCH
      ACE_UNUSED_ARG (is_session_message);
      gtk_spin_button_spin (spin_button_p,
                            GTK_SPIN_STEP_FORWARD,
                            1.0);
      event_p = NULL;
    } // end FOR

    // clean up
    while (!ui_cb_data_base_p->UIState->eventStack.is_empty ())
    {
      result = ui_cb_data_base_p->UIState->eventStack.pop (event_e);
      if (result == -1)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to ACE_Unbounded_Stack::pop(): \"%m\", continuing\n")));
    } // end WHILE
  } // end lock scope

  return G_SOURCE_CONTINUE;
}

gboolean
idle_update_display_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_update_display_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_base_p->UIState);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());
  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_FULLSCREEN_NAME)));
  ACE_ASSERT (toggle_button_p);

  // trigger refresh of the 2D areas
  static GdkWindow* window_p = NULL;
  static GdkWindow* fullscreen_window_p = NULL;
  if (unlikely (!window_p || !fullscreen_window_p))
  {
    GtkDrawingArea* drawing_area_p =
      GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_VIDEO_NAME)));
    ACE_ASSERT (drawing_area_p);
    window_p = gtk_widget_get_window (GTK_WIDGET (drawing_area_p));
    ACE_ASSERT (window_p);

    GtkDrawingArea* drawing_area_2 =
      GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)));
    ACE_ASSERT (drawing_area_2);
    fullscreen_window_p = gtk_widget_get_window (GTK_WIDGET (drawing_area_2));
    ACE_ASSERT (fullscreen_window_p);
  } // end IF
  if (unlikely (!window_p || !fullscreen_window_p))
    goto continue_2; // not realized yet

  gdk_window_invalidate_rect (gtk_toggle_button_get_active (toggle_button_p) ? fullscreen_window_p : window_p,
                              NULL,   // whole window
                              FALSE); // invalidate children ?

continue_2:
  static GdkWindow* window_2 = NULL;
  if (unlikely (!window_2))
  {
    GtkDrawingArea* drawing_area_p =
      GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_AUDIO_NAME)));
    ACE_ASSERT (drawing_area_p);
    ui_cb_data_base_p->spectrumAnalyzerCBData.widget =
      GTK_WIDGET (drawing_area_p);
    window_2 =
      gtk_widget_get_window (ui_cb_data_base_p->spectrumAnalyzerCBData.widget);
    ACE_ASSERT (window_2);
    ui_cb_data_base_p->spectrumAnalyzerCBData.window = window_2;
  } // end IF
  if (unlikely (!window_2))
    return G_SOURCE_CONTINUE; // not realized yet

  gdk_window_invalidate_rect (window_2,
                              NULL,   // whole window
                              FALSE); // invalidate children ?

  return G_SOURCE_CONTINUE;
}

gboolean
idle_update_progress_cb (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::idle_update_progress_cb"));

  // sanity check(s)
  struct Stream_AVSave_ProgressData* data_p =
    static_cast<struct Stream_AVSave_ProgressData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->state);

  // synch access
  ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->state->lock, G_SOURCE_REMOVE);

  int result = -1;
  Common_UI_GTK_BuildersIterator_t iterator =
    data_p->state->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != data_p->state->builders.end ());

  ACE_THR_FUNC_RETURN exit_status;
  ACE_Thread_Manager* thread_manager_p = ACE_Thread_Manager::instance ();
  ACE_ASSERT (thread_manager_p);
  Common_UI_GTK_PendingActionsIterator_t iterator_2;
  for (Common_UI_GTK_CompletedActionsIterator_t iterator_3 = data_p->completedActions.begin ();
       iterator_3 != data_p->completedActions.end ();
       ++iterator_3)
  {
    iterator_2 = data_p->pendingActions.find (*iterator_3);
    ACE_ASSERT (iterator_2 != data_p->pendingActions.end ());
    ACE_thread_t thread_id = (*iterator_2).second.id ();
    result = thread_manager_p->join (thread_id, &exit_status);
    if (result == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_Thread_Manager::join(%d): \"%m\", continuing\n"),
                  thread_id));
    else
    {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("thread %u has joined (status was: %u)\n"),
                  thread_id,
                  exit_status));
#else
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("thread %u has joined (status was: 0x%@)\n"),
                  thread_id,
                  exit_status));
#endif // ACE_WIN32 || ACE_WIN64
    } // end ELSE

    data_p->state->eventSourceIds.erase (*iterator_3);
    data_p->pendingActions.erase (iterator_2);
  } // end FOR
  data_p->completedActions.clear ();

  bool done = false;
  if (data_p->pendingActions.empty ())
  {
    //if (data_p->cursorType != GDK_LAST_CURSOR)
    //{
    //  GdkCursor* cursor_p = gdk_cursor_new (data_p->cursorType);
    //  if (!cursor_p)
    //  {
    //    ACE_DEBUG ((LM_ERROR,
    //                ACE_TEXT ("failed to gdk_cursor_new(%d): \"%m\", continuing\n"),
    //                data_p->cursorType));
    //    return G_SOURCE_REMOVE;
    //  } // end IF
    //  GtkWindow* window_p =
    //    GTK_WINDOW (gtk_builder_get_object ((*iterator).second.second,
    //                                        ACE_TEXT_ALWAYS_CHAR (IRC_CLIENT_GUI_GTK_WINDOW_MAIN)));
    //  ACE_ASSERT (window_p);
    //  GdkWindow* window_2 = gtk_widget_get_window (GTK_WIDGET (window_p));
    //  ACE_ASSERT (window_2);
    //  gdk_window_set_cursor (window_2, cursor_p);
    //  data_p->cursorType = GDK_LAST_CURSOR;
    //} // end IF

    done = true;
  } // end IF

  ACE_Time_Value now = ACE_OS::gettimeofday ();
  ACE_Time_Value elapsed_time = now - data_p->timeStamp;
  data_p->timeStamp = now;
  unsigned long milliseconds_i = elapsed_time.msec ();
  ACE_UINT64 delta_audio_frames =
    data_p->statistic.audioFrames - data_p->lastStatistic.audioFrames;
  ACE_UINT32 delta_video_frames =
    data_p->statistic.totalFrames - data_p->lastStatistic.totalFrames;
  data_p->lastStatistic = data_p->statistic;
  unsigned int audio_frames_per_second =
    static_cast<unsigned int> ((1000.0F / (float)milliseconds_i) * (float)delta_audio_frames);
  unsigned int video_frames_per_second =
    static_cast<unsigned int> ((1000.0F / (float)milliseconds_i) * (float)delta_video_frames);

  std::ostringstream converter;
  converter << audio_frames_per_second;
  converter << ACE_TEXT_ALWAYS_CHAR (" / ");
  converter << video_frames_per_second;
  converter << ACE_TEXT_ALWAYS_CHAR (" fps");

  GtkProgressBar* progress_bar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progress_bar_p);
  gtk_progress_bar_set_text (progress_bar_p,
                             (done ? ACE_TEXT_ALWAYS_CHAR ("")
                                   : converter.str ().c_str ()));
  gtk_progress_bar_pulse (progress_bar_p);

  // reschedule ?
  return (done ? G_SOURCE_REMOVE : G_SOURCE_CONTINUE);
}

//gboolean
//idle_update_video_display_cb (gpointer userData_in)
//{
//  STREAM_TRACE (ACE_TEXT ("::idle_update_video_display_cb"));

//  // sanity check(s)
//  ACE_ASSERT (userData_in);

//  struct Stream_AVSave_UI_CBData* ui_cb_data_p =
//    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

//  Common_UI_GTK_BuildersIterator_t iterator =
//    ui_cb_data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
//  // sanity check(s)
//  ACE_ASSERT (iterator != ui_cb_data_p->UIState->builders.end ());

//  GtkDrawingArea* drawing_area_p =
//    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
//                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME)));
//  ACE_ASSERT (drawing_area_p);

//  gdk_window_invalidate_rect (gtk_widget_get_window (GTK_WIDGET (drawing_area_p)),
//                              NULL,
//                              false);

//  return G_SOURCE_REMOVE;
//}

//////////////////////////////////////////

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
void
togglebutton_record_toggled_cb (GtkToggleButton* toggleButton_in,
                                gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::toggleaction_record_toggled_cb"));

  // handle untoggle --> PLAY
  if (un_toggling_stream)
  {
    un_toggling_stream = false;
    return; // done
  } // end IF

  bool is_active_b = gtk_toggle_button_get_active (toggleButton_in);

  // --> user pressed play/pause/stop

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  Stream_IStreamControlBase* stream_p = NULL, *stream_2 = NULL;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_2;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_p = directshow_cb_data_p->audioStream;
      stream_2 = directshow_cb_data_p->videoStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      directshow_stream_iterator_2 =
        directshow_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator_2 != directshow_cb_data_p->configuration->audioStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_p = mediafoundation_cb_data_p->audioStream;
      stream_2 = mediafoundation_cb_data_p->videoStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  stream_p = ui_cb_data_p->audioStream;
  stream_2 = ui_cb_data_p->videoStream;
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
    ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->audioStreamConfiguration.end ());
#endif
  ACE_ASSERT (stream_p && stream_2);

  // toggle ?
  if (!is_active_b)
  {
    // --> user pressed pause/stop

    // stop stream
    stream_p->stop (false,  // wait ?
                    false,  // recurse upstream ?
                    false); // high priority ?
    stream_2->stop (false,  // wait ?
                    false,  // recurse upstream ?
                    false); // high priority ?

    return;
  } // end IF

  GtkButton* button_p = NULL;
  GtkFrame* frame_p = NULL;

  // --> user pressed record

  struct Stream_AVSave_UI_ThreadData* thread_data_p = NULL;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  ACE_thread_t thread_id = std::numeric_limits<unsigned long>::max ();
#else
  ACE_thread_t thread_id = -1;
#endif
  ACE_hthread_t thread_handle = ACE_INVALID_HANDLE;
  const char* thread_name_2 = NULL;
  ACE_Thread_Manager* thread_manager_p = NULL;

  if (ui_cb_data_base_p->isFirst)
    ui_cb_data_base_p->isFirst = false;

  // step0: modify widgets
  gtk_button_set_label (GTK_BUTTON (toggleButton_in),
                        GTK_STOCK_MEDIA_STOP);

  button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_CUT_NAME)));
  ACE_ASSERT (button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (button_p), TRUE);
//  button_p =
//    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
//                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_REPORT_NAME)));
//  ACE_ASSERT (button_p);
//  gtk_widget_set_sensitive (GTK_WIDGET (button_p), TRUE);
  button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_SNAPSHOT_NAME)));
  ACE_ASSERT (button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (button_p), TRUE);

  //gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
  //                          false);

  // step1: set up progress reporting
  ACE_OS::memset (&ui_cb_data_base_p->progressData.statistic, 0, sizeof (struct Stream_AVSave_StatisticData));
  GtkProgressBar* progress_bar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progress_bar_p);
  //gint width, height;
  //gtk_widget_get_size_request (GTK_WIDGET (progress_bar_p), &width, &height);
  //gtk_progress_bar_set_pulse_step (progress_bar_p,
  //                                 1.0 / static_cast<double> (width));
  gtk_progress_bar_set_fraction (progress_bar_p, 0.0);
  gtk_widget_set_sensitive (GTK_WIDGET (progress_bar_p), TRUE);

  // step2: update configuration
  // *NOTE*: the source device configuration is kept up-to-date automatically
  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_SAVE_NAME)));
  ACE_ASSERT (toggle_button_p);
  GtkFileChooserButton* file_chooser_button_p = NULL;
//  GError* error_p = NULL;
  std::string filename_string;
  GtkEntry* entry_p = NULL;
  if (!gtk_toggle_button_get_active (toggle_button_p))
    goto continue_;
  file_chooser_button_p =
    GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
  ACE_ASSERT (file_chooser_button_p);
  filename_string =
    gtk_file_chooser_get_current_folder (GTK_FILE_CHOOSER (file_chooser_button_p));
  ACE_ASSERT (Common_File_Tools::isDirectory (filename_string));
  ACE_ASSERT (Common_File_Tools::isWriteable (filename_string));
  entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_SAVE_NAME)));
  ACE_ASSERT (entry_p);
  filename_string += ACE_DIRECTORY_SEPARATOR_STR;
  filename_string +=
    ACE_TEXT_ALWAYS_CHAR (gtk_entry_buffer_get_text (gtk_entry_get_buffer (entry_p)));
  ACE_ASSERT (Common_File_Tools::isValidPath (filename_string));

continue_:
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      (*directshow_stream_iterator).second.second->targetFileName =
        filename_string;
      (*directshow_stream_iterator_2).second.second->targetFileName =
        filename_string;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      (*mediafoundation_stream_iterator).second.second->targetFileName =
        filename_string;
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->targetFileName = filename_string;
  (*iterator_3).second.second->targetFileName = filename_string;
#endif // ACE_WIN32 || ACE_WIN64

//  spin_button_p =
//    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
//                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_BUFFERSIZE_NAME)));
//  ACE_ASSERT (spin_button_p);
//  value_d = gtk_spin_button_get_value (spin_button_p);
//  ACE_ASSERT (value_d);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  //switch (ui_cb_data_base_p->mediaFramework)
  //{
  //  case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
  //    directshow_cb_data_p->configuration->videoStreamConfiguration.allocatorconfiguration->defaultBufferSize =
  //      static_cast<unsigned int> (value_d);
  //    break;
  //  case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
  //    mediafoundation_cb_data_p->configuration->videoStreamConfiguration.allocatorconfiguration->defaultBufferSize =
  //      static_cast<unsigned int> (value_d);
  //    break;
  //  default:
  //  {
  //    ACE_DEBUG ((LM_ERROR,
  //                ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
  //                ui_cb_data_base_p->mediaFramework));
  //    return;
  //  }
  //} // end SWITCH
#else
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->allocatorConfiguration->defaultBufferSize =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.sizeimage;
#endif // ACE_WIN32 || ACE_WIN64

  // sanity check(s)
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      break;
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      //ACE_ASSERT (data_p->configuration->moduleHandlerConfiguration.format);
      //ACE_ASSERT (data_p->configuration->moduleHandlerConfiguration.session);

      // *NOTE*: reusing a media session doesn't work reliably at the moment
      //         --> recreate a new session every time
      if ((*mediafoundation_stream_iterator).second.second->session)
      {
        //HRESULT result = E_FAIL;
        // *TODO*: this crashes in CTopoNode::UnlinkInput ()...
        //result =
        //  data_p->configuration->moduleHandlerConfiguration.session->Shutdown ();
        //if (FAILED (result))
        //  ACE_DEBUG ((LM_ERROR,
        //              ACE_TEXT ("failed to IMFMediaSession::Shutdown(): \"%s\", continuing\n"),
        //              ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
        (*mediafoundation_stream_iterator).second.second->session->Release (); (*mediafoundation_stream_iterator).second.second->session = NULL;
      } // end IF

      ////if (!Stream_Module_Device_Tools::setCaptureFormat (data_p->configuration->moduleHandlerConfiguration.builder,
      //if (!Stream_Module_Device_Tools::setCaptureFormat (topology_p,

      //#if defined (ACE_WIN32) || defined (ACE_WIN64)
      //  topology_p->Release ();
      //#endif
      //struct _AMMediaType* media_type_p = NULL;
      //Stream_Module_Device_Tools::getCaptureFormat (data_p->configuration->moduleHandlerConfiguration.builder,
      //                                              media_type_p);
      //media_type.Set (*media_type_p);
      //ACE_ASSERT (media_type == *data_p->configuration->moduleHandlerConfiguration.format);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
//  if (!Stream_Device_Tools::setFormat ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
//                                       ui_cb_data_p->configuration->videoStreamConfiguration.configuration->format.format))
//  {
//    ACE_DEBUG ((LM_ERROR,
//                ACE_TEXT ("failed to Stream_Device_Tools::setFormat(), aborting\n")));
//    goto error;
//  } // end IF
//  if (!Stream_Device_Tools::setFrameRate ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
//                                          ui_cb_data_p->configuration->videoStreamConfiguration.configuration->format.frameRate))
//  {
//    ACE_DEBUG ((LM_ERROR,
//                ACE_TEXT ("failed to Stream_Device_Tools::setFrameRate(), aborting\n")));
//    goto error;
//  } // end IF
#endif // ACE_WIN32 || ACE_WIN64

  // step3: start processing thread
  ACE_NEW_NORETURN (thread_data_p,
                    struct Stream_AVSave_UI_ThreadData ());
  if (!thread_data_p)
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("failed to allocate memory: \"%m\", returning\n")));
    goto error;
  } // end IF
  thread_data_p->CBData = ui_cb_data_base_p;
  ACE_TCHAR thread_name[BUFSIZ];
  ACE_OS::memset (thread_name, 0, sizeof (ACE_TCHAR[BUFSIZ]));
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  ACE_OS::strcpy (thread_name,
                  ACE_TEXT (TEST_I_STREAM_THREAD_NAME));
#else
  ACE_ASSERT (COMMON_THREAD_PTHREAD_NAME_MAX_LENGTH <= BUFSIZ);
  ACE_OS::strncpy (thread_name,
                   ACE_TEXT (TEST_I_STREAM_THREAD_NAME),
                   std::min (static_cast<size_t> (COMMON_THREAD_PTHREAD_NAME_MAX_LENGTH - 1), static_cast<size_t> (ACE_OS::strlen (ACE_TEXT (TEST_I_STREAM_THREAD_NAME)))));
#endif // ACE_WIN32 || ACE_WIN64
  thread_name_2 = thread_name;
  thread_manager_p = ACE_Thread_Manager::instance ();
  ACE_ASSERT (thread_manager_p);

  // *NOTE*: lock access to the progress report structures to avoid a race
  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, ui_cb_data_base_p->UIState->lock);
    int result =
      thread_manager_p->spawn (::stream_processing_function,     // function
                               thread_data_p,                    // argument
                               (THR_NEW_LWP      |
                                THR_JOINABLE     |
                                THR_INHERIT_SCHED),              // flags
                               &thread_id,                       // thread id
                               &thread_handle,                   // thread handle
                               ACE_DEFAULT_THREAD_PRIORITY,      // priority
                               COMMON_EVENT_REACTOR_THREAD_GROUP_ID + 1, // *TODO*: group id
                               NULL,                             // stack
                               0,                                // stack size
                               &thread_name_2);                  // name
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_Thread_Manager::spawn(): \"%m\", returning\n")));
      delete thread_data_p; thread_data_p = NULL;
      goto error;
    } // end IF

    // step3: start progress reporting
    //ACE_ASSERT (!data_p->progressData.eventSourceId);
    ui_cb_data_base_p->progressData.eventSourceId =
      //g_idle_add_full (G_PRIORITY_DEFAULT_IDLE, // _LOW doesn't work (on Win32)
      //                 idle_update_progress_cb,
      //                 &data_p->progressData,
      //                 NULL);
      g_timeout_add (//G_PRIORITY_DEFAULT_IDLE,            // _LOW doesn't work (on Win32)
                     COMMON_UI_REFRESH_DEFAULT_PROGRESS_MS, // ms (?)
                     idle_update_progress_cb,
                     &ui_cb_data_base_p->progressData);//,
                     //NULL);
    if (!ui_cb_data_base_p->progressData.eventSourceId)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to g_timeout_add_full(idle_update_progress_cb): \"%m\", returning\n")));
      ACE_THR_FUNC_RETURN exit_status;
      result = thread_manager_p->join (thread_id, &exit_status);
      if (result == -1)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to ACE_Thread_Manager::join(%d): \"%m\", continuing\n"),
                    thread_id));
      goto error;
    } // end IF
    thread_data_p->eventSourceId = ui_cb_data_base_p->progressData.eventSourceId;
    ui_cb_data_base_p->progressData.pendingActions[ui_cb_data_base_p->progressData.eventSourceId] =
      ACE_Thread_ID (thread_id, thread_handle);
    //    ACE_DEBUG ((LM_DEBUG,
    //                ACE_TEXT ("idle_update_progress_cb: %d\n"),
    //                event_source_id));
    ui_cb_data_base_p->UIState->eventSourceIds.insert (ui_cb_data_base_p->progressData.eventSourceId);
  } // end lock scope
  // step4: start display updates
  ui_cb_data_base_p->eventSourceId =
    g_timeout_add (COMMON_UI_REFRESH_DEFAULT_VIDEO_MS, // ms
                   idle_update_display_cb,
                   userData_in);
  ACE_ASSERT (ui_cb_data_base_p->eventSourceId);

  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_VIDEO_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), FALSE);
  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_SAVE_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), FALSE);
  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_DISPLAY_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), FALSE);

  return;

error:
  gtk_button_set_label (GTK_BUTTON (toggleButton_in),
                        GTK_STOCK_MEDIA_RECORD);
  //gtk_action_set_sensitive (action_p, false);
  //gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
  //                          true);
} // toggleaction_record_toggled_cb

void
togglebutton_save_toggled_cb (GtkToggleButton* toggleButton_in,
                              gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::togglebutton_save_toggled_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != cb_data_p->configuration->videoStreamConfiguration.end ());
#endif

  GtkFileChooserButton* file_chooser_button_p =
    GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
  ACE_ASSERT (file_chooser_button_p);
  GError* error_p = NULL;
  GFile* file_p = NULL;
  std::string filename_string;
  if (gtk_toggle_button_get_active (toggleButton_in))
  {
    file_p =
      gtk_file_chooser_get_current_folder_file (GTK_FILE_CHOOSER (file_chooser_button_p));
    ACE_ASSERT (file_p);
    char* filename_p = g_file_get_path (file_p);
    ACE_ASSERT (filename_p);
    filename_string = filename_p;
    g_free (filename_p); filename_p = NULL;
    g_object_unref (G_OBJECT (file_p)); file_p = NULL;
  } // end IF
  else
  {
    file_p =
      g_file_new_for_path (Common_File_Tools::getTempDirectory ().c_str ());
    ACE_ASSERT (file_p);
    if (!gtk_file_chooser_set_current_folder_file (GTK_FILE_CHOOSER (file_chooser_button_p),
                                                   file_p,
                                                   &error_p))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to gtk_file_chooser_set_current_folder_file(\"%s\"): \"%s\", aborting\n"),
                  ACE_TEXT (g_file_get_path (file_p)),
                  ACE_TEXT (error_p->message)));
      g_error_free (error_p); error_p = NULL;
      g_object_unref (G_OBJECT (file_p)); file_p = NULL;
      return;
    } // end IF
    g_object_unref (G_OBJECT (file_p)); file_p = NULL;
  } // end ELSE

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      (*directshow_stream_iterator).second.second->targetFileName =
        filename_string;
      break;
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      (*mediafoundation_stream_iterator).second.second->targetFileName =
        filename_string;
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->targetFileName = filename_string;
#endif
} // toggleaction_save_toggled_cb

void
togglebutton_display_toggled_cb (GtkToggleButton* toggleButton_in,
                                 gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::togglebutton_display_toggled_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64

  if (!gtk_toggle_button_get_active (toggleButton_in))
  {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    switch (ui_cb_data_base_p->mediaFramework)
    {
      case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      {
        (*directshow_stream_iterator).second.second->display.device.clear ();
        break;
      }
      case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      {
        (*mediafoundation_stream_iterator).second.second->display.device.clear ();
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                    ui_cb_data_base_p->mediaFramework));
        return;
      }
    } // end SWITCH
#else
    (*iterator_2).second.second->display.device.clear ();
#endif // ACE_WIN32 || ACE_WIN64

    return;
  } // end IF

  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_DISPLAY_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeIter iterator_3;
  gboolean result = gtk_combo_box_get_active_iter (combo_box_p,
                                                   &iterator_3);
  ACE_ASSERT (result);
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_DISPLAY_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      (*directshow_stream_iterator).second.second->display.device =
        g_value_get_string (&value);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      (*mediafoundation_stream_iterator).second.second->display.device =
        g_value_get_string (&value);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->display.device = g_value_get_string (&value);
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value);
} // togglebutton_display_toggled_cb

void
togglebutton_fullscreen_toggled_cb (GtkToggleButton* toggleButton_in,
                                    gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::togglebutton_fullscreen_toggled_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  bool is_active_b = gtk_toggle_button_get_active (toggleButton_in);

  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_VIDEO_NAME)));
  ACE_ASSERT (drawing_area_p);
  GtkDrawingArea* drawing_area_2 =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)));
  ACE_ASSERT (drawing_area_2);
  GtkWindow* window_p =
    GTK_WINDOW (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_WINDOW_FULLSCREEN)));
  ACE_ASSERT (window_p);

  Stream_IStreamControlBase* stream_base_p = NULL;
  Stream_IStream_t* stream_p = NULL;
  std::string module_name_string;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_2;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_base_p = directshow_cb_data_p->videoStream;
      stream_p = directshow_cb_data_p->videoStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      directshow_stream_iterator_2 =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator_2 != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());

      (*directshow_stream_iterator_2).second.second->window.gdk_window =
        (is_active_b ? gtk_widget_get_window (GTK_WIDGET (drawing_area_2))
                     : gtk_widget_get_window (GTK_WIDGET (drawing_area_p)));
      ACE_ASSERT ((*directshow_stream_iterator_2).second.second->window.gdk_window);

      module_name_string =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_base_p = mediafoundation_cb_data_p->videoStream;
      stream_p = mediafoundation_cb_data_p->videoStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  stream_base_p = cb_data_p->videoStream;
  stream_p = cb_data_p->videoStream;
  ACE_ASSERT (cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != cb_data_p->configuration->videoStreamConfiguration.end ());
  // Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
  //   cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
  // ACE_ASSERT (iterator_3 != cb_data_p->configuration->videoStreamConfiguration.end ());

  (*iterator_2).second.second->window.gdk_window =
    (is_active_b ? gtk_widget_get_window (GTK_WIDGET (drawing_area_2))
                 : gtk_widget_get_window (GTK_WIDGET (drawing_area_p)));
  ACE_ASSERT ((*iterator_2).second.second->window.gdk_window);

  module_name_string =
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING);
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (stream_base_p);

  if (is_active_b)
  {
    gtk_widget_show (GTK_WIDGET (window_p));
    gtk_window_maximize (window_p);
    gtk_window_fullscreen (window_p);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
    gtk_widget_queue_resize (GTK_WIDGET (drawing_area_2));
#endif // ACE_WIN32 || ACE_WIN64
  } // end IF
  else
  {
    gtk_window_unfullscreen (window_p);
    gtk_window_unmaximize (window_p);
    gtk_widget_hide (GTK_WIDGET (window_p));

    gtk_widget_queue_resize (GTK_WIDGET (drawing_area_p));
  } // end ELSE

  if (!stream_base_p->isRunning ())
    return;

  ACE_ASSERT (stream_p);
  const Stream_Module_t* module_p = NULL;
  module_p = stream_p->find (module_name_string);
  if (unlikely (!module_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_IStream::find(%s), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                ACE_TEXT (module_name_string.c_str ())));
    return;
  } // end IF
  Common_UI_IFullscreen* ifullscreen_p =
    dynamic_cast<Common_UI_IFullscreen*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  if (!ifullscreen_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s:Display: failed to dynamic_cast<Common_UI_IFullscreen*>(0x%@), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                const_cast<Stream_Module_t*> (module_p)->writer ()));
    return;
  } // end IF
  try {
    ifullscreen_p->toggle ();
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_UI_IFullscreen::toggle(), returning\n")));
    return;
  }
} // toggleaction_fullscreen_toggled_cb

void
button_display_settings_clicked_cb (GtkButton* button_in,
                                    gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_display_settings_clicked_cb"));

  ACE_UNUSED_ARG (button_in);
  ACE_UNUSED_ARG (userData_in);
} // button_display_settings_clicked_cb

void
button_display_reset_clicked_cb (GtkButton* button_in,
                                 gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_display_reset_clicked_cb"));

  ACE_UNUSED_ARG (button_in);
  ACE_UNUSED_ARG (userData_in);
} // button_display_reset_clicked_cb

void
button_cut_clicked_cb (GtkButton* button_in,
                       gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_cut_clicked_cb"));

  ACE_UNUSED_ARG (button_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      directshow_cb_data_p->videoStream->control (STREAM_CONTROL_STEP,
                                                  false,
                                                  true); // expedited ?
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      mediafoundation_cb_data_p->videoStream->control (STREAM_CONTROL_STEP,
                                                       false,
                                                       true); // expedited ?
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  cb_data_p->videoStream->control (STREAM_CONTROL_STEP,
                                   false,
                                   true); // expedited ?
#endif
} // button_cut_clicked_cb

void
button_report_clicked_cb (GtkButton* button_in,
                          gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_report_clicked_cb"));

  ACE_UNUSED_ARG (button_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);
} // button_report_clicked_cb

void
button_video_hw_settings_clicked_cb (GtkButton* button_in,
                                     gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_video_hw_settings_clicked_cb"));

  ACE_UNUSED_ARG (button_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);
} // button_video_hw_settings_clicked_cb

void
button_video_format_reset_clicked_cb (GtkButton* button_in,
                                      gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_video_format_reset_clicked_cb"));

  ACE_UNUSED_ARG (button_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);
} // button_video_format_reset_clicked_cb

void
button_snapshot_clicked_cb (GtkButton* button_in,
                            gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_snapshot_clicked_cb"));

  ACE_UNUSED_ARG (button_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);
} // button_snapshot_clicked_cb

// -----------------------------------------------------------------------------

//gint
//button_clear_clicked_cb (GtkWidget* widget_in,
//                         gpointer userData_in)
//{
//  STREAM_TRACE (ACE_TEXT ("::button_clear_clicked_cb"));

//  ACE_UNUSED_ARG (widget_in);
//  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
//    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

//  // sanity check(s)
//  ACE_ASSERT (ui_cb_data_base_p);

//  Common_UI_GTK_BuildersIterator_t iterator =
//    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
//  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

//  GtkTextView* view_p =
//    GTK_TEXT_VIEW (gtk_builder_get_object ((*iterator).second.second,
//                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TEXTVIEW_NAME)));
//  ACE_ASSERT (view_p);
//  GtkTextBuffer* buffer_p =
////    gtk_text_buffer_new (NULL); // text tag table --> create new
//    gtk_text_view_get_buffer (view_p);
//  ACE_ASSERT (buffer_p);
//  gtk_text_buffer_set_text (buffer_p,
//                            ACE_TEXT_ALWAYS_CHAR (""), 0);

//  return FALSE;
//}

gint
button_about_clicked_cb (GtkWidget* widget_in,
                         gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_about_clicked_cb"));

  ACE_UNUSED_ARG (widget_in);
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  // retrieve about dialog handle
  GtkDialog* dialog_p =
    GTK_DIALOG (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
  if (!dialog_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_builder_get_object(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
    return TRUE; // propagate
  } // end IF

  // run dialog
  gint result = gtk_dialog_run (dialog_p);
  switch (result)
  {
    case GTK_RESPONSE_ACCEPT:
      break;
    default:
      break;
  } // end SWITCH
  gtk_widget_hide (GTK_WIDGET (dialog_p));

  return FALSE;
} // button_about_clicked_cb

gint
button_quit_clicked_cb (GtkWidget* widget_in,
                        gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::button_quit_clicked_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (cb_data_base_p);

  // enum Stream_StateMachine_ControlState status_e = STREAM_STATE_INVALID;
  Stream_IStreamControlBase* stream_p = NULL;
  Stream_IStreamControlBase* stream_2 = NULL;
#if defined(ACE_WIN32) || defined(ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  switch (cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (userData_in);
      // status_e = directshow_cb_data_p->videoStream->status ();
      stream_p = directshow_cb_data_p->videoStream;
      stream_2 = directshow_cb_data_p->audioStream;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (userData_in);
      // status_e = mediafoundation_cb_data_p->videoStream->status ();
      stream_p = mediafoundation_cb_data_p->videoStream;
      stream_2 = mediafoundation_cb_data_p->audioStream;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  cb_data_base_p->mediaFramework));
      return TRUE; // propagate
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (userData_in);
  // status_e = cb_data_p->videoStream->status ();
  stream_p = cb_data_p->videoStream;
  stream_2 = cb_data_p->audioStream;
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (stream_p && stream_2);

  // stop streams
  stream_p->stop (true, true, true);
  stream_2->stop (true, true, true);

  // wait for processing thread(s)
  // *TODO*: this doesn't work ! cannot wait here as idle_update_progress_cb()
  //         will not be called anymore (the gtk main loop is single-threaded)
  //{ ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, cb_data_base_p->UIState->lock, FALSE);
  //  while (!cb_data_base_p->progressData.pendingActions.empty ())
  //    cb_data_base_p->UIState->condition.wait (NULL);
  //} // end lock scope

  // step1: remove event sources
  { ACE_GUARD_RETURN (ACE_Thread_Mutex, aGuard, cb_data_base_p->UIState->lock, FALSE);
    for (Common_UI_GTK_EventSourceIdsIterator_t iterator = cb_data_base_p->UIState->eventSourceIds.begin ();
         iterator != cb_data_base_p->UIState->eventSourceIds.end ();
         iterator++)
      if (!g_source_remove (*iterator))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to g_source_remove(%u), continuing\n"),
                    *iterator));
    cb_data_base_p->UIState->eventSourceIds.clear ();
  } // end lock scope

  // step2: initiate shutdown sequence
  int result = ACE_OS::raise (SIGINT);
  if (result == -1)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_OS::raise(%S): \"%m\", continuing\n"),
                SIGINT));

  return FALSE;
} // button_quit_clicked_cb

void
combobox_audio_source_changed_cb (GtkWidget* widget_in,
                                  gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_audio_source_changed_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  Stream_IStream_t* stream_p = NULL;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_p = directshow_cb_data_p->audioStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_WASAPI_CAPTURE_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->audioStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_p = mediafoundation_cb_data_p->audioStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->audioStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  stream_p = ui_cb_data_p->videoStream;
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->audioStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (stream_p);
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                      &iterator_3))
    return; // <-- nothing selected

  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_AUDIO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string device_identifier_string = g_value_get_string (&value);
  g_value_unset (&value);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID GUID_s = Common_OS_Tools::StringToGUID (device_identifier_string);
  ACE_ASSERT (!InlineIsEqualGUID (GUID_s, GUID_NULL));
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      (*directshow_stream_iterator).second.second->deviceIdentifier.identifier._guid =
        GUID_s;
      (*directshow_stream_iterator).second.second->deviceIdentifier.identifierDiscriminator =
        Stream_Device_Identifier::GUID;
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      (*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifier._guid =
        GUID_s;
      (*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifierDiscriminator =
        Stream_Device_Identifier::GUID;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->deviceIdentifier.identifier =
    device_identifier_string;
#endif // ACE_WIN32 || ACE_WIN64
} // combobox_audio_source_changed_cb

void
combobox_video_source_changed_cb (GtkWidget* widget_in,
                                  gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_video_source_changed_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  Stream_IStream_t* stream_p = NULL;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_p = directshow_cb_data_p->videoStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_p = mediafoundation_cb_data_p->videoStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  stream_p = ui_cb_data_p->videoStream;
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (stream_p);
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                      &iterator_3))
    return; // <-- nothing selected

  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string device_identifier_string = g_value_get_string (&value);
  g_value_unset (&value);

  gint n_rows = 0;

  GtkToggleButton* toggle_button_p = NULL;
  bool result = false;

  list_store_p =
      GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0602) // _WIN32_WINNT_WIN8
  IMFMediaSourceEx* media_source_p = NULL;
#else
  IMFMediaSource* media_source_p = NULL;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0602)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      if ((*directshow_stream_iterator).second.second->builder)
      {
        (*directshow_stream_iterator).second.second->builder->Release (); (*directshow_stream_iterator).second.second->builder = NULL;
      } // end IF
      IAMBufferNegotiation* buffer_negotiation_p = NULL;
      if (directshow_cb_data_p->streamConfiguration)
      {
        directshow_cb_data_p->streamConfiguration->Release (); directshow_cb_data_p->streamConfiguration = NULL;
      } // end IF
      Stream_MediaFramework_DirectShow_Graph_t graph_layout;
      ACE_OS::strcpy ((*directshow_stream_iterator).second.second->deviceIdentifier.identifier._string,
                      device_identifier_string.c_str ());
      (*directshow_stream_iterator).second.second->deviceIdentifier.identifierDiscriminator =
        Stream_Device_Identifier::STRING;
      if (!Stream_Device_DirectShow_Tools::loadDeviceGraph ((*directshow_stream_iterator).second.second->deviceIdentifier,
                                                            CLSID_VideoInputDeviceCategory,
                                                            (*directshow_stream_iterator).second.second->builder,
                                                            buffer_negotiation_p,
                                                            directshow_cb_data_p->streamConfiguration,
                                                            graph_layout))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_Tools::loadDeviceGraph(\"%s\"), returning\n"),
                    ACE_TEXT (device_identifier_string.c_str ())));
        return;
      } // end IF
      ACE_ASSERT ((*directshow_stream_iterator).second.second->builder);
      //ACE_ASSERT (buffer_negotiation_p);
      ACE_ASSERT (directshow_cb_data_p->streamConfiguration);
      if (buffer_negotiation_p)
      {
        buffer_negotiation_p->Release (); buffer_negotiation_p = NULL;
      } // end IF

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      ACE_OS::strcpy ((*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifier._string,
                      device_identifier_string.c_str ());
      (*mediafoundation_stream_iterator).second.second->deviceIdentifier.identifierDiscriminator =
        Stream_Device_Identifier::STRING;
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
      if (!Stream_Device_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->deviceIdentifier,
                                                                MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID,
                                                                media_source_p))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_MediaFoundation_Tools::getMediaSource(\"%s\"), returning\n"),
                    ACE_TEXT (device_identifier_string.c_str ())));
        return;
      } // end IF
      ACE_ASSERT (media_source_p);
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0601)

      if ((*mediafoundation_stream_iterator).second.second->session)
      {
        (*mediafoundation_stream_iterator).second.second->session->Release (); (*mediafoundation_stream_iterator).second.second->session = NULL;
      } // end IF
      if (!mediafoundation_cb_data_p->videoStream->initialize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize stream, aborting\n")));
        return;
      } // end IF
      std::string module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_CAM_SOURCE_MEDIAFOUNDATION_DEFAULT_NAME_STRING);
      Stream_Module_t* module_p =
        const_cast<Stream_Module_t*> (stream_p->find (module_name));
      if (!module_p)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Base_T::find(\"%s\"), returning\n"),
                    ACE_TEXT (module_name.c_str ())));
        media_source_p->Release (); media_source_p = NULL;
        return;
      } // end IF
      Stream_AVSave_MediaFoundation_Source* source_impl_p =
        dynamic_cast<Stream_AVSave_MediaFoundation_Source*> (module_p->writer ());
      ACE_ASSERT (source_impl_p);

      IMFTopology* topology_p = NULL;
      struct _MFRatio pixel_aspect_ratio = { 1, 1 };
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
      HRESULT result_3 = MFTRegisterLocalByCLSID (__uuidof (CColorConvertDMO),
                                                  MFT_CATEGORY_VIDEO_PROCESSOR,
                                                  L"",
                                                  MFT_ENUM_FLAG_SYNCMFT,
                                                  0,
                                                  NULL,
                                                  0,
                                                  NULL);

      if (!Stream_Device_MediaFoundation_Tools::loadDeviceTopology ((*mediafoundation_stream_iterator).second.second->deviceIdentifier,
                                                                    MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID,
                                                                    media_source_p,
                                                                    //NULL,
                                                                    source_impl_p,
                                                                    topology_p))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_MediaFoundation_Tools::loadDeviceTopology(), returning\n")));
        media_source_p->Release (); media_source_p = NULL;
        return;
      } // end IF
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0601)
      ACE_ASSERT (topology_p);
      //media_source_p->Release (); media_source_p = NULL;

      // sanity check(s)
      if ((*mediafoundation_stream_iterator).second.second->session)
      {
        (*mediafoundation_stream_iterator).second.second->session->Release (); (*mediafoundation_stream_iterator).second.second->session = NULL;
      } // end IF
      ACE_ASSERT (!(*mediafoundation_stream_iterator).second.second->session);
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
      if (!Stream_MediaFramework_MediaFoundation_Tools::setTopology (topology_p,
                                                                     (*mediafoundation_stream_iterator).second.second->session,
                                                                     true,
                                                                     true))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_MediaFramework_MediaFoundation_Tools::setTopology(), returning\n")));
        topology_p->Release (); topology_p = NULL;
        return;
      } // end IF
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
      topology_p->Release (); topology_p = NULL;

      if (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video)
      {
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->Release (); mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video = NULL;
      } // end IF
      HRESULT result_2 =
        MFCreateMediaType (&mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFCreateMediaType(): \"%s\", returning\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF
      ACE_ASSERT (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->SetGUID (MF_MT_MAJOR_TYPE,
                                                                                                                  MFMediaType_Video);
      ACE_ASSERT (SUCCEEDED (result_2));
      result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->SetUINT32 (MF_MT_INTERLACE_MODE,
                                                                                                                    MFVideoInterlace_Unknown);
      ACE_ASSERT (SUCCEEDED (result_2));
      result_2 =
        MFSetAttributeRatio (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video,
                             MF_MT_PIXEL_ASPECT_RATIO,
                             pixel_aspect_ratio.Numerator,
                             pixel_aspect_ratio.Denominator);
      ACE_ASSERT (SUCCEEDED (result_2));

      //if (_DEBUG)
      //{
      //  std::string log_file_name =
      //    Common_File_Tools::getLogDirectory (std::string (),
      //                                        0);
      //  log_file_name += ACE_DIRECTORY_SEPARATOR_STR;
      //  log_file_name += STREAM_DEV_DIRECTSHOW_LOGFILE_NAME;
      //  Stream_Module_Device_Tools::debug (data_p->configuration->moduleHandlerConfiguration.builder,
      //                                     log_file_name);
      //} // end IF
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#endif // ACE_WIN32 || ACE_WIN64

  std::ostringstream converter;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID GUID_s = GUID_NULL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      result = load_formats (directshow_cb_data_p->streamConfiguration,
                             list_store_p);

      GUID_s =
        directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.subtype;

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0600) // _WIN32_WINNT_VISTA
      if (!media_source_p)
        if (!Stream_MediaFramework_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->session,
                                                                          media_source_p))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to Stream_MediaFramework_MediaFoundation_Tools::getMediaSource(), returning\n")));
          return;
        } // end IF
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0600)
      ACE_ASSERT (media_source_p);

      //if (!load_formats (data_p->configuration->moduleHandlerConfiguration.sourceReader,
      result = load_formats (media_source_p,
                             list_store_p);
      media_source_p->Release (); media_source_p = NULL;

      HRESULT result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->GetGUID (MF_MT_SUBTYPE,
                                                                                                                  &GUID_s);
      ACE_ASSERT (SUCCEEDED (result_2));

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
  converter << Common_OS_Tools::GUIDToString (GUID_s);
#else
  int result_2 = -1;
  if ((*iterator_2).second.second->deviceIdentifier.fileDescriptor != -1)
  {
    result_2 = v4l2_close ((*iterator_2).second.second->deviceIdentifier.fileDescriptor);
    if (result_2 == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to v4l2_close(%d): \"%m\", continuing\n"),
                  (*iterator_2).second.second->deviceIdentifier.fileDescriptor));
#if defined (_DEBUG)
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("closed v4l2 device (fd was: %d)\n"),
                (*iterator_2).second.second->deviceIdentifier.fileDescriptor));
#endif // _DEBUG
    (*iterator_2).second.second->deviceIdentifier.fileDescriptor = -1;
  } // end IF
  ACE_ASSERT ((*iterator_2).second.second->deviceIdentifier.fileDescriptor == -1);
  int open_mode =
      (((*iterator_2).second.second->method == V4L2_MEMORY_MMAP) ? O_RDWR
                                                                 : O_RDONLY);
  (*iterator_2).second.second->deviceIdentifier.fileDescriptor =
      v4l2_open (device_identifier_string.c_str (),
                 open_mode);
  if ((*iterator_2).second.second->deviceIdentifier.fileDescriptor == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to v4l2_open(\"%s\",%u): \"%m\", returning\n"),
                ACE_TEXT (device_identifier_string.c_str ()), open_mode));
    return;
  } // end IF
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("opened v4l2 device \"%s\" (fd: %d)\n"),
              ACE_TEXT (device_identifier_string.c_str ()),
              (*iterator_2).second.second->deviceIdentifier.fileDescriptor));
  result =
    load_formats ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                  list_store_p);

  converter << ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.pixelformat;
#endif // ACE_WIN32 || ACE_WIN64
  if (!result)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_formats(), returning\n")));
    return;
  } // end IF

  n_rows =
    gtk_tree_model_iter_n_children (GTK_TREE_MODEL (list_store_p), NULL);
  if (n_rows)
  {
    GtkComboBox* combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FORMAT_NAME)));
    ACE_ASSERT (combo_box_p);
    gtk_widget_set_sensitive (GTK_WIDGET (combo_box_p), TRUE);

    g_value_init (&value, G_TYPE_STRING);
    g_value_set_string (&value,
                        converter.str ().c_str ());
    Common_UI_GTK_Tools::selectValue (combo_box_p,
                                      value,
                                      1);
    g_value_unset (&value);
  } // end IF

  toggle_button_p =
      GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                 ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_RECORD_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_widget_set_sensitive (GTK_WIDGET (toggle_button_p), TRUE);

//  GtkFrame* frame_p =
//    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
//                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_SAVE_NAME)));
//  ACE_ASSERT (frame_p);
//  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), true);
//  frame_p =
//    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
//                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_DISPLAY_NAME)));
//  ACE_ASSERT (frame_p);
//  gtk_widget_set_sensitive (GTK_WIDGET (frame_p), true);
} // combobox_video_source_changed_cb

void
combobox_video_format_changed_cb (GtkWidget* widget_in,
                                  gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_video_format_changed_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string device_identifier_string = g_value_get_string (&value);
  g_value_unset (&value);

  if (!gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                      &iterator_3))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  value = G_VALUE_INIT;
#else
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string format_string = g_value_get_string (&value);
  g_value_unset (&value);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID GUID_s = Common_OS_Tools::StringToGUID (format_string);
  ACE_ASSERT (!InlineIsEqualGUID (GUID_s, GUID_NULL));
#else
  __u32 format_i = 0;
  std::istringstream converter;
  converter.str (format_string);
  converter >> format_i;
#endif // ACE_WIN32 || ACE_WIN64
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (list_store_p);

  bool result = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  HRESULT result_2 = E_FAIL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      Stream_MediaFramework_DirectShow_Tools::setFormat (GUID_s,
                                                         directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    { ACE_ASSERT (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->SetGUID (MF_MT_SUBTYPE,
                                                                                                                  GUID_s);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to IMFMediaType::SetGUID(MF_MT_SUBTYPE): \"%s\", returning\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.pixelformat =
      format_i;
#endif

  Common_Image_Resolution_t resolution_s;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    { ACE_ASSERT (directshow_cb_data_p->streamConfiguration);
      result = load_resolutions (directshow_cb_data_p->streamConfiguration,
                                 GUID_s,
                                 list_store_p);

      resolution_s =
        Stream_MediaFramework_DirectShow_Tools::toResolution (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0602) // _WIN32_WINNT_WIN8
      IMFMediaSourceEx* media_source_p = NULL;
#else
      IMFMediaSource* media_source_p = NULL;
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0602)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0601) // _WIN32_WINNT_WIN7
      if (!Stream_Device_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->deviceIdentifier,
                                                                MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID,
                                                                media_source_p))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_MediaFoundation_Tools::getMediaSource(\"%s\"), returning\n"),
                    ACE_TEXT (device_identifier_string.c_str ())));
        return;
      } // end IF
      ACE_ASSERT (media_source_p);
#endif // COMMON_OS_WIN32_TARGET_PLATFORM (0x0601)
      //if (!Stream_MediaFramework_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->session,
      //                                                                  media_source_p))
      //{
      //  ACE_DEBUG ((LM_ERROR,
      //              ACE_TEXT ("failed to Stream_MediaFramework_MediaFoundation_Tools::getMediaSource(), returning\n")));
      //  return;
      //} // end IF
      ACE_ASSERT (media_source_p);

      //if (!load_resolutions (data_p->configuration->moduleHandlerConfiguration.sourceReader,
      result = load_resolutions (media_source_p,
                                 GUID_s,
                                 list_store_p);
      media_source_p->Release (); media_source_p = NULL;

      resolution_s =
        Stream_MediaFramework_MediaFoundation_Tools::toResolution (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  result =
      load_resolutions ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                        format_i,
                        list_store_p);

  resolution_s.width =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.width;
  resolution_s.height =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.height;
#endif // ACE_WIN32 || ACE_WIN64
  if (!result)
  {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_resolutions(\"%s\"), returning\n"),
                Stream_MediaFramework_Tools::mediaSubTypeToString (GUID_s, ui_cb_data_base_p->mediaFramework).c_str ()));
#else
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_resolutions(%d,%u), returning\n"),
                (*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                format_i));
#endif // ACE_WIN32 || ACE_WIN64
    return;
  } // end IF

  gint n_rows =
    gtk_tree_model_iter_n_children (GTK_TREE_MODEL (list_store_p), NULL);
  if (n_rows)
  {
    GtkComboBox* combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_RESOLUTION_NAME)));
    ACE_ASSERT (combo_box_p);
    gtk_widget_set_sensitive (GTK_WIDGET (combo_box_p), TRUE);

    g_value_init (&value, G_TYPE_STRING);
    std::ostringstream converter;
    converter <<
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      resolution_s.cx;
#else
      resolution_s.width;
#endif // ACE_WIN32 || ACE_WIN64
    converter << ACE_TEXT_ALWAYS_CHAR (" x ");
    converter <<
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      resolution_s.cy;
#else
      resolution_s.height;
#endif // ACE_WIN32 || ACE_WIN64
    g_value_set_string (&value,
                        converter.str ().c_str ());
    Common_UI_GTK_Tools::selectValue (combo_box_p,
                                      value,
                                      0);
    g_value_unset (&value);
  } // end IF
} // combobox_video_format_changed_cb

void
combobox_video_resolution_changed_cb (GtkWidget* widget_in,
                                      gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_video_resolution_changed_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_SOURCE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string device_identifier_string = g_value_get_string (&value);
  g_value_unset (&value);

  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (combo_box_p);
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_3))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FORMAT_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  value = G_VALUE_INIT;
#else
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID GUID_s =
    Common_OS_Tools::StringToGUID (g_value_get_string (&value));
  ACE_ASSERT (!InlineIsEqualGUID (GUID_s, GUID_NULL));
#else
  __u32 format_i = 0;
  std::istringstream converter;
  converter.str (g_value_get_string (&value));
  converter >> format_i;
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value);

  if (!gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                      &iterator_3))
  { // might be in gtk_list_store_clear()
    //ACE_DEBUG ((LM_DEBUG,
    //            ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_RESOLUTION_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  GValue value_2 = G_VALUE_INIT;
#else
  GValue value_2;
  ACE_OS::memset (&value_2, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            2, &value_2);
  ACE_ASSERT (G_VALUE_TYPE (&value_2) == G_TYPE_UINT);
  unsigned int width = g_value_get_uint (&value);
  g_value_unset (&value);
  unsigned int height = g_value_get_uint (&value_2);
  g_value_unset (&value_2);
  list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (list_store_p);

  bool result = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  HRESULT result_2 = E_FAIL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      Common_Image_Resolution_t resolution_s;
      resolution_s.cx = width;
      resolution_s.cy = height;
      Stream_MediaFramework_DirectShow_Tools::setResolution (resolution_s,
                                                             directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);

      //ACE_ASSERT ((resolution_s.cx != directshow_cb_data_p->configuration->direct3DConfiguration.presentationParameters.BackBufferWidth) &&
      //            (resolution_s.cy != directshow_cb_data_p->configuration->direct3DConfiguration.presentationParameters.BackBufferHeight));
      //directshow_cb_data_p->configuration->direct3DConfiguration.presentationParameters.BackBufferWidth =
      //  resolution_s.cx;
      //directshow_cb_data_p->configuration->direct3DConfiguration.presentationParameters.BackBufferHeight =
      //  resolution_s.cy;
      //if (directshow_cb_data_p->configuration->direct3DConfiguration.handle)
      //  if (unlikely (!Stream_MediaFramework_DirectDraw_Tools::reset (directshow_cb_data_p->configuration->direct3DConfiguration.handle,
      //                                                                directshow_cb_data_p->configuration->direct3DConfiguration)))
      //  {
      //    ACE_DEBUG ((LM_ERROR,
      //                ACE_TEXT ("failed to Stream_MediaFramework_DirectDraw_Tools::reset(), returning\n")));
      //    return;
      //  } // end IF

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    { ACE_ASSERT (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->SetUINT32 (MF_MT_SAMPLE_SIZE,
                                                                                                                    width * height * 3);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to IMFMediaType::SetUINT32(MF_MT_SAMPLE_SIZE,%d): \"%s\", returning\n"),
                    width * height * 3,
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF
      result_2 =
        MFSetAttributeSize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video,
                            MF_MT_FRAME_SIZE,
                            width, height);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFSetAttributeSize(%d,%d): \"%s\", returning\n"),
                    width, height,
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.height =
      height;
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.format.width =
      width;
  (*iterator_2).second.second->outputFormat.video.format.height = height;
  (*iterator_2).second.second->outputFormat.video.format.width = width;
#endif // ACE_WIN32 || ACE_WIN64

  unsigned int framerate_i = 0;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      result = load_rates (directshow_cb_data_p->streamConfiguration,
                           GUID_s,
                           width,
                           list_store_p);

      framerate_i =
        static_cast<unsigned int> (std::round (Stream_MediaFramework_DirectShow_Tools::toFramerate (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video)));

      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
#if defined (_WIN32_WINNT) && (_WIN32_WINNT >= 0x0602) // _WIN32_WINNT_WIN8
      IMFMediaSourceEx* media_source_p = NULL;
#else
      IMFMediaSource* media_source_p = NULL;
#endif // _WIN32_WINNT) && (_WIN32_WINNT >= 0x0602)
#if COMMON_OS_WIN32_TARGET_PLATFORM(0x0601) // _WIN32_WINNT_WIN7
      if (!Stream_Device_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->deviceIdentifier,
                                                                        MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID,
                                                                        media_source_p))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Stream_Device_MediaFoundation_Tools::getMediaSource(\"%s\"), returning\n"),
                    ACE_TEXT (device_identifier_string.c_str ())));
        return;
      } // end IF
      ACE_ASSERT (media_source_p);
#endif // COMMON_OS_WIN32_TARGET_PLATFORM(0x0601)
//      if (!Stream_MediaFramework_MediaFoundation_Tools::getMediaSource ((*mediafoundation_stream_iterator).second.second->session,
//                                                                        media_source_p))
//      {
//        ACE_DEBUG ((LM_ERROR,
//                    ACE_TEXT ("failed to Stream_MediaFramework_MediaFoundation_Tools::getMediaSource(), returning\n")));
//        return;
//      } // end IF
      ACE_ASSERT (media_source_p);

      //if (!load_rates (data_p->configuration->moduleHandlerConfiguration.sourceReader,
      result = load_rates (media_source_p,
                           GUID_s,
                           width,
                           list_store_p);
      media_source_p->Release (); media_source_p = NULL;

      framerate_i =
        Stream_MediaFramework_MediaFoundation_Tools::toFramerate (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  result =
      load_rates ((*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                  format_i,
                  width, height,
                  list_store_p);

  framerate_i =
    ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.frameRate.numerator;
#endif // ACE_WIN32 || ACE_WIN64
  if (!result)
  {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_rates(%s,%u), returning\n"),
                ACE_TEXT (Stream_MediaFramework_Tools::mediaSubTypeToString (GUID_s, ui_cb_data_base_p->mediaFramework).c_str ()),
                width));
#else
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ::load_rates(%d,%u,%u,%u), returning\n"),
                (*iterator_2).second.second->deviceIdentifier.fileDescriptor,
                format_i,
                width, height));
#endif // ACE_WIN32 || ACE_WIN64
    return;
  } // end IF

  gint n_rows =
    gtk_tree_model_iter_n_children (GTK_TREE_MODEL (list_store_p), NULL);
  if (n_rows)
  {
    GtkComboBox* combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_VIDEO_FRAMERATE_NAME)));
    ACE_ASSERT (combo_box_p);
    gtk_widget_set_sensitive (GTK_WIDGET (combo_box_p), TRUE);

    g_value_init (&value, G_TYPE_UINT);
    g_value_set_uint (&value,
                      framerate_i);
    Common_UI_GTK_Tools::selectValue (combo_box_p,
                                      value,
                                      1);
    g_value_unset (&value);
  } // end IF
} // combobox_video_resolution_changed_cb

void
combobox_video_framerate_changed_cb (GtkWidget* widget_in,
                                     gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_video_framerate_changed_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkTreeIter iterator_3;
  if (!gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                      &iterator_3))
  { // *NOTE*: might be in gtk_list_store_clear()
    //ACE_DEBUG ((LM_DEBUG,
    //            ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
    return;
  } // end IF
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_VIDEO_FRAMERATE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION(2,30,0)
  GValue value = G_VALUE_INIT;
  GValue value_2 = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
  GValue value_2;
  ACE_OS::memset (&value_2, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_3,
                            2, &value_2);
  ACE_ASSERT (G_VALUE_TYPE (&value_2) == G_TYPE_UINT);
  unsigned int frame_rate_numerator = g_value_get_uint (&value);
  g_value_unset (&value);
  unsigned int frame_rate_denominator = g_value_get_uint (&value_2);
  g_value_unset (&value_2);

//  bool result = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  HRESULT result_2 = E_FAIL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      Stream_MediaFramework_DirectShow_Tools::setFramerate (static_cast<unsigned int> ((double)frame_rate_numerator / (double)frame_rate_denominator),
                                                            directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      ACE_UNUSED_ARG (frame_rate_denominator);

      // sanity check(s)
      ACE_ASSERT (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video);

      UINT32 width, height;
      result_2 =
        MFGetAttributeSize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video,
                            MF_MT_FRAME_SIZE,
                            &width, &height);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFGetAttributeSize(): \"%s\", returning\n"),
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF

      UINT32 bit_rate =
        width * height * 3 * 8 *
        static_cast<UINT32> ((double)frame_rate_numerator / (double)frame_rate_denominator);
      result_2 =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video->SetUINT32 (MF_MT_AVG_BITRATE,
                                                                                                                    bit_rate);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to IMFMediaType::SetUINT32(MF_MT_AVG_BITRATE,%u): \"%s\", returning\n"),
                    bit_rate,
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF
      result_2 =
        MFSetAttributeSize (mediafoundation_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video,
                            MF_MT_FRAME_RATE,
                            frame_rate_numerator, frame_rate_denominator);
      if (FAILED (result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to MFSetAttributeSize(MF_MT_FRAME_RATE,%f): \"%s\", returning\n"),
                    (float)frame_rate_numerator / (float)frame_rate_denominator,
                    ACE_TEXT (Common_Error_Tools::errorToString (result_2).c_str ())));
        return;
      } // end IF
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  // *NOTE*: the frame rate is the reciprocal value of the time-per-frame
  //         interval
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.frameRate.numerator =
      frame_rate_numerator;
  ui_cb_data_p->configuration->videoStreamConfiguration.configuration_->format.video.frameRate.denominator =
      frame_rate_denominator;
#endif // ACE_WIN32 || ACE_WIN64
  set_capture_format (ui_cb_data_base_p);
  update_buffer_size (ui_cb_data_base_p);
} // combobox_video_framerate_changed_cb

void
combobox_save_format_changed_cb (GtkWidget* widget_in,
                                 gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_save_format_changed_cb"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator_2;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      directshow_stream_iterator_2 =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR ("LibAV_Converter_2"));
      ACE_ASSERT (directshow_stream_iterator_2 != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR ("LibAV_Converter_2"));
  ACE_ASSERT (iterator_3 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkTreeIter iterator_4;
  gboolean result = gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                                   &iterator_4);
  ACE_ASSERT (result);
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_SAVE_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
  GValue value_2 = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
  GValue value_2;
  ACE_OS::memset (&value_2, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_4,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_INT);
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_4,
                            0, &value_2);
  ACE_ASSERT (G_VALUE_TYPE (&value_2) == G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      (*directshow_stream_iterator).second.second->codecConfiguration->codecId =
        static_cast<enum AVCodecID> (g_value_get_int (&value));
      std::string save_format_string = g_value_get_string (&value_2);

      struct _GUID format_s = GUID_NULL;
      if (!ACE_OS::strcmp (save_format_string.c_str (),
                           ACE_TEXT_ALWAYS_CHAR ("AVI")))
      {
        (*directshow_stream_iterator_2).second.second->flipImage = false;
        format_s = MEDIASUBTYPE_RGB32;
      } // end IF
      else // --> MP4
      {
        (*directshow_stream_iterator_2).second.second->flipImage = true;
        format_s = MEDIASUBTYPE_NV12;
      } // end ELSE
      Stream_MediaFramework_DirectShow_Tools::setFormat (format_s,
                                                         (*directshow_stream_iterator_2).second.second->outputFormat);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      (*mediafoundation_stream_iterator).second.second->codecConfiguration->codecId =
        static_cast<enum AVCodecID> (g_value_get_int (&value));
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->codecConfiguration->codecId =
    static_cast<enum AVCodecID> (g_value_get_int (&value));

  std::string save_format_string = g_value_get_string (&value_2);
  if (!ACE_OS::strcmp (save_format_string.c_str (),
                       ACE_TEXT_ALWAYS_CHAR ("AVI")))
    (*iterator_3).second.second->outputFormat.video.format.pixelformat = V4L2_PIX_FMT_BGR24;
  else // --> MP4
    (*iterator_3).second.second->outputFormat.video.format.pixelformat = V4L2_PIX_FMT_NV12;
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value);
  g_value_unset (&value_2);

  // adjust filename extension accordingly
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_4,
                            0, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
  std::string extension_string =
    Common_String_Tools::tolower (g_value_get_string (&value));
  g_value_unset (&value);
  GtkEntry* entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_SAVE_NAME)));
  ACE_ASSERT (entry_p);
  const gchar* string_2 = gtk_entry_get_text (entry_p);
  std::string filename_string = Common_UI_GTK_Tools::UTF8ToLocale (string_2, -1);
  filename_string = Common_File_Tools::cropExtension (filename_string);
  filename_string += '.';
  filename_string += extension_string;
  gtk_entry_set_text (entry_p,
                      filename_string.c_str ());
} // combobox_save_format_changed_cb

void
combobox_display_changed_cb (GtkWidget* widget_in,
                             gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::combobox_display_changed_cb"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
 // Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
 //   ui_cb_data_p->configuration->videoStreamConfiguration.find (Stream_Visualization_Tools::rendererToModuleName (STREAM_VISUALIZATION_VIDEORENDERER_X11));
 // ACE_ASSERT (iterator_3 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkTreeIter iterator_4;
  gboolean result = gtk_combo_box_get_active_iter (GTK_COMBO_BOX (widget_in),
                                                   &iterator_4);
  ACE_ASSERT (result);
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_DISPLAY_NAME)));
  ACE_ASSERT (list_store_p);
#if GTK_CHECK_VERSION (2,30,0)
  GValue value = G_VALUE_INIT;
#else
  GValue value;
  ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
  gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                            &iterator_4,
                            1, &value);
  ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      (*directshow_stream_iterator).second.second->display.device =
        g_value_get_string (&value);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      (*mediafoundation_stream_iterator).second.second->display.device =
        g_value_get_string (&value);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->display.device = g_value_get_string (&value);
  // (*iterator_3).second.second->display.device = g_value_get_string (&value);
#endif // ACE_WIN32 || ACE_WIN64
  g_value_unset (&value);

  // select corresponding adapter
  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_ADAPTER_NAME)));
  ACE_ASSERT (combo_box_p);
  struct Common_UI_DisplayAdapter display_adapter_s;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      display_adapter_s =
        Common_UI_Tools::getAdapter ((*directshow_stream_iterator).second.second->display);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      display_adapter_s =
        Common_UI_Tools::getAdapter ((*mediafoundation_stream_iterator).second.second->display);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  display_adapter_s =
    Common_UI_Tools::getAdapter ((*iterator_2).second.second->display);
#endif // ACE_WIN32 || ACE_WIN64
  g_value_init (&value, G_TYPE_STRING);
  g_value_set_string (&value,
                      display_adapter_s.device.c_str ());
  Common_UI_GTK_Tools::selectValue (combo_box_p,
                                    value,
                                    1);
} // combobox_display_changed_cb

#if GTK_CHECK_VERSION (3,0,0)
gboolean
drawingarea_audio_draw_cb (GtkWidget* widget_in,
                           cairo_t* context_in,
                           gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_audio_draw_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  if (!ui_cb_data_base_p->dispatch_2)
    return TRUE; // do NOT propagate event
  ACE_ASSERT (ui_cb_data_base_p->spectrumAnalyzerCBData.window);

  ui_cb_data_base_p->spectrumAnalyzerCBData.context = context_in;
  try {
    ui_cb_data_base_p->dispatch_2->dispatch (&ui_cb_data_base_p->spectrumAnalyzerCBData);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
  }
  ui_cb_data_base_p->spectrumAnalyzerCBData.context = NULL;

  return TRUE; // do NOT propagate event
} // drawingarea_audio_draw_cb

gboolean
drawingarea_video_draw_cb (GtkWidget* widget_in,
                           cairo_t* context_in,
                           gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_video_draw_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  if (!ui_cb_data_base_p->dispatch)
    return TRUE; // do NOT propagate event

  try {
    ui_cb_data_base_p->dispatch->dispatch (context_in);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
  }

  return TRUE; // do NOT propagate event
} // drawingarea_video_draw_cb
#else
gboolean
drawingarea_audio_expose_event_cb (GtkWidget* widget_in,
                                   GdkEvent* event_in,
                                   gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_audio_expose_event_cb"));

  ACE_UNUSED_ARG (event_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  if (!ui_cb_data_base_p->dispatch_2)
    return FALSE; // propagate event
  ACE_ASSERT (!ui_cb_data_base_p->spectrumAnalyzerCBData.context);
  ACE_ASSERT (ui_cb_data_base_p->spectrumAnalyzerCBData.window);

  ui_cb_data_base_p->spectrumAnalyzerCBData.context =
    gdk_cairo_create (GDK_DRAWABLE (gtk_widget_get_window (widget_in)));
  if (unlikely (!ui_cb_data_base_p->spectrumAnalyzerCBData.context))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gdk_cairo_create(), aborting\n")));
    return FALSE; // propagate event
  } // end IF

  try {
    ui_cb_data_base_p->dispatch_2->dispatch (&ui_cb_data_base_p->spectrumAnalyzerCBData);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
    cairo_destroy (ui_cb_data_base_p->spectrumAnalyzerCBData.context);
    ui_cb_data_base_p->spectrumAnalyzerCBData.context = NULL;
    return FALSE; // propagate event
  }
  cairo_destroy (ui_cb_data_base_p->spectrumAnalyzerCBData.context);
  ui_cb_data_base_p->spectrumAnalyzerCBData.context = NULL;

  return TRUE; // do not propagate
} // drawingarea_audio_expose_event_cb

gboolean
drawingarea_video_expose_event_cb (GtkWidget* widget_in,
                                   GdkEvent* event_in,
                                   gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_video_expose_event_cb"));

  ACE_UNUSED_ARG (event_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  if (!ui_cb_data_base_p->dispatch)
    return FALSE; // propagate event

  cairo_t* context_p =
    gdk_cairo_create (GDK_DRAWABLE (gtk_widget_get_window (widget_in)));
  if (unlikely (!context_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gdk_cairo_create(), aborting\n")));
    return FALSE; // propagate event
  } // end IF

  try {
    ui_cb_data_base_p->dispatch->dispatch (context_p);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
    cairo_destroy (context_p);
    return FALSE; // propagate event
  }
  cairo_destroy (context_p);

  return TRUE; // do not propagate
} // drawingarea_video_expose_event_cb
#endif // GTK_CHECK_VERSION (3,0,0)

//void
//drawingarea_configure_event_cb (GtkWindow* window_in,
//                                GdkEvent* event_in,
//                                gpointer userData_in)
//{
//  STREAM_TRACE (ACE_TEXT ("::drawingarea_configure_event_cb"));

//  Stream_AVSave_UI_CBData* data_p =
//    static_cast<Stream_AVSave_UI_CBData*> (userData_in);

//  // sanity check(s)
//  ACE_ASSERT (data_p);
//  ACE_ASSERT (data_p->configuration);

//#if defined (ACE_WIN32) || defined (ACE_WIN64)
//  if (!data_p->configuration->moduleHandlerConfiguration.window          ||
//      !data_p->configuration->moduleHandlerConfiguration.windowController) // <-- window not realized yet ?
//    return;
//#else
//  if (!data_p->configuration->moduleHandlerConfiguration.window) // <-- window not realized yet ?
//    return;
//#endif

//  Common_UI_GTK_BuildersIterator_t iterator =
//    data_p->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
//  // sanity check(s)
//  ACE_ASSERT (iterator != data_p->builders.end ());

//  GtkDrawingArea* drawing_area_p =
//    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
//                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME)));
//  ACE_ASSERT (drawing_area_p);
//  GtkAllocation allocation;
//  ACE_OS::memset (&allocation, 0, sizeof (GtkAllocation));
//  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
//                             &allocation);
//#if defined (ACE_WIN32) || defined (ACE_WIN64)
//  // sanity check(s)
//  ACE_ASSERT (data_p->configuration->moduleHandlerConfiguration.windowController);

//  data_p->configuration->moduleHandlerConfiguration.area.bottom =
//    allocation.height;
//  data_p->configuration->moduleHandlerConfiguration.area.left =
//    allocation.x;
//  data_p->configuration->moduleHandlerConfiguration.area.right =
//    allocation.width;
//  data_p->configuration->moduleHandlerConfiguration.area.top =
//    allocation.y;

//  //HRESULT result =
//  //  data_p->configuration->moduleHandlerConfiguration.windowController->SetWindowPosition (data_p->configuration->moduleHandlerConfiguration.area.left,
//  //                                                                                                               data_p->configuration->moduleHandlerConfiguration.area.top,
//  //                                                                                                               data_p->configuration->moduleHandlerConfiguration.area.right,
//  //                                                                                                               data_p->configuration->moduleHandlerConfiguration.area.bottom);
//  //if (FAILED (result))
//  //  ACE_DEBUG ((LM_ERROR,
//  //              ACE_TEXT ("failed to IVideoWindow::SetWindowPosition(%d,%d,%d,%d): \"%s\", continuing\n"),
//  //              data_p->configuration->moduleHandlerConfiguration.area.left, data_p->configuration->moduleHandlerConfiguration.area.top,
//  //              data_p->configuration->moduleHandlerConfiguration.area.right, data_p->configuration->moduleHandlerConfiguration.area.bottom,
//  //              ACE_TEXT (Common_Error_Tools::errorToString (result).c_str ())));
//#else
//  data_p->configuration->moduleHandlerConfiguration.area =
//    allocation;
//#endif
//} // drawingarea_configure_event_cb

gboolean
drawingarea_audio_resize_end (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_audio_resize_end"));

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());
  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_AUDIO_NAME)));
  ACE_ASSERT (drawing_area_p);

  GtkAllocation allocation_s;
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
                             &allocation_s);

  Stream_IStream_t* stream_p = NULL;
  const Stream_Module_t* module_p = NULL;
  std::string module_name;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_p = directshow_cb_data_p->audioStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->audioStreamConfiguration.end ());

      Common_Image_Resolution_t resolution_s;
      resolution_s.cx = allocation_s.width;
      resolution_s.cy = allocation_s.height;
      //Stream_MediaFramework_DirectShow_Tools::setResolution (resolution_s,
      //                                                       (*directshow_stream_iterator).second.second->outputFormat);

      if (!directshow_cb_data_p->audioStream->isRunning ())
        return G_SOURCE_REMOVE;

      module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_p = mediafoundation_cb_data_p->audioStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->audioStreamConfiguration.end ());

      HRESULT result_2 =
        MFSetAttributeSize (const_cast<IMFMediaType*> ((*mediafoundation_stream_iterator).second.second->outputFormat),
                            MF_MT_FRAME_SIZE,
                            static_cast<UINT32> (allocation_s.width), static_cast<UINT32> (allocation_s.height));
      ACE_ASSERT (SUCCEEDED (result_2));

      if (!mediafoundation_cb_data_p->audioStream->isRunning ())
        return G_SOURCE_REMOVE;

      module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING);

      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (ui_cb_data_p->configuration);
  stream_p = ui_cb_data_p->audioStream;
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->audioStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
#if defined (GTK_USE)
    ui_cb_data_p->configuration->audioStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING));
#else
    ui_cb_data_p->configuration->audioStreamConfiguration.find (Stream_Visualization_Tools::rendererToModuleName (STREAM_VISUALIZATION_VIDEORENDERER_X11));
#endif // GTK_USE
  ACE_ASSERT (iterator_3 != ui_cb_data_p->configuration->audioStreamConfiguration.end ());

  //  (*iterator_2).second.second->outputFormat.resolution.height =
  //      allocation_in->height;
  //  (*iterator_2).second.second->outputFormat.resolution.width =
  //      allocation_in->width;
  (*iterator_3).second.second->outputFormat.video.format.height =
    allocation_s.height;
  (*iterator_3).second.second->outputFormat.video.format.width =
    allocation_s.width;

  if (!ui_cb_data_p->audioStream->isRunning ())
    return G_SOURCE_REMOVE;

  module_name =
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING);
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());
  ACE_ASSERT (stream_p);

  // *NOTE*: update the analyzer

  // step1:
  module_p = stream_p->find (module_name);
  if (!module_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_IStream::find(\"%s\"), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                ACE_TEXT (module_name.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF
  //Common_ISetP_T<GdkWindow>* iset_p =
  //  dynamic_cast<Common_ISetP_T<GdkWindow>*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  //if (!iset_p)
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s:%s: failed to dynamic_cast<Common_ISetP_T<GdkWindow>*>(%@), returning\n"),
  //              ACE_TEXT (stream_p->name ().c_str ()),
  //              ACE_TEXT (module_name.c_str ()),
  //              const_cast<Stream_Module_t*> (module_p)->writer ()));
  //  return G_SOURCE_REMOVE;
  //} // end IF
  //try {
  //  iset_p->setP (gtk_widget_get_window (GTK_WIDGET (drawing_area_p)));
  //} catch (...) {
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("caught exception in Common_ISetP_T::setP(), returning\n")));
  //  return G_SOURCE_REMOVE;
  //}

  Stream_Visualization_IResize* iresize_p =
    dynamic_cast<Stream_Visualization_IResize*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  if (!iresize_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s:%s: failed to dynamic_cast<Stream_Visualization_IResize*>(%@), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                ACE_TEXT (module_name.c_str ()),
                const_cast<Stream_Module_t*> (module_p)->writer ()));
    return G_SOURCE_REMOVE;
  } // end IF
  try {
    iresize_p->resizing ();
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), returning\n")));
    return G_SOURCE_REMOVE;
  }

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      directshow_cb_data_p->audioStream->control (STREAM_CONTROL_RESIZE,
                                                  false,
                                                  true); // expedited ?
      break;
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      mediafoundation_cb_data_p->audioStream->control (STREAM_CONTROL_RESIZE,
                                                       false,
                                                       true); // expedited ?
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unkown media framework (was: %d), returning\n"),
                  ACE_TEXT (stream_p->name ().c_str ()),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  ui_cb_data_p->audioStream->control (STREAM_CONTROL_RESIZE,
                                      false,
                                      true); // expedited ?
#endif // ACE_WIN32 || ACE_WIN64

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("analyzer window resized to %dx%d\n"),
              allocation_s.width, allocation_s.height));

  return G_SOURCE_REMOVE;
} // drawingarea_audio_resize_end

void
drawingarea_audio_size_allocate_cb (GtkWidget* widget_in,
                                    GdkRectangle* allocation_in,
                                    gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_audio_size_allocate_cb"));

  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (allocation_in);

  static gint timer_id = 0;
  if (timer_id == 0)
  {
    timer_id = g_timeout_add (300, drawingarea_audio_resize_end, userData_in);
    return;
  } // end IF
  g_source_remove (timer_id);
  timer_id = g_timeout_add (300, drawingarea_audio_resize_end, userData_in);
} // drawingarea_audio_size_allocate_cb

gboolean
drawingarea_video_resize_end (gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_video_resize_end"));

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_FULLSCREEN_NAME)));
  ACE_ASSERT (toggle_button_p);
  bool is_active_b = gtk_toggle_button_get_active (toggle_button_p);
  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              (is_active_b ? ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)
                                                           : ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_VIDEO_NAME))));
  ACE_ASSERT (drawing_area_p);

  GtkAllocation allocation_s;
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
                             &allocation_s);

  Stream_IStream_t* stream_p = NULL;
  const Stream_Module_t* module_p = NULL;
  std::string module_name;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      stream_p = directshow_cb_data_p->videoStream;
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());

      Common_Image_Resolution_t resolution_s;
      resolution_s.cx = allocation_s.width;
      resolution_s.cy = allocation_s.height;
      Stream_MediaFramework_DirectShow_Tools::setResolution (resolution_s,
                                                             (*directshow_stream_iterator).second.second->outputFormat);

      if (!directshow_cb_data_p->videoStream->isRunning ())
        return G_SOURCE_REMOVE;

      module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      stream_p = mediafoundation_cb_data_p->videoStream;
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_MEDIAFOUNDATION_DEFAULT_NAME_STRING));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());

      HRESULT result_2 =
        MFSetAttributeSize (const_cast<IMFMediaType*> ((*mediafoundation_stream_iterator).second.second->outputFormat),
                            MF_MT_FRAME_SIZE,
                            static_cast<UINT32> (allocation_s.width), static_cast<UINT32> (allocation_s.height));
      ACE_ASSERT (SUCCEEDED (result_2));

      if (!mediafoundation_cb_data_p->videoStream->isRunning ())
        return G_SOURCE_REMOVE;

      module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  stream_p = ui_cb_data_p->videoStream;
  ACE_ASSERT (ui_cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_3 =
#if defined (GTK_USE)
    ui_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING));
#else
    ui_cb_data_p->configuration->videoStreamConfiguration.find (Stream_Visualization_Tools::rendererToModuleName (STREAM_VISUALIZATION_VIDEORENDERER_X11));
#endif // GTK_USE
  ACE_ASSERT (iterator_3 != ui_cb_data_p->configuration->videoStreamConfiguration.end ());

//  (*iterator_2).second.second->outputFormat.resolution.height =
//      allocation_in->height;
//  (*iterator_2).second.second->outputFormat.resolution.width =
//      allocation_in->width;
  (*iterator_3).second.second->outputFormat.video.format.height =
      allocation_s.height;
  (*iterator_3).second.second->outputFormat.video.format.width =
      allocation_s.width;

  if (!ui_cb_data_p->videoStream->isRunning ())
    return G_SOURCE_REMOVE;

  module_name =
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING);
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());
  ACE_ASSERT (stream_p);

  // *NOTE*: two things need doing:
  //         - drop inbound frames until the 'resize' session message is through
  //         - enqueue a 'resize' session message

  // step1:
  //module_p = stream_p->find (module_name);
  //if (!module_p)
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: failed to Stream_IStream::find(\"%s\"), returning\n"),
  //              ACE_TEXT (stream_p->name ().c_str ()),
  //              ACE_TEXT (module_name.c_str ())));
  //  return G_SOURCE_REMOVE;
  //} // end IF
  //Stream_Visualization_IResize* iresize_p =
  //  dynamic_cast<Stream_Visualization_IResize*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  //if (!iresize_p)
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s:%s: failed to dynamic_cast<Stream_Visualization_IResize*>(%@), returning\n"),
  //              ACE_TEXT (stream_p->name ().c_str ()),
  //              ACE_TEXT (module_name.c_str ()),
  //              const_cast<Stream_Module_t*> (module_p)->writer ()));
  //  return G_SOURCE_REMOVE;
  //} // end IF
  //try {
  //  iresize_p->resizing ();
  //} catch (...) {
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), returning\n")));
  //  return G_SOURCE_REMOVE;
  //}

  // step2
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      directshow_cb_data_p->videoStream->notify (STREAM_SESSION_MESSAGE_RESIZE,
                                                 false, // recurse upstream ?
                                                 true); // expedite ?
      break;
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      mediafoundation_cb_data_p->videoStream->notify (STREAM_SESSION_MESSAGE_RESIZE,
                                                      false, // recurse upstream ?
                                                      true); // expedite ?
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unkown media framework (was: %d), returning\n"),
                  ACE_TEXT (stream_p->name ().c_str ()),
                  ui_cb_data_base_p->mediaFramework));
      return G_SOURCE_REMOVE;
    }
  } // end SWITCH
#else
  ui_cb_data_p->videoStream->notify (STREAM_SESSION_MESSAGE_RESIZE,
                                     false, // recurse upstream ?
                                     true); // expedite ?
#endif // ACE_WIN32 || ACE_WIN64

  return G_SOURCE_REMOVE;
} // drawingarea_video_resize_end

void
drawingarea_video_size_allocate_cb (GtkWidget* widget_in,
                                    GdkRectangle* allocation_in,
                                    gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_video_size_allocate_cb"));

  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (allocation_in);

  // sanity check(s)
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);

  Stream_IStream_t* stream_p = NULL;
  const Stream_Module_t* module_p = NULL;
  std::string module_name;
  Stream_Visualization_IResize* iresize_p = NULL;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      if (!directshow_cb_data_p->videoStream->isRunning ())
        goto continue_;
      stream_p = directshow_cb_data_p->videoStream;
      module_name =
        Stream_Visualization_Tools::rendererToModuleName (directshow_cb_data_p->configuration->videoStreamConfiguration.configuration_->renderer);
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      if (!mediafoundation_cb_data_p->videoStream->isRunning ())
        goto continue_;
      stream_p = mediafoundation_cb_data_p->videoStream;
      module_name =
        ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_MEDIAFOUNDATION_DEFAULT_NAME_STRING);
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
	struct Stream_AVSave_ALSA_V4L_UI_CBData* ui_cb_data_p =
		static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
	if (!ui_cb_data_p->videoStream->isRunning ())
    goto continue_;
	stream_p = ui_cb_data_p->videoStream;
  module_name =
    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING);
#endif // ACE_WIN32 || ACE_WIN64
  ACE_ASSERT (stream_p);

  // *NOTE*: two things need doing:
  //         - drop inbound frames until the 'resize' session message is through
  //         - enqueue a 'resize' session message
  //         The second item is done in a timeout callback to avoid multiple
  //         messages during resizing

  // step1:
  module_p = stream_p->find (module_name);
  if (!module_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_IStream::find(\"%s\"), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                ACE_TEXT (module_name.c_str ())));
    return;
  } // end IF
  iresize_p =
    dynamic_cast<Stream_Visualization_IResize*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  if (!iresize_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s:%s: failed to dynamic_cast<Stream_Visualization_IResize*>(%@), returning\n"),
                ACE_TEXT (stream_p->name ().c_str ()),
                ACE_TEXT (module_name.c_str ()),
                const_cast<Stream_Module_t*> (module_p)->writer ()));
    return;
  } // end IF
  try {
    iresize_p->resizing ();
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), returning\n")));
    return;
  }

continue_:
  static gint timer_id_2 = 0;
  if (timer_id_2 == 0)
  {
    timer_id_2 = g_timeout_add (300, drawingarea_video_resize_end, userData_in);
    return;
  } // end IF
  g_source_remove (timer_id_2);
  timer_id_2 = g_timeout_add (300, drawingarea_video_resize_end, userData_in);
} // drawingarea_video_size_allocate_cb

void
filechooserbutton_save_current_folder_changed_cb (GtkFileChooser* fileChooser_in,
                                                  gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::filechooserbutton_save_current_folder_changed_cb"));

  // sanity check(s)
  ACE_ASSERT (fileChooser_in);
  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
    static_cast<struct Stream_AVSave_UI_CBData*> (userData_in);
  ACE_ASSERT (ui_cb_data_base_p);
  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_AVSave_DirectShow_UI_CBData* directshow_cb_data_p = NULL;
  Stream_AVSave_DirectShow_StreamConfiguration_t::ITERATOR_T directshow_stream_iterator;
  struct Stream_AVSave_MediaFoundation_UI_CBData* mediafoundation_cb_data_p =
    NULL;
  Stream_AVSave_MediaFoundation_StreamConfiguration_t::ITERATOR_T mediafoundation_stream_iterator;
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
    {
      directshow_cb_data_p =
        static_cast<struct Stream_AVSave_DirectShow_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (directshow_cb_data_p->configuration);
      directshow_stream_iterator =
        directshow_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (directshow_stream_iterator != directshow_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
    {
      mediafoundation_cb_data_p =
        static_cast<struct Stream_AVSave_MediaFoundation_UI_CBData*> (ui_cb_data_base_p);
      ACE_ASSERT (mediafoundation_cb_data_p->configuration);
      mediafoundation_stream_iterator =
        mediafoundation_cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
      ACE_ASSERT (mediafoundation_stream_iterator != mediafoundation_cb_data_p->configuration->videoStreamConfiguration.end ());
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  struct Stream_AVSave_ALSA_V4L_UI_CBData* cb_data_p =
    static_cast<struct Stream_AVSave_ALSA_V4L_UI_CBData*> (ui_cb_data_base_p);
  ACE_ASSERT (cb_data_p->configuration);
  Stream_AVSave_ALSA_V4L_StreamConfiguration_t::ITERATOR_T iterator_2 =
    cb_data_p->configuration->videoStreamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != cb_data_p->configuration->videoStreamConfiguration.end ());
#endif
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  GFile* file_p = gtk_file_chooser_get_file (fileChooser_in);
  if (!file_p)
    return; // nothing selected (yet)
  char* string_p = g_file_get_path (file_p);
  if (!string_p)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to g_file_get_path(%@): \"%m\", returning\n"),
                file_p));
    g_object_unref (G_OBJECT (file_p)); file_p = NULL;
    return;
  } // end IF
  g_object_unref (G_OBJECT (file_p)); file_p = NULL;
  std::string filename_string =
    Common_UI_GTK_Tools::UTF8ToLocale (string_p, -1);
  if (filename_string.empty ())
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_UI_GTK_Tools::UTF8ToLocale(\"%s\"): \"%m\", returning\n"),
                ACE_TEXT (string_p)));
    g_free (string_p); string_p = NULL;
    return;
  } // end IF
  g_free (string_p); string_p = NULL;

  GtkEntry* entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_SAVE_NAME)));
  ACE_ASSERT (entry_p);
  const gchar* string_2 = gtk_entry_get_text (entry_p);
  filename_string += ACE_DIRECTORY_SEPARATOR_STR;
  filename_string += Common_UI_GTK_Tools::UTF8ToLocale (string_2, -1);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  switch (ui_cb_data_base_p->mediaFramework)
  {
    case STREAM_MEDIAFRAMEWORK_DIRECTSHOW:
      (*directshow_stream_iterator).second.second->targetFileName =
        filename_string;
      break;
    case STREAM_MEDIAFRAMEWORK_MEDIAFOUNDATION:
      (*mediafoundation_stream_iterator).second.second->targetFileName =
        filename_string;
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown media framework (was: %d), returning\n"),
                  ui_cb_data_base_p->mediaFramework));
      return;
    }
  } // end SWITCH
#else
  (*iterator_2).second.second->targetFileName = filename_string;
#endif
} // filechooserbutton_save_current_folder_changed_cb

gboolean
drawingarea_audio_key_press_event_cb (GtkWidget* widget_in,
                                      GdkEventKey* eventKey_in,
                                      gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::drawingarea_audio_key_press_event_cb"));

  return key_cb (widget_in, eventKey_in, userData_in);
} // drawingarea_audio_key_press_event_cb

gboolean
dialog_main_key_press_event_cb (GtkWidget* widget_in,
                                GdkEventKey* eventKey_in,
                                gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::dialog_main_key_press_event_cb"));

  return key_cb (widget_in, eventKey_in, userData_in);
} // dialog_main_key_press_event_cb
#ifdef __cplusplus
}
#endif /* __cplusplus */

gboolean
key_cb (GtkWidget* widget_in,
        GdkEventKey* eventKey_in,
        gpointer userData_in)
{
  STREAM_TRACE (ACE_TEXT ("::key_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  ACE_ASSERT (eventKey_in);

  struct Stream_AVSave_UI_CBData* ui_cb_data_base_p =
      reinterpret_cast<struct Stream_AVSave_UI_CBData*> (userData_in);

  // sanity check(s)
  ACE_ASSERT (ui_cb_data_base_p);

  Common_UI_GTK_BuildersIterator_t iterator =
    ui_cb_data_base_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != ui_cb_data_base_p->UIState->builders.end ());

  switch (eventKey_in->keyval)
  {
#if GTK_CHECK_VERSION (3,0,0)
    case GDK_KEY_Escape:
    case GDK_KEY_f:
    case GDK_KEY_F:
#else
    case GDK_Escape:
    case GDK_f:
    case GDK_F:
#endif // GTK_CHECK_VERSION (3,0,0)
    {
      bool is_active_b = false;
      GtkToggleButton* toggle_button_p =
        GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_FULLSCREEN_NAME)));
      ACE_ASSERT (toggle_button_p);
      is_active_b = gtk_toggle_button_get_active (toggle_button_p);

      // sanity check(s)
#if GTK_CHECK_VERSION(3,0,0)
      if ((eventKey_in->keyval == GDK_KEY_Escape) &&
#else
      if ((eventKey_in->keyval == GDK_Escape) &&
#endif // GTK_CHECK_VERSION(3,0,0)
          !is_active_b)
        break; // <-- not in fullscreen mode, nothing to do

      gtk_toggle_button_set_active (toggle_button_p,
                                    !is_active_b);

      break;
    }
    default:
      return FALSE; // propagate
  } // end SWITCH

  return TRUE; // done (do not propagate further)
} // key_cb
