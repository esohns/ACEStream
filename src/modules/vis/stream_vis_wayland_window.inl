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

#include "ace/Log_Msg.h"

#include "ace/OS_NS_sys_time.h"
#include "common_ui_common.h"
#include "common_ui_tools.h"

#include "stream_macros.h"

#include "stream_vis_defines.h"
#include "stream_vis_tools.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::Stream_Module_Vis_Wayland_Window_T (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , inherited2 ()
 , inherited3 (NULL)
 , inherited4 ()
 , cbData_ ()
 , closeDisplay_ (false)
 , decoration_ (NULL)
 , frameSize_ (0)
 , isFullscreen_ (false)
 , shellSurface_ (NULL)
 , topLevel_ (NULL)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::Stream_Module_Vis_Wayland_Window_T"));

  ACE_OS::memset (&cbData_, 0, sizeof (struct libacestream_vis_wayland_cb_data));
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::~Stream_Module_Vis_Wayland_Window_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::~Stream_Module_Vis_Wayland_Window_T"));

  if (topLevel_)
    xdg_toplevel_destroy (topLevel_);
  if (shellSurface_)
    xdg_surface_destroy (shellSurface_);
  if (decoration_)
    zxdg_toplevel_decoration_v1_destroy (decoration_);
  if (cbData_.keyboard)
    wl_keyboard_destroy (cbData_.keyboard);
  if (cbData_.seat)
    wl_seat_destroy (cbData_.seat);
  if (cbData_.shm)
    wl_shm_destroy (cbData_.shm);
  if (cbData_.surface)
    wl_surface_destroy (cbData_.surface);
  if (cbData_.wm_base)
    xdg_wm_base_destroy (cbData_.wm_base);
  if (cbData_.xkb_context)
    xkb_context_unref (cbData_.xkb_context);
  if (cbData_.xkb_keymap)
    xkb_keymap_unref (cbData_.xkb_keymap);
  if (cbData_.xkb_state)
    xkb_state_unref (cbData_.xkb_state);
  if (cbData_.decoration_manager)
    zxdg_decoration_manager_v1_destroy (cbData_.decoration_manager);
  if (cbData_.compositor)
    wl_compositor_destroy (cbData_.compositor);
  if (cbData_.buffer)
    wl_buffer_destroy (cbData_.buffer);
  if (closeDisplay_)
  { ACE_ASSERT (cbData_.display);
    wl_display_disconnect (cbData_.display);
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                                  bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::handleDataMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (cbData_.display);
  ACE_ASSERT (cbData_.shm_data);
  ACE_ASSERT (cbData_.surface);

  if (unlikely (inherited3::resizing_))
    return; // done

  ACE_OS::memcpy (cbData_.shm_data,
                  message_inout->rd_ptr (),
                  message_inout->length ());
  wl_surface_commit (cbData_.surface);
  wl_surface_damage (cbData_.surface,
                     0, 0,
                     cbData_.resolution.width, cbData_.resolution.height);
  wl_display_flush (cbData_.display);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                     bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::handleSessionMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  bool high_priority_b = false;

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
    {
      high_priority_b = true;
      goto end;
    }
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      const typename SessionDataContainerType::DATA_T& session_data_r =
        inherited::sessionData_->getR ();
      ACE_ASSERT (!session_data_r.formats.empty ());
      struct Stream_MediaFramework_V4L_MediaType media_type_s;
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_VIDEO,
                                media_type_s);
      cbData_.resolution =
        { media_type_s.format.width, media_type_s.format.height };
      if (unlikely (!initialize_2 (media_type_s.format.pixelformat,
                                   cbData_.resolution)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to initialize frame buffer, aborting\n"),
                    inherited::mod_->name ()));
        goto error;
      } // end IF

      break;

