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

// #if defined (_DEBUG)
// #include "spa/debug/pod.h"
// #endif // _DEBUG

#include "ace/Log_Msg.h"
#include "ace/Message_Block.h"

#include "common_configuration.h"

#include "common_timer_manager_common.h"

#include "common_task_tools.h"

#include "stream_defines.h"
#include "stream_macros.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType>
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::Stream_Dev_Target_Pipewire_T (ISTREAM_T* stream_in)
 : inherited (stream_in)
 , inherited2 ()
 , CBData_ ()
 , events_ ()
 , listener_ ()
 , loop_ (NULL)
 , ourLoop_ (true)
 , PODBuffer_ ()
 , queue_ (0,    // max # slots; 0 --> unlimited
           NULL) // notification handle
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::Stream_Dev_Target_Pipewire_T"));

  inherited::msg_queue (&queue_);

  CBData_.buffer = NULL;
  CBData_.queue = inherited::msg_queue_;
  ACE_ASSERT (CBData_.queue);

  events_.version = PW_VERSION_STREAM_EVENTS;
  // events_.state_changed = acestream_dev_target_pw_on_stream_state_changed_cb,
  events_.param_changed = acestream_dev_target_pw_on_stream_param_changed_cb;
  events_.process = acestream_dev_target_pw_on_process_cb;

  // ACE_OS::memset (PODBuffer_, 0, sizeof (uint8_t[STREAM_DEV_PIPEWIRE_DEFAULT_POD_BUFFER_SIZE]));
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType>
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::~Stream_Dev_Target_Pipewire_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::~Stream_Dev_Target_Pipewire_T"));

  int result = queue_.deactivate ();
  if (unlikely (result == -1))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue::deactivate(): \"%m\", continuing\n"),
                inherited::mod_->name ()));
  result = queue_.flush ();
  if (unlikely (result == -1))
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue::flush(): \"%m\", continuing\n"),
                inherited::mod_->name ()));

  if (unlikely (CBData_.buffer))
    CBData_.buffer->release ();
  if (likely (ourLoop_ && CBData_.stream))
    pw_stream_destroy (CBData_.stream);
  if (likely (ourLoop_ && loop_))
    pw_main_loop_destroy (loop_);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType>
bool
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::initialize (const ConfigurationType& configuration_in,
                                                              Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::initialize"));

  int result = -1;

  if (inherited::isInitialized_)
  {
    result = queue_.deactivate ();
    if (unlikely (result == -1))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_Message_Queue::deactivate(): \"%m\", aborting\n"),
                  inherited::mod_->name ()));
      return false;
    } // end IF
    result = queue_.flush ();
    if (unlikely (result == -1))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_Message_Queue::flush(): \"%m\", aborting\n"),
                  inherited::mod_->name ()));
      return false;
    } // end IF

    if (unlikely (CBData_.buffer))
    {
      CBData_.buffer->release (); CBData_.buffer = NULL;
    } // end IF

    if (unlikely (ourLoop_ && CBData_.stream))
    {
      pw_stream_destroy (CBData_.stream); CBData_.stream = NULL;
    } // end IF

    if (likely (ourLoop_ && loop_))
    {
      pw_main_loop_destroy (loop_); loop_ = NULL;
    } // end IF
    ourLoop_ = true;
  } // end IF

  result = queue_.activate ();
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue::activate(): \"%m\", aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF

  ACE_ASSERT (!loop_);
  struct pw_properties* properties_p = NULL;
  ACE_ASSERT (configuration_in.pipewireConfiguration);
  if (configuration_in.pipewireConfiguration->loop)
  { ourLoop_ = false;
    // loop_ = configuration_in.pipewireConfiguration->loop;
    ACE_ASSERT (configuration_in.pipewireConfiguration->stream);
    CBData_.stream = configuration_in.pipewireConfiguration->stream;
    goto continue_;
  } // end IF
  loop_ = pw_main_loop_new (NULL);
  if (unlikely (!loop_))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to pw_main_loop_new(), aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF

  properties_p =
    pw_properties_new (PW_KEY_MEDIA_TYPE, ACE_TEXT_ALWAYS_CHAR ("Audio"),
                       PW_KEY_MEDIA_CATEGORY, ACE_TEXT_ALWAYS_CHAR ("Playback"),
                       PW_KEY_MEDIA_ROLE, ACE_TEXT_ALWAYS_CHAR ("Music"),
                       NULL);
  if (unlikely (!properties_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to pw_properties_new(), aborting\n"),
                inherited::mod_->name ()));
    pw_main_loop_destroy (loop_); loop_ = NULL;
    return false;
  } // end IF

  ACE_ASSERT (!CBData_.stream);
  CBData_.stream = pw_stream_new_simple (pw_main_loop_get_loop (loop_),
                                         ACE_TEXT_ALWAYS_CHAR ("audio-src"),
                                         properties_p,
                                         &events_,
                                         &CBData_);
  if (unlikely (!CBData_.stream))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to pw_stream_new_simple(), aborting\n"),
                inherited::mod_->name ()));
    pw_properties_free (properties_p);
    pw_main_loop_destroy (loop_); loop_ = NULL;
    return false;
  } // end IF