error:
      this->notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_RESIZE:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      const typename SessionDataContainerType::DATA_T& session_data_r =
        inherited::sessionData_->getR ();
      ACE_ASSERT (!session_data_r.formats.empty ());
      struct Stream_MediaFramework_V4L_MediaType media_type_s;
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_VIDEO,
                                media_type_s);
      cbData_.resolution =
        { media_type_s.format.width, media_type_s.format.height };
      if (unlikely (!initialize_2 (media_type_s.format.pixelformat,
                                   cbData_.resolution)))
      {
        ACE_DEBUG ((LM_ERROR,
                   ACE_TEXT ("%s: failed to initialize frame buffer, aborting\n"),
                   inherited::mod_->name ()));
        this->notify (STREAM_SESSION_MESSAGE_ABORT);
        break;
      } // end IF

      inherited3::resizing_ = false;

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      inherited::stop (false,            // wait for completion ?
                       high_priority_b); // high priority ?

      if (cbData_.shm_data)
      {
        ACE_OS::munmap (cbData_.shm_data, static_cast<size_t> (frameSize_)); cbData_.shm_data = NULL;
      } // end IF
      if (topLevel_)
      {
        xdg_toplevel_destroy (topLevel_); topLevel_ = NULL;
      } // end IF
      if (shellSurface_)
      {
        xdg_surface_destroy (shellSurface_); shellSurface_ = NULL;
      } // end IF
      if (decoration_)
      {
        zxdg_toplevel_decoration_v1_destroy (decoration_); decoration_ = NULL;
      } // end IF
      if (cbData_.keyboard)
      {
        wl_keyboard_destroy (cbData_.keyboard); cbData_.keyboard = NULL;
      } // end IF
      if (cbData_.seat)
      {
        wl_seat_destroy (cbData_.seat); cbData_.seat = NULL;
      } // end IF
      if (cbData_.shm)
      {
        wl_shm_destroy (cbData_.shm); cbData_.shm = NULL;
      } // end IF
      if (cbData_.surface)
      {
        wl_surface_destroy (cbData_.surface); cbData_.surface = NULL;
      } // end IF
      if (cbData_.wm_base)
      {
        xdg_wm_base_destroy (cbData_.wm_base); cbData_.wm_base = NULL;
      } // end IF
      if (cbData_.xkb_context)
      {
        xkb_context_unref (cbData_.xkb_context); cbData_.xkb_context = NULL;
      } // end IF
      if (cbData_.xkb_keymap)
      {
        xkb_keymap_unref (cbData_.xkb_keymap); cbData_.xkb_keymap = NULL;
      } // end IF
      if (cbData_.xkb_state)
      {
        xkb_state_unref (cbData_.xkb_state); cbData_.xkb_state = NULL;
      } // end IF
      if (cbData_.buffer)
      {
        wl_buffer_destroy (cbData_.buffer); cbData_.buffer = NULL;
      } // end IF
      if (cbData_.compositor)
      {
        wl_compositor_destroy (cbData_.compositor); cbData_.compositor = NULL;
      } // end IF
      if (cbData_.decoration_manager)
      {
        zxdg_decoration_manager_v1_destroy (cbData_.decoration_manager); cbData_.decoration_manager = NULL;
      } // end IF
      if (closeDisplay_)
      { ACE_ASSERT (cbData_.display);
        wl_display_disconnect (cbData_.display);
        cbData_.display = NULL;
        closeDisplay_ = false;
      } // end IF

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
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::toggle ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::toggle"));

  // sanity check(s)
  ACE_ASSERT (topLevel_);

  cbData_.fullscreenTransition = true;

  if (isFullscreen_)
    xdg_toplevel_unset_fullscreen (topLevel_);
  else
    xdg_toplevel_set_fullscreen (topLevel_,
                                 NULL);

  isFullscreen_ = !isFullscreen_;
}

template <ACE_SYNCH_DECL,
         typename TimePolicyType,
         typename ConfigurationType,
         typename ControlMessageType,
         typename DataMessageType,
         typename SessionMessageType,
         typename SessionDataContainerType,
         typename MediaType>