continue_:
  return inherited::initialize (configuration_in,
                                allocator_in);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType>
void
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::handleControlMessage (ControlMessageType& message_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::handleControlMessage"));

  switch (message_in.type ())
  {
    case STREAM_CONTROL_MESSAGE_ABORT:
    {
      unsigned int result = queue_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        return;
      } // end IF
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting: flushed %u data messages\n"),
                    inherited::mod_->name (),
                    result));
      else
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting\n"),
                    inherited::mod_->name ()));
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
          typename SessionMessageType>
void
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::handleDataMessage (DataMessageType*& message_inout,
                                                                     bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::handleDataMessage"));

  int result = -1;
  ACE_Message_Block* message_block_p = message_inout->duplicate ();
  if (unlikely (!message_block_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to DataMessageType::duplicate(): \"%m\", returning\n"),
                inherited::mod_->name ()));
    return;
  } // end IF

  result = queue_.enqueue (message_block_p, NULL);
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue::enqueue(): \"%m\", returning\n"),
                inherited::mod_->name ()));
    message_block_p->release (); message_block_p =NULL;
    return;
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType>
void
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                        bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::handleSessionMessage"));

  // don't care (implies yes per default, if part of a stream)
  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::isInitialized_);

  int result = -1;
  bool high_priority_b = false;

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
    {
      unsigned int result_2 = queue_.flush (false); // flush all data messages
      if (unlikely (result_2 == static_cast<unsigned int> (-1)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", continuing\n"),
                    inherited::mod_->name ()));
      else if (result_2 > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting session: flushed %u data messages\n"),
                    inherited::mod_->name (),
                    result_2));
      else
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting session\n"),
                    inherited::mod_->name ()));

      high_priority_b = true;
      goto end;
    }
    case STREAM_SESSION_MESSAGE_BEGIN:
    { // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      typename SessionMessageType::DATA_T::DATA_T& session_data_r =
        const_cast<typename SessionMessageType::DATA_T::DATA_T&> (inherited::sessionData_->getR ());
      ACE_ASSERT (!session_data_r.formats.empty ());
      struct Stream_MediaFramework_ALSA_MediaType media_type_s;
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);

      CBData_.frameSize =
        (snd_pcm_format_width (media_type_s.format) / 8) * media_type_s.channels;

      bool lock_activate_was_b =
        inherited::TASK_BASE_T::TASK_BASE_T::lockActivate_;
      struct spa_pod_builder POD_builder_s =
        SPA_POD_BUILDER_INIT (PODBuffer_, sizeof (PODBuffer_));
      const struct spa_pod* parameters_a[1];
      struct spa_audio_info_raw audio_info_raw_s;
      enum pw_stream_flags stream_flags_e =
        static_cast<enum pw_stream_flags> (PW_STREAM_FLAG_AUTOCONNECT |
                                           PW_STREAM_FLAG_MAP_BUFFERS |
                                           PW_STREAM_FLAG_RT_PROCESS);

      if (!ourLoop_)
      { ACE_ASSERT (inherited::configuration_->pipewireConfiguration->loop);
        pw_thread_loop_lock (inherited::configuration_->pipewireConfiguration->loop);
        // pw_stream_disconnect (CBData_.stream);
        pw_stream_add_listener (CBData_.stream,
                                &listener_,
                                &events_,
                                &CBData_);
        pw_thread_loop_unlock (inherited::configuration_->pipewireConfiguration->loop);
        goto continue_;
      } // end IF

      ACE_OS::memset (&audio_info_raw_s, 0, sizeof (struct spa_audio_info_raw));
      audio_info_raw_s.channels = media_type_s.channels;
      audio_info_raw_s.format =
        Stream_MediaFramework_ALSA_Tools::ALSAFormatToPipewireFormat (media_type_s.format);
      audio_info_raw_s.position[0] = SPA_AUDIO_CHANNEL_FL;
      audio_info_raw_s.position[1] = SPA_AUDIO_CHANNEL_FR;
      audio_info_raw_s.rate = media_type_s.rate;
      parameters_a[0] = spa_format_audio_raw_build (&POD_builder_s,
                                                    SPA_PARAM_EnumFormat,
                                                    &audio_info_raw_s);
      ACE_ASSERT (parameters_a[0]);