void
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::resize (const Common_Image_Resolution_t& resolution_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::resize"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);

  if (inherited::configuration_->resize)
  {
    inherited3::resizing ();

    try {
      inherited::configuration_->resize->resize (resolution_in);
    } catch (...) {
      ACE_DEBUG ((LM_ERROR,
                 ACE_TEXT ("%s: failed to resize, continuing\n"),
                 inherited::mod_->name ()));
    }
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
bool
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::initialize (const ConfigurationType& configuration_in,
                                                           Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::initialize"));

  if (inherited::isInitialized_)
  {
    if (cbData_.shm_data)
    {
      ACE_OS::munmap (cbData_.shm_data, static_cast<size_t> (frameSize_)); cbData_.shm_data = NULL;
    } // end IF
    frameSize_ = 0;
    if (topLevel_)
    {
      xdg_toplevel_destroy (topLevel_); topLevel_ = NULL;
    } // end IF
    if (shellSurface_)
    {
      xdg_surface_destroy (shellSurface_); shellSurface_ = NULL;
    } // end IF
    if (decoration_)
    {
      zxdg_toplevel_decoration_v1_destroy (decoration_); decoration_ = NULL;
    } // end IF
    if (cbData_.keyboard)
    {
      wl_keyboard_destroy (cbData_.keyboard); cbData_.keyboard = NULL;
    } // end IF
    if (cbData_.seat)
    {
      wl_seat_destroy (cbData_.seat); cbData_.seat = NULL;
    } // end IF
    if (cbData_.shm)
    {
      wl_shm_destroy (cbData_.shm); cbData_.shm = NULL;
    } // end IF
    if (cbData_.surface)
    {
      wl_surface_destroy (cbData_.surface); cbData_.surface = NULL;
    } // end IF
    if (cbData_.wm_base)
    {
      xdg_wm_base_destroy (cbData_.wm_base); cbData_.wm_base = NULL;
    } // end IF
    if (cbData_.xkb_context)
    {
      xkb_context_unref (cbData_.xkb_context); cbData_.xkb_context = NULL;
    } // end IF
    if (cbData_.xkb_keymap)
    {
      xkb_keymap_unref (cbData_.xkb_keymap); cbData_.xkb_keymap = NULL;
    } // end IF
    if (cbData_.xkb_state)
    {
      xkb_state_unref (cbData_.xkb_state); cbData_.xkb_state = NULL;
    } // end IF
    if (cbData_.decoration_manager)
    {
      zxdg_decoration_manager_v1_destroy (cbData_.decoration_manager); cbData_.decoration_manager = NULL;
    } // end IF
    if (cbData_.compositor)
    {
      wl_compositor_destroy (cbData_.compositor); cbData_.compositor = NULL;
    } // end IF
    if (cbData_.buffer)
    {
      wl_buffer_destroy (cbData_.buffer); cbData_.buffer = NULL;
    } // end IF
    if (closeDisplay_)
    { ACE_ASSERT (cbData_.display);
      wl_display_disconnect (cbData_.display);
      cbData_.display = NULL;
    } // end IF
    closeDisplay_ = false;
    cbData_.display = NULL;
    cbData_.formats.clear ();
  } // end IF

#if defined (_DEBUG)
  wl_log_set_handler_client (libacestream_vis_wayland_global_log_cb);
#endif // _DEBUG

  ACE_ASSERT (!cbData_.display);
  // *TODO*: remove type inferences
  if (configuration_in.waylandDisplay)
  {
    cbData_.display = configuration_in.waylandDisplay;
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: passive mode (display: %@)\n"),
                inherited::mod_->name (),
                cbData_.display));
  } // end IF
  else
  {
    cbData_.display = wl_display_connect (NULL);
    if (unlikely (!cbData_.display))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to wl_display_connect(NULL): \"%m\", aborting\n"),
                  inherited::mod_->name ()));
      return false;
    } // end IF
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: connected to Wayland display (%@)\n"),
                inherited::mod_->name (),
                cbData_.display));
    closeDisplay_ = true;
  } // end ELSE
  ACE_ASSERT (cbData_.display);

  struct wl_registry* registry_p = wl_display_get_registry (cbData_.display);
  ACE_ASSERT (registry_p);
  wl_registry_add_listener (registry_p,
                            &libacestream_vis_wayland_registry_listener,
                            &cbData_);
  wl_display_dispatch (cbData_.display);
  wl_display_roundtrip (cbData_.display);
  wl_registry_destroy (registry_p); registry_p = NULL;
  if (!cbData_.compositor || !cbData_.shm || !cbData_.wm_base)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to retrieve Wayland global handle(s) (display was: %@), aborting\n"),
                inherited::mod_->name (),
                cbData_.display));
    return false;
  } // end IF
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: retrieved wl_compositor|wl_shm|xdg_wm_base handles (%@,%@,%@)\n"),
              inherited::mod_->name (),
              cbData_.compositor, cbData_.shm, cbData_.wm_base));

  if (configuration_in.surface)
  { ACE_ASSERT (false); // *TODO*
//    surface_ = configuration_in.surface;
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: passive mode (display: %@, surface: %u)\n"),
                inherited::mod_->name (),
                cbData_.display, cbData_.surface));
  } // end IF
  else
  {
    cbData_.surface = wl_compositor_create_surface (cbData_.compositor);
    if (unlikely (!cbData_.surface))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to wl_compositor_create_surface(%@): \"%m\", aborting\n"),
                  inherited::mod_->name (),
                  cbData_.compositor));
      return false;
    } // end IF
    struct wl_callback* callback_p = wl_surface_frame (cbData_.surface);
    ACE_ASSERT (callback_p);
    wl_callback_add_listener (callback_p,
                              &libacestream_vis_wayland_wl_surface_frame_listener,
                              &cbData_);