// #if defined (_DEBUG)
//       spa_debug_pod (0, NULL, parameters_a[0]);
// #endif // _DEBUG
      ACE_ASSERT (CBData_.stream);
      result = pw_stream_connect (CBData_.stream,
                                  PW_DIRECTION_OUTPUT,
                                  PW_ID_ANY,
                                  stream_flags_e,
                                  parameters_a, 1);
      if (unlikely (result < 0))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to pw_stream_connect(), aborting\n"),
                    inherited::mod_->name ()));
        goto error;
      } // end IF

      queue_.activate ();

      inherited::threadCount_ = 1;
      inherited::lockActivate_ = false;

      result = inherited::TASK_BASE_T::open (NULL);
      if (unlikely (result == -1))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to Common_Task_Base_T::open(), aborting\n"),
                      inherited::mod_->name ()));
          inherited::lockActivate_ = lock_activate_was_b;
          inherited::threadCount_ = 0;
          goto error;
        } // end IF
      inherited::lockActivate_ = lock_activate_was_b;
      inherited::threadCount_ = 0;
      ACE_ASSERT (inherited::threadIds_.size () == 1);

continue_:
      break;

error:
      this->notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      if (high_priority_b || !inherited::configuration_->waitForDataOnEnd)
        queue_.flush (false); // flush all data messages

      if (inherited::configuration_->waitForDataOnEnd)
        queue_.waitForIdleState ();
      queue_.deactivate ();

      if (!ourLoop_)
      {
        spa_hook_remove (&listener_);
        goto continue_2;
      } // end IF
      ACE_ASSERT (loop_);
      pw_main_loop_quit (loop_);

      inherited::wait (false); // do not wait for message queue

continue_2:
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
          typename SessionMessageType>
int
Stream_Dev_Target_Pipewire_T<ACE_SYNCH_USE,
                             TimePolicyType,
                             ConfigurationType,
                             ControlMessageType,
                             DataMessageType,
                             SessionMessageType>::svc (void)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Dev_Target_Pipewire_T::svc"));

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0A00) // _WIN32_WINNT_WIN10
  Common_Error_Tools::setThreadName (inherited::threadName_,
                                     NULL);
#else
  Common_Error_Tools::setThreadName (inherited::threadName_,
                                     0);
#endif // _WIN32_WINNT_WIN10
#endif // ACE_WIN32 || ACE_WIN64
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: (%s): worker thread (id: %t, group: %d) starting\n"),
              inherited::mod_->name (),
              ACE_TEXT (inherited::threadName_.c_str ()),
              inherited::grp_id_));

  int result = -1;

  ACE_ASSERT (loop_);
  result = pw_main_loop_run (loop_);
  if (unlikely (result < 0))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to pw_main_loop_run(), aborting\n"),
                  inherited::mod_->name ()));
      this->notify (STREAM_SESSION_MESSAGE_ABORT);
    } // end IF

  pw_stream_destroy (CBData_.stream); CBData_.stream = NULL;

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: (%s): worker thread (id: %t, group: %d) leaving\n"),
              inherited::mod_->name (),
              ACE_TEXT (inherited::threadName_.c_str ()),
              inherited::grp_id_));

  return result;
}