//    ACE_ASSERT (cbData_.shell);
//    shellSurface_ = wl_shell_get_shell_surface (cbData_.shell, surface_);
    ACE_ASSERT (cbData_.wm_base);
    shellSurface_ = xdg_wm_base_get_xdg_surface (cbData_.wm_base,
                                                 cbData_.surface);
    if (unlikely (!shellSurface_))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to xdg_wm_base_get_xdg_surface(%@,%@): \"%m\", aborting\n"),
                  inherited::mod_->name (),
                  cbData_.wm_base, cbData_.surface));
      return false;
    } // end IF
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: created (shell) surfaces: %@,%@\n"),
                inherited::mod_->name (),
                cbData_.surface, shellSurface_));
  } // end ELSE
  ACE_ASSERT (shellSurface_);
  xdg_surface_add_listener (shellSurface_,
                            &libacestream_vis_wayland_xdg_surface_listener,
                            &cbData_);

//  wl_shell_surface_set_toplevel (shellSurface_);
  topLevel_ = xdg_surface_get_toplevel (shellSurface_);
  ACE_ASSERT (topLevel_);
  xdg_toplevel_add_listener (topLevel_,
                             &libacestream_vis_wayland_xdg_toplevel_listener,
                             &cbData_);

  xdg_toplevel_set_title (topLevel_,
                          ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_WAYLAND_WINDOW_DEFAULT_NAME_STRING));
  ACE_ASSERT (topLevel_);

  if (cbData_.decoration_manager)
  {
    decoration_ =
      zxdg_decoration_manager_v1_get_toplevel_decoration (cbData_.decoration_manager,
                                                          topLevel_);
    ACE_ASSERT (decoration_);
    zxdg_toplevel_decoration_v1_add_listener (decoration_,
                                              &libacestream_vis_wayland_decoration_listener,
                                              &cbData_);
    zxdg_toplevel_decoration_v1_set_mode (decoration_,
                                          ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
  } // end IF

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: display %@ ((shell) surface: %@,%@, toplevel surface: %@)\n"),
              inherited::mod_->name (),
              cbData_.display, cbData_.surface, shellSurface_, topLevel_));

  cbData_.xkb_context = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  ACE_ASSERT (cbData_.xkb_context);

  cbData_.fullscreen = this;
  cbData_.resize = this;

  return inherited::initialize (configuration_in,
                                allocator_in);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
bool
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::initialize_2 (__u32 format_in,
                                                             const Common_Image_Resolution_t& resolution_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::initialize_2"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::sessionData_);
  ACE_ASSERT (cbData_.shm);
  ACE_ASSERT (cbData_.surface);
  if (cbData_.shm_data)
  {
    ACE_OS::munmap (cbData_.shm_data, static_cast<size_t> (frameSize_)); cbData_.shm_data = NULL;
  } // end IF
  if (cbData_.buffer)
  {
    wl_buffer_destroy (cbData_.buffer); cbData_.buffer = NULL;
  } // end IF

  unsigned int width_i = resolution_in.width;
  unsigned int height_i = resolution_in.height;
  unsigned int depth_i =
    Stream_MediaFramework_Tools::v4lFormatToBitDepth (format_in) / 8;
  int stride_i = width_i * depth_i; // true for RGB
  frameSize_ = stride_i * height_i;
  if (!Stream_MediaFramework_Tools::isRGB (format_in))
    switch (format_in)
    {
      case V4L2_PIX_FMT_NV12:
      {
        stride_i = width_i;
        frameSize_ = stride_i * height_i * 3 / 2; // 1.5 * width * height
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown format (was: %u/%s), aborting\n"),
                    format_in, ACE_TEXT (Stream_MediaFramework_Tools::v4lFormatToString (format_in).c_str ())));
        return false;
      }
    } // end SWITCH

  static const char name_template[] =
    ACE_TEXT_ALWAYS_CHAR ("/libacestream_vis_wayland_shared_XXXXXX");
  const char* path_p = ACE_OS::getenv ("XDG_RUNTIME_DIR");
  if (!path_p)
  {
    errno = ENOENT;
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: environment variable \"XDG_RUNTIME_DIR\" not set: \"%m\", aborting\n"),
                inherited::mod_->name (),
                cbData_.display));
    return false;
  } // end IF
  char name_a[PATH_MAX];
  ACE_OS::strcpy (name_a, path_p);
  ACE_OS::strcat (name_a, name_template);
  int fd = ACE_OS::mkstemp (name_a);
  if (unlikely (fd == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to mkstemp(\"%s\"): \"%m\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (name_a)));
    return false;
  } // end IF
  if (unlikely (ACE_OS::ftruncate (fd, frameSize_) == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ftruncate(\"%s\"): \"%m\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (name_a)));
    ACE_OS::close (fd);
    return false;
  } // end IF

  cbData_.shm_data = ACE_OS::mmap (NULL,
                                   frameSize_,
                                   PROT_READ | PROT_WRITE,
                                   MAP_SHARED,
                                   fd,
                                   0);
  if (unlikely (cbData_.shm_data == MAP_FAILED))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to mmap(\"%s\"): \"%m\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (name_a)));
    ACE_OS::close (fd);
    return false;
  } // end IF

  struct wl_shm_pool* pool_p = wl_shm_create_pool (cbData_.shm,
                                                   fd,
                                                   frameSize_);
  ACE_ASSERT (pool_p);

  uint32_t format_i =
    Stream_MediaFramework_Tools::isRGB (format_in) ? Stream_Visualization_Tools::RGBDepthToWaylandFormat (depth_i)
                                                   : Stream_Visualization_Tools::V4LFormatToWaylandFormat (format_in);
  // sanity check: format supported at all ?
  if (unlikely (std::find (cbData_.formats.begin (),
                           cbData_.formats.end (),
                           format_i) == cbData_.formats.end ()))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: input format (was: %u) not supported, aborting\n"),
                inherited::mod_->name (),
                format_i));
    wl_shm_pool_destroy (pool_p);
    ACE_OS::close (fd);
    return false;
  } // end IF

  cbData_.buffer =
    wl_shm_pool_create_buffer (pool_p,
                               0,                 // offset
                               width_i, height_i,
                               stride_i,
                               format_i);
  if (unlikely (!cbData_.buffer))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to wl_shm_pool_create_buffer(): \"%m\", aborting\n"),
                inherited::mod_->name ()));
    wl_shm_pool_destroy (pool_p);
    ACE_OS::close (fd);
    return false;
  } // end IF
  wl_shm_pool_destroy (pool_p); pool_p = NULL;
  ACE_OS::close (fd); fd = ACE_INVALID_HANDLE;
//  wl_buffer_add_listener (cbData_.buffer,
//                          &libacestream_vis_wayland_buffer_listener,
//                          &cbData_);

  wl_surface_attach (cbData_.surface,
                     cbData_.buffer,
                     0,
                     0);
  wl_surface_commit (cbData_.surface);

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: initialized frame buffer (format: %u/%s, resolution: %ux%u)\n"),
              inherited::mod_->name (),
              format_in, ACE_TEXT (Stream_MediaFramework_Tools::v4lFormatToString (format_in).c_str ()),
              resolution_in.width, resolution_in.height));

  return true;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
int
Stream_Module_Vis_Wayland_Window_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::svc (void)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Vis_Wayland_Window_T::svc"));

  int result = -1;
  int result_2 = -1;
  ACE_Message_Block* message_block_p = NULL;
  ACE_Time_Value no_wait = ACE_OS::gettimeofday ();
  bool stop_processing = false;

  // step1: start processing data...
//   ACE_DEBUG ((LM_DEBUG,
//               ACE_TEXT ("entering processing loop...\n")));
  do
  {
    result = inherited::getq (message_block_p,
                              NULL/*&no_wait*/);
    if (likely (result == 0))
    { ACE_ASSERT (message_block_p);
      ACE_Message_Block::ACE_Message_Type message_type =
        message_block_p->msg_type ();
      if (message_type == ACE_Message_Block::MB_STOP)
      {
        // clean up
        message_block_p->release (); message_block_p = NULL;

        result_2 = 0; // OK

        break; // aborted
      } // end IF

      // process manually
      inherited::handleMessage (message_block_p,
                                stop_processing);
    } // end IF
    else if (result == -1)
    {
      int error = ACE_OS::last_error ();
      if (error != EWOULDBLOCK) // Win32: 10035
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Task::getq(): \"%m\", aborting\n"),
                    inherited::mod_->name ()));
        break;
      } // end IF
    } // end ELSE IF

    // session end ?
    if (unlikely (cbData_.escapeKeyWasPressed))
    { cbData_.escapeKeyWasPressed = false;
      if (isFullscreen_)
        toggle ();
      this->notify (STREAM_SESSION_MESSAGE_ABORT);
    } // end IF

    // session end complete ?
    if (unlikely (!cbData_.display))
      continue;
    result = wl_display_roundtrip (cbData_.display);
    if (unlikely (result == -1))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to wl_display_roundtrip(): \"%m\", aborting\n"),
                  inherited::mod_->name ()));
      break;
    } // end IF
  } while (true);

//done:
  return result_2;
}
