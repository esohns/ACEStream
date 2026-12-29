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

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "avrt.h"
#else
#define ALSA_PCM_NEW_HW_PARAMS_API
extern "C"
{
#include "alsa/asoundlib.h"
}
#endif // ACE_WIN32 || ACE_WIN64

#include <algorithm>

#include "ace/Log_Msg.h"

#include "common_time_common.h"
#include "common_timer_manager_common.h"

#include "stream_defines.h"
#include "stream_macros.h"
#include "stream_tools.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#include "stream_lib_alsa_common.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_misc_defines.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::Stream_Module_Delay_T (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , availableTokens_ (0)
 , baseNumberOfTokens_ (0)
 , blockSize_ (0)
 , condition_ (inherited::lock_)
 , isFirstDispatchingThread_ (true)
 , queue_ (0,     // max # slots --> unlimited
           NULL)  // notification handle
 , queue_2_ (0,    // max # slots --> unlimited
             NULL) // notification handle
 , resetTimeoutHandler_ (this)
 , resetTimeoutHandlerId_ (-1)
 , resizeOccured_ (false)
#if defined (ACE_WIN32) || defined (ACE_WIN64)
 , task_ (ACE_INVALID_HANDLE)
 , task_2_ (ACE_INVALID_HANDLE)
#endif // ACE_WIN32 || ACE_WIN64
 , adaptiveState_ ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::Stream_Module_Delay_T"));

  // set group id for worker thread(s)
  // *TODO*: pass this in from outside
  inherited::grp_id (STREAM_MODULE_TASK_GROUP_ID);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::handleControlMessage (ControlMessageType& message_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::handleControlMessage"));

  switch (message_in.type ())
  {
    case STREAM_CONTROL_MESSAGE_ABORT:
    {
      unsigned int result = queue_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", continuing\n"),
                    inherited::mod_->name ()));
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting: flushed %u inbound data messages\n"),
                    inherited::mod_->name (),
                    result));

      result = queue_2_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", continuing\n"),
                    inherited::mod_->name ()));
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting: flushed %u outbound data messages\n"),
                    inherited::mod_->name (),
                    result));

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
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::handleDataMessage (DataMessageType*& message_inout,
                                                        bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::handleDataMessage"));

  passMessageDownstream_out = false;

  int result = queue_.enqueue_tail (message_inout, NULL);
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue_T::enqueue_tail(): \"%m\", aborting\n"),
                inherited::mod_->name ()));
    message_inout->release (); message_inout = NULL;
    goto error;
  } // end IF

  return;

error:
  inherited::notify (STREAM_SESSION_MESSAGE_ABORT);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                           bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::handleSessionMessage"));

  // don't care (implies yes per default, if part of a stream)
  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (message_inout);
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);

  Common_ITimerCBBase* itimer_p =
    (inherited::configuration_->timerManager ? inherited::configuration_->timerManager
                                             : COMMON_TIMERMANAGER_SINGLETON::instance ());
  ACE_ASSERT (itimer_p);
  bool high_priority_b = false;

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
    {
      unsigned int result = queue_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", continuing\n"),
                    inherited::mod_->name ()));
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting: flushed %u inbound data messages\n"),
                    inherited::mod_->name (),
                    result));

      result = queue_2_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", continuing\n"),
                    inherited::mod_->name ()));
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: aborting: flushed %u outbound data messages\n"),
                    inherited::mod_->name (),
                    result));

      high_priority_b = true;
      goto end;
    }
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      typename SessionMessageType::DATA_T::DATA_T& session_data_r =
        const_cast<typename SessionMessageType::DATA_T::DATA_T&> (inherited::sessionData_->getR ());
      ACE_UINT64 average_bytes_per_second_i;
      float token_factor_f =
        inherited::configuration_->delayConfiguration->tokenFactor;
      ACE_Time_Value interval =
        inherited::configuration_->delayConfiguration->interval;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      struct _AMMediaType media_type_s;
      struct tWAVEFORMATEX* waveformatex_p = NULL;
#else
      struct Stream_MediaFramework_ALSA_MediaType media_type_s;
      struct Stream_MediaFramework_V4L_MediaType media_type_2;
#endif // ACE_WIN32 || ACE_WIN64

      if (inherited::configuration_->delayConfiguration->mode != STREAM_MISCELLANEOUS_DELAY_MODE_INVALID)
        goto continue_;

      // *TODO*: this assumes audio input; move this block to a template specialization
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_WaveFormatEx));
      waveformatex_p =
        reinterpret_cast<struct tWAVEFORMATEX*> (media_type_s.pbFormat);
      ACE_ASSERT (waveformatex_p);
      average_bytes_per_second_i = waveformatex_p->nAvgBytesPerSec;
      blockSize_ = waveformatex_p->nBlockAlign;
      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      average_bytes_per_second_i =
        media_type_s.rate                                *
        (snd_pcm_format_width (media_type_s.format) / 8) *
        media_type_s.channels;
      blockSize_ = (snd_pcm_format_width (media_type_s.format) / 8) *
                   media_type_s.channels;
#endif // ACE_WIN32 || ACE_WIN64
      baseNumberOfTokens_ =
        static_cast<ACE_UINT64> (average_bytes_per_second_i * (static_cast<float> (STREAM_MISC_DEFAULT_DELAY_AUDIO_INTERVAL_US) / 1000000.0f));
      availableTokens_ = baseNumberOfTokens_;
      token_factor_f =
        token_factor_f ? token_factor_f : STREAM_MISC_DEFAULT_DELAY_AUDIO_TOKEN_MULTIPLIER_F;
      availableTokens_ = static_cast<ACE_UINT64> (availableTokens_ * token_factor_f);
      inherited::configuration_->delayConfiguration->averageTokensPerInterval =
        availableTokens_;
      interval = ACE_Time_Value (0, STREAM_MISC_DEFAULT_DELAY_AUDIO_INTERVAL_US);
      inherited::configuration_->delayConfiguration->mode =
        STREAM_MISCELLANEOUS_DELAY_MODE_BYTES;
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: setting mode %d for audio (avg. #tokens/interval: %Q)...\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->delayConfiguration->mode,
                  inherited::configuration_->delayConfiguration->averageTokensPerInterval));

continue_:
      if (inherited::configuration_->delayConfiguration->adaptiveTokenFactor)
      {
        adaptiveState_.currentFactor =
          inherited::configuration_->delayConfiguration->tokenFactor;
        adaptiveState_.underrunCount = 0;
        adaptiveState_.successCount = 0;
        adaptiveState_.lastAdjustmentTickId = 0;
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: adaptive token factor enabled (initial: %.2f, range: [%.2f, %.2f])\n"),
                    inherited::mod_->name (),
                    adaptiveState_.currentFactor,
                    inherited::configuration_->delayConfiguration->minTokenFactor,
                    inherited::configuration_->delayConfiguration->maxTokenFactor));
      } // end IF

      switch (inherited::configuration_->delayConfiguration->mode)
      {
        case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
        {
          // ACE_FALLTHROUGH;
        }
        case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
        {
          // ACE_FALLTHROUGH;
        }
        case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
        case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
        { ACE_ASSERT (inherited::configuration_->delayConfiguration->averageTokensPerInterval);
          availableTokens_ =
            inherited::configuration_->delayConfiguration->averageTokensPerInterval;

          if (unlikely (interval == ACE_Time_Value::zero))
          {
            float frame_rate_f;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
            ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
            inherited2::getMediaType (session_data_r.formats.back (),
                                      STREAM_MEDIATYPE_VIDEO,
                                      media_type_s);
            frame_rate_f =
              Stream_MediaFramework_DirectShow_Tools::toFramerate (media_type_s);
            Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
            inherited2::getMediaType (session_data_r.formats.back (),
                                      STREAM_MEDIATYPE_VIDEO,
                                      media_type_2);
            frame_rate_f =
              media_type_2.frameRate.numerator / static_cast<float> (media_type_2.frameRate.denominator);
#endif // ACE_WIN32 || ACE_WIN64
            ACE_ASSERT (frame_rate_f > 0.0f);

            ACE_DEBUG ((LM_WARNING,
                        ACE_TEXT ("%s: deducing scheduler interval from (video) frame rate (was: %.2f)...\n"),
                        inherited::mod_->name (),
                        frame_rate_f));

            interval =
              ACE_Time_Value (0, static_cast<suseconds_t> ((1.0f / frame_rate_f) * 1000000.0f));
          } // end IF

          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), aborting\n"),
                      inherited::mod_->name (),
                      inherited::configuration_->delayConfiguration->mode));
          goto error;
        }
      } // end SWITCH

      // schedule the delay interval timer
      resetTimeoutHandlerId_ =
        itimer_p->schedule_timer (&resetTimeoutHandler_, // event handler handle
                                  NULL,                  // asynchronous completion token
                                  interval,              // delay
                                  interval);             // interval
      if (unlikely (resetTimeoutHandlerId_ == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Common_ITimerCBBase::schedule_timer(%#T): \"%m\", aborting\n"),
                    inherited::mod_->name (),
                    &interval));
        goto error;
      } // end IF
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: scheduled interval timer (%#T, id: %d)\n"),
                  inherited::mod_->name (),
                  &interval,
                  resetTimeoutHandlerId_));

      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: mode: %d, #tokens/interval: %Q\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->delayConfiguration->mode,
                  inherited::configuration_->delayConfiguration->averageTokensPerInterval));

      // *NOTE*: this prevents a race condition in svc()
      { ACE_GUARD (ACE_Thread_Mutex, aGuard, inherited::lock_);
        inherited::threadCount_ = 2;
        bool lock_activate_was_b = inherited::TASK_BASE_T::TASK_BASE_T::lockActivate_;
        inherited::lockActivate_ = false;
        if (unlikely (inherited::open (NULL) == -1))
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
        ACE_ASSERT (!inherited::threadIds_.empty ());
      } // end lock scope

      break;

error:
      this->notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_RESIZE:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::configuration_);
      if (!inherited::configuration_->handleResize)
        break;

      resizeOccured_ = true;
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
                    ACE_TEXT ("%s: resizing: flushed %u inbound data messages\n"),
                    inherited::mod_->name (),
                    result));

      result = queue_2_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        return;
      } // end IF
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: resizing: flushed %u outbound data messages\n"),
                    inherited::mod_->name (),
                    result));

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      //if (inherited::configuration_->waitForDataOnEnd)
      //{
      //  queue_.waitForIdleState ();
      //  queue_2_.waitForIdleState ();
      //  // wait for the next (i.e. at least one-) dispatch cycle to complete
      //  int result;
      //  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::lock_);
      //    result = condition_.wait (NULL);
      //    if (unlikely (result == -1))
      //      ACE_DEBUG ((LM_ERROR,
      //                  ACE_TEXT ("%s: failed to ACE_SYNCH_CONDITION::wait(): \"%m\", continuing\n"),
      //                  inherited::mod_->name ()));
      //  } // end lock scope
      //} // end IF

      // *NOTE*: the inbound-processing thread will stop() the outbound-processing
      //         thread (see below)
      // *TODO*: waiting here is problematic, because this blocks the source
      //         module; OTOH failing to wait here will rip state out from under
      //         any downstream module(s)...
      stop (true,                                                                              // inbound- ?
            true,                                                                              // wait ?
            high_priority_b ? high_priority_b : !inherited::configuration_->waitForDataOnEnd); // high priority ?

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
          typename MediaType,
          typename UserDataType>
bool
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::initialize (const ConfigurationType& configuration_in,
                                                 Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::initialize"));

  if (unlikely (inherited::isInitialized_))
  {
    availableTokens_ = 0;
    baseNumberOfTokens_ = 0;
    blockSize_ = 0;
    isFirstDispatchingThread_ = true;
    resizeOccured_ = false;
    ACE_OS::memset (&adaptiveState_, 0, sizeof (struct AdaptiveState));
  } // end IF

  return inherited::initialize (configuration_in,
                                allocator_in);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::reset ()
{
  //STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::reset"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);

  int result;
  static ACE_UINT64 tick_id_s = 0;
  ++tick_id_s;
  float new_factor;
  bool adjust_b = false;

  if (!inherited::configuration_->delayConfiguration->adaptiveTokenFactor ||
      ((tick_id_s - adaptiveState_.lastAdjustmentTickId) < 10)) // adjust (at most) every 10 ticks
    goto continue_;

  if (adaptiveState_.underrunCount >= inherited::configuration_->delayConfiguration->underrunThreshold)
  {
    // increase factor to supply more tokens
    new_factor =
      std::min (adaptiveState_.currentFactor * 1.05f, // increase by 5%
                inherited::configuration_->delayConfiguration->maxTokenFactor);
    if (new_factor != adaptiveState_.currentFactor)
    {
      adjust_b = true;
      //ACE_DEBUG ((LM_WARNING,
      //            ACE_TEXT ("%s: underruns detected (%u), increasing tokenFactor: %.2f -> %.2f\n"),
      //            inherited::mod_->name (),
      //            adaptiveState_.underrunCount,
      //            adaptiveState_.currentFactor,
      //            new_factor));
    } // end IF
    adaptiveState_.underrunCount = 0;
  } // end IF
  else if (adaptiveState_.successCount >= 5) // plenty of tokens available for 5 ticks
  {
    // decrease factor to tighten isochronicity
    new_factor =
      std::max (adaptiveState_.currentFactor * 0.98f, // decrease by 2%
                inherited::configuration_->delayConfiguration->minTokenFactor);
    if (new_factor != adaptiveState_.currentFactor)
    {
      adjust_b = true;
      //ACE_DEBUG ((LM_DEBUG,
      //            ACE_TEXT ("%s: tokens available (%u ticks), decreasing tokenFactor: %.2f -> %.2f\n"),
      //            inherited::mod_->name (),
      //            adaptiveState_.successCount,
      //            adaptiveState_.currentFactor,
      //            new_factor));
    }
    adaptiveState_.successCount = 0;
  } // end ELSE IF

  if (unlikely (adjust_b))
  {
    // recompute average tokens per interval with new factor
    inherited::configuration_->delayConfiguration->averageTokensPerInterval =
      static_cast<ACE_UINT64> (baseNumberOfTokens_ * new_factor);
    // make sure there is some progress
    if (!inherited::configuration_->delayConfiguration->averageTokensPerInterval)
      inherited::configuration_->delayConfiguration->averageTokensPerInterval = 1;

    adaptiveState_.currentFactor = new_factor;
    adaptiveState_.lastAdjustmentTickId = tick_id_s;
  } // end IF

continue_:
  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::lock_);
    availableTokens_ =
      (inherited::configuration_->delayConfiguration->catchUp ? availableTokens_ + inherited::configuration_->delayConfiguration->averageTokensPerInterval
                                                              : inherited::configuration_->delayConfiguration->averageTokensPerInterval);

    result = condition_.broadcast ();
    if (unlikely (result == -1))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_SYNCH_CONDITION::broadcast(): \"%m\", continuing\n"),
                  inherited::mod_->name ()));
  } // end lock scope
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::stop (bool stopInbound_in,
                                           bool waitForCompletion_in,
                                           bool highPriority_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::stop"));

  ACE_Message_Block* message_block_p = NULL;
  int result;

  if (unlikely (!stopInbound_in))
    goto outbound;

  // enqueue a control message
  ACE_NEW_NORETURN (message_block_p,
                    ACE_Message_Block (0,                                  // size
                                       ACE_Message_Block::MB_STOP,         // type
                                       NULL,                               // continuation
                                       NULL,                               // data
                                       NULL,                               // buffer allocator
                                       NULL,                               // locking strategy
                                       ACE_DEFAULT_MESSAGE_BLOCK_PRIORITY, // priority
                                       ACE_Time_Value::zero,               // execution time
                                       ACE_Time_Value::max_time,           // deadline time
                                       NULL,                               // data block allocator
                                       NULL));                             // message allocator
  if (unlikely (!message_block_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate ACE_Message_Block: \"%m\", returning\n"),
                inherited::mod_->name ()));
    return;
  } // end IF

  result = (highPriority_in ? queue_.enqueue_head (message_block_p, NULL) :
                              queue_.enqueue_tail (message_block_p, NULL));
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue_T::%s(): \"%m\", continuing\n"),
                inherited::mod_->name (),
                (highPriority_in ? ACE_TEXT ("enqueue_head") : ACE_TEXT ("enqueue_tail"))));
    message_block_p->release (); message_block_p = NULL;
  } // end IF  
  message_block_p = NULL;

  goto continue_;

outbound:
  // enqueue a control message
  ACE_NEW_NORETURN (message_block_p,
                    ACE_Message_Block (0,                                  // size
                                       ACE_Message_Block::MB_STOP,         // type
                                       NULL,                               // continuation
                                       NULL,                               // data
                                       NULL,                               // buffer allocator
                                       NULL,                               // locking strategy
                                       ACE_DEFAULT_MESSAGE_BLOCK_PRIORITY, // priority
                                       ACE_Time_Value::zero,               // execution time
                                       ACE_Time_Value::max_time,           // deadline time
                                       NULL,                               // data block allocator
                                       NULL));                             // message allocator
  if (unlikely (!message_block_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate ACE_Message_Block: \"%m\", returning\n"),
                inherited::mod_->name ()));
    return;
  } // end IF

  result = (highPriority_in ? queue_2_.enqueue_head (message_block_p, NULL) :
                              queue_2_.enqueue_tail (message_block_p, NULL));
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Message_Queue_T::%s(): \"%m\", continuing\n"),
                inherited::mod_->name (),
                (highPriority_in ? ACE_TEXT ("enqueue_head") : ACE_TEXT ("enqueue_tail"))));
    message_block_p->release (); message_block_p = NULL;
  } // end IF  

continue_:
  if (waitForCompletion_in)
  {
    Common_ITask* itask_p = this;
    itask_p->wait (true); // wait for message queue(s) ?
  } // end IF
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
int
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::svc (void)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::svc"));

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

  ACE_Message_Block* message_block_p = NULL;
  int result = -1;
  int error = -1;
  bool dispatch_outbound_queue_b = false;

  { ACE_GUARD_RETURN (ACE_Thread_Mutex, aGuard, inherited::lock_, -1);
    if (isFirstDispatchingThread_)
    {
      isFirstDispatchingThread_ = false;
      dispatch_outbound_queue_b = true;
    } // end IF
  } // end lock scope
  if (dispatch_outbound_queue_b)
  {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    if (unlikely (inherited::configuration_->delayConfiguration->isMultimediaTask))
    {
      DWORD task_index_i = 0;
      ACE_ASSERT (task_2_ == ACE_INVALID_HANDLE);
      task_2_ =
        AvSetMmThreadCharacteristicsA (ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_WASAPI_RENDER_DEFAULT_TASKNAME),
                                       &task_index_i);
      if (unlikely (!task_2_))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to AvSetMmThreadCharacteristicsA(\"%s\"): \"%s\", aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (STREAM_LIB_WASAPI_RENDER_DEFAULT_TASKNAME),
                    ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
        result = -1;
        goto done_2;
      } // end IF
    } // end IF
#endif // ACE_WIN32 || ACE_WIN64

    result = svc_2 ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
    if (unlikely (inherited::configuration_->delayConfiguration->isMultimediaTask))
    { ACE_ASSERT (task_2_ != ACE_INVALID_HANDLE);
      AvRevertMmThreadCharacteristics (task_2_);
      task_2_ = ACE_INVALID_HANDLE;
    } // end IF
#endif // ACE_WIN32 || ACE_WIN64

    goto done_2;
  } // end IF

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (unlikely (inherited::configuration_->delayConfiguration->isMultimediaTask))
  {
    DWORD task_index_i = 0;
    ACE_ASSERT (task_ == ACE_INVALID_HANDLE);
    task_ =
      AvSetMmThreadCharacteristicsA (ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_WASAPI_RENDER_DEFAULT_TASKNAME),
                                     &task_index_i);
    if (unlikely (!task_))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to AvSetMmThreadCharacteristicsA(\"%s\"): \"%s\", aborting\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (STREAM_LIB_WASAPI_RENDER_DEFAULT_TASKNAME),
                  ACE_TEXT (Common_Error_Tools::errorToString (::GetLastError (), false, false).c_str ())));
      result = -1;
      goto done;
    } // end IF
  } // end IF
#endif // ACE_WIN32 || ACE_WIN64

  do
  {
    result = queue_.dequeue_head (message_block_p, NULL);
    if (unlikely (result == -1))
    {
      error = ACE_OS::last_error ();
      //if (error == ETIME)
      //  goto continue_;

      if (unlikely (error != ESHUTDOWN))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: worker thread %t failed to ACE_Message_Queue_T::dequeue_head(): \"%m\", aborting\n"),
                    inherited::mod_->name ()));
        break;
      } // end IF
      result = 0; // OK, queue has been deactivate()d
      break;
    } // end IF
    ACE_ASSERT (message_block_p);

    if (unlikely (message_block_p->msg_type () == ACE_Message_Block::MB_STOP))
    {
      message_block_p->release (); message_block_p = NULL;
      break; // done
    } // end IF

    dispatch (message_block_p);
    message_block_p = NULL;
  } while (true);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (unlikely (inherited::configuration_->delayConfiguration->isMultimediaTask))
  { ACE_ASSERT (task_ != ACE_INVALID_HANDLE);
    AvRevertMmThreadCharacteristics (task_);
    task_ = ACE_INVALID_HANDLE;
  } // end IF
done:
#endif // ACE_WIN32 || ACE_WIN64

  stop (false,                                         // inbound ?
        false,                                         // wait ?
        !inherited::configuration_->waitForDataOnEnd); // high priority ?
  inherited::thr_mgr ()->join (inherited::threadIds_[0].id (), NULL);

  if (likely (resetTimeoutHandlerId_ != -1))
  {
    Common_ITimerCBBase* itimer_p =
      (inherited::configuration_->timerManager ? inherited::configuration_->timerManager
                                               : COMMON_TIMERMANAGER_SINGLETON::instance ());
    ACE_ASSERT (itimer_p);

    const void* act_p = NULL;
    result = itimer_p->cancel_timer (resetTimeoutHandlerId_,
                                     &act_p);
    if (unlikely (result <= 0))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Common_ITimerCBBase::cancel_timer(%d): \"%m\", continuing\n"),
                  inherited::mod_->name (),
                  resetTimeoutHandlerId_));
    else
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: cancelled interval timer (id was: %d)\n"),
                  inherited::mod_->name (),
                  resetTimeoutHandlerId_));
    resetTimeoutHandlerId_ = -1;
  } // end IF

done_2:
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: (%s): worker thread (id: %t, group: %d) leaving\n"),
              inherited::mod_->name (),
              ACE_TEXT (inherited::threadName_.c_str ()),
              inherited::grp_id_));

  return result;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
int
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::svc_2 (void)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::svc_2"));

  ACE_Message_Block* message_block_p = NULL;
  int result, result_2;
  int error;

  do
  {
    result = queue_2_.dequeue_head (message_block_p, NULL);
    if (unlikely (result == -1))
    {
      error = ACE_OS::last_error ();
      //if (error == ETIME)
      //  goto continue_;

      if (unlikely (error != ESHUTDOWN))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: worker thread %t failed to ACE_Message_Queue_T::dequeue_head(): \"%m\", aborting\n"),
                    inherited::mod_->name ()));
        return -1;
      } // end IF
      result = 0; // OK, queue has been deactivate()d
      break;
    } // end IF
    ACE_ASSERT (message_block_p);

    if (unlikely (message_block_p->msg_type () == ACE_Message_Block::MB_STOP))
    {
      message_block_p->release (); message_block_p = NULL;
      result = 0; // OK, received STOP message
      break;
    } // end IF

    result_2 = inherited::put_next (message_block_p, NULL);
    if (unlikely (result_2 == -1))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_Task::put_next(): \"%m\", aborting\n"),
                  inherited::mod_->name ()));
      message_block_p->release (); message_block_p = NULL;
      break;
    } // end IF
    message_block_p = NULL;
  } while (true);

  return result;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_T<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::dispatch (ACE_Message_Block* messageBlock_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_T::dispatch"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);
  ACE_ASSERT (messageBlock_in);

  int result;
  ACE_UINT64 tokens_to_dispatch_i;
  size_t total_length_i = 0;

continue_:
  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::lock_);
    while (!availableTokens_)
    {
      if (inherited::configuration_->delayConfiguration->adaptiveTokenFactor)
      {
        ++adaptiveState_.underrunCount;
        //ACE_DEBUG ((LM_WARNING,
        //            ACE_TEXT ("%s: token underrun (count: %u), waiting for reset...\n"),
        //            inherited::mod_->name (),
        //            adaptiveState_.underrunCount));
      } // end IF

      result = condition_.wait (NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_SYNCH_CONDITION::wait(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        messageBlock_in->release ();
        return;
      } // end IF
    } // end WHILE

    switch (inherited::configuration_->delayConfiguration->mode)
    {
      case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
      case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
      {
        total_length_i = messageBlock_in->total_length ();
        tokens_to_dispatch_i = std::min (total_length_i, availableTokens_);
        availableTokens_ -= tokens_to_dispatch_i;

        if (inherited::configuration_->delayConfiguration->adaptiveTokenFactor &&
            availableTokens_ > (inherited::configuration_->delayConfiguration->averageTokensPerInterval / 2))
          ++adaptiveState_.successCount;

        break;
      }
      case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
      case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
      {
        tokens_to_dispatch_i = 1;
        --availableTokens_;

        if (inherited::configuration_->delayConfiguration->adaptiveTokenFactor &&
            (availableTokens_ > 0))
          ++adaptiveState_.successCount;

        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), returning\n"),
                    inherited::mod_->name (),
                    inherited::configuration_->delayConfiguration->mode));
        messageBlock_in->release ();
        return;
      }
    } // end SWITCH
  } // end lock scope

  switch (inherited::configuration_->delayConfiguration->mode)
  {
    case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
    case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
    {
      ACE_Message_Block* message_block_2 = messageBlock_in;
      if (blockSize_ > 0)  // align to block size ?
        tokens_to_dispatch_i = ((tokens_to_dispatch_i < blockSize_ ? blockSize_ : tokens_to_dispatch_i) / blockSize_) * blockSize_;
      if (tokens_to_dispatch_i < total_length_i)
      {
        message_block_2 = Stream_Tools::get (tokens_to_dispatch_i,
                                             messageBlock_in,
                                             messageBlock_in);
        if (unlikely (!message_block_2))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to Stream_Tools::get(%Q), returning\n"),
                      inherited::mod_->name (),
                      tokens_to_dispatch_i));
          messageBlock_in->release ();
          return;
        } // end IF
      } // end IF

      if (unlikely (resizeOccured_))
      {
        resizeOccured_ = false;
        if (messageBlock_in != message_block_2)
          messageBlock_in->release ();
        message_block_2->release (); message_block_2 = NULL;
        return;
      } // end IF

      result = queue_2_.enqueue_tail (message_block_2, NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Message_Queue_T::enqueue_tail(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        if (messageBlock_in != message_block_2)
          messageBlock_in->release ();
        message_block_2->release ();
        return;
      } // end IF

      if (tokens_to_dispatch_i < total_length_i)
      {
        goto continue_;
        // *WARNING*: iff the queue is now full (i.e. more data has arrived in
        //            the meantime), this blocks forever
        //            --> just wait for more tokens
        // result = queue_.enqueue_head (messageBlock_in, NULL);
        // if (unlikely (result == -1))
        // {
        //   ACE_DEBUG ((LM_ERROR,
        //               ACE_TEXT ("%s: failed to ACE_Message_Queue::enqueue_head(): \"%m\", returning\n"),
        //               inherited::mod_->name ()));
        //   messageBlock_in->release ();
        //   return;
        // } // end IF
      } // end IF

      break;
    }
    case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
    case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
    {
      if (unlikely (resizeOccured_))
      {
        resizeOccured_ = false;
        messageBlock_in->release ();
        return;
      } // end IF

      result = queue_2_.enqueue_tail (messageBlock_in, NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Message_Queue_T::enqueue_tail(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        messageBlock_in->release ();
        return;
      } // end IF
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), returning\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->delayConfiguration->mode));
      messageBlock_in->release ();
      return;
    }
  } // end SWITCH
}

//////////////////////////////////////////

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
Stream_Module_Delay_2<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::Stream_Module_Delay_2 (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , availableTokens_ (0)
 , condition_ (inherited::lock_)
 , resetTimeoutHandler_ (this)
 , resetTimeoutHandlerId_ (-1)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_2::Stream_Module_Delay_2"));

}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_2<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::handleDataMessage (DataMessageType*& message_inout,
                                                        bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_2::handleDataMessage"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);

  passMessageDownstream_out = false;

  int result;
  ACE_UINT64 tokens_to_dispatch_i;
  size_t total_length_i;
  ACE_Message_Block* message_block_p = message_inout;
  message_inout = NULL;

continue_:
  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::lock_);
    while (!availableTokens_)
    {
      result = condition_.wait (NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_SYNCH_CONDITION::wait(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        message_block_p->release ();
        return;
      } // end IF
    } // end WHILE

    switch (inherited::configuration_->delayConfiguration->mode)
    {
      case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
      case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
      {
        total_length_i = message_block_p->total_length ();
        tokens_to_dispatch_i = std::min (total_length_i, availableTokens_);
        availableTokens_ -= tokens_to_dispatch_i;
        break;
      }
      case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
      case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
      {
        tokens_to_dispatch_i = 1;
        --availableTokens_;
        break;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), returning\n"),
                    inherited::mod_->name (),
                    inherited::configuration_->delayConfiguration->mode));
        message_block_p->release ();
        return;
      }
    } // end SWITCH
  } // end lock scope

  switch (inherited::configuration_->delayConfiguration->mode)
  {
    case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
    case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
    {
      ACE_Message_Block* message_block_2 = message_block_p;
      if (tokens_to_dispatch_i < total_length_i)
      {
        message_block_2 = Stream_Tools::get (tokens_to_dispatch_i,
                                             message_block_p,
                                             message_block_p);
        if (!message_block_2)
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to Stream_Tools::get(%u), returning\n"),
                      inherited::mod_->name (),
                      tokens_to_dispatch_i));
          message_block_p->release ();
          return;
        } // end IF
      } // end IF

      result = inherited::put_next (message_block_2, NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Task::put_next(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        message_block_2->release ();
        message_block_p->release ();
        return;
      } // end IF

      if (tokens_to_dispatch_i < total_length_i)
      {
        goto continue_;
        // *WARNING*: iff the queue is now full (i.e. more data has arrived in
        //            the meantime), this blocks forever
        //            --> just wait for more tokens
        //result = inherited::ungetq (message_block_p, NULL);
        //if (unlikely (result == -1))
        //{
        //  ACE_DEBUG ((LM_ERROR,
        //              ACE_TEXT ("%s: failed to ACE_Task::ungetq(): \"%m\", returning\n"),
        //              inherited::mod_->name ()));
        //  message_block_p->release ();
        //  return;
        //} // end IF
      } // end IF

      break;
    }
    case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
    case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
    {
      result = inherited::put_next (message_block_p, NULL);
      if (unlikely (result == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Task::put_next(): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        message_block_p->release ();
        return;
      } // end IF
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), returning\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->delayConfiguration->mode));
      message_block_p->release ();
      return;
    }
  } // end SWITCH
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_2<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                           bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_2::handleSessionMessage"));

  // don't care (implies yes per default, if part of a stream)
  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (message_inout);
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);

  Common_ITimerCBBase* itimer_p =
    (inherited::configuration_->timerManager ? inherited::configuration_->timerManager
                                             : COMMON_TIMERMANAGER_SINGLETON::instance ());
  ACE_ASSERT (itimer_p);

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      typename SessionMessageType::DATA_T::DATA_T& session_data_r =
        const_cast<typename SessionMessageType::DATA_T::DATA_T&> (inherited::sessionData_->getR ());
      ACE_UINT64 average_bytes_per_second_i;
      float token_factor_f =
        inherited::configuration_->delayConfiguration->tokenFactor;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      struct _AMMediaType media_type_s;
      struct tWAVEFORMATEX* waveformatex_p = NULL;
#else
      struct Stream_MediaFramework_ALSA_MediaType media_type_s;
#endif // ACE_WIN32 || ACE_WIN64

      if (inherited::configuration_->delayConfiguration->mode != STREAM_MISCELLANEOUS_DELAY_MODE_INVALID)
        goto continue_;

      // *TODO*: this assumes audio input; move this block to a template specialization
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_WaveFormatEx));
      waveformatex_p =
        reinterpret_cast<struct tWAVEFORMATEX*> (media_type_s.pbFormat);
      ACE_ASSERT (waveformatex_p);
      average_bytes_per_second_i = waveformatex_p->nAvgBytesPerSec;
      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      average_bytes_per_second_i = media_type_s.rate                                *
                                   (snd_pcm_format_width (media_type_s.format) / 8) *
                                   media_type_s.channels;
#endif // ACE_WIN32 || ACE_WIN64
      availableTokens_ =
        static_cast<ACE_UINT64> (static_cast<float> (average_bytes_per_second_i) * static_cast<float> (STREAM_MISC_DEFAULT_DELAY_AUDIO_INTERVAL_US) / 1000000.0F);
      token_factor_f =
        token_factor_f ? token_factor_f : STREAM_MISC_DEFAULT_DELAY_AUDIO_TOKEN_MULTIPLIER_F;
      availableTokens_ = static_cast<ACE_UINT64> (availableTokens_ * token_factor_f);
      inherited::configuration_->delayConfiguration->averageTokensPerInterval =
        availableTokens_;
      inherited::configuration_->delayConfiguration->interval =
        ACE_Time_Value (0, STREAM_MISC_DEFAULT_DELAY_AUDIO_INTERVAL_US);
      inherited::configuration_->delayConfiguration->mode =
        STREAM_MISCELLANEOUS_DELAY_MODE_BYTES;

continue_:
      switch (inherited::configuration_->delayConfiguration->mode)
      {
        case STREAM_MISCELLANEOUS_DELAY_MODE_BYTES:
        {
          // ACE_FALLTHROUGH;
        }
        case STREAM_MISCELLANEOUS_DELAY_MODE_MESSAGES:
        {
          // ACE_FALLTHROUGH;
        }
        case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER:
        case STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER_BYTES:
        { ACE_ASSERT (inherited::configuration_->delayConfiguration->averageTokensPerInterval);
          availableTokens_ =
            inherited::configuration_->delayConfiguration->averageTokensPerInterval;
          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: invalid/unknown delay mode (was: %d), aborting\n"),
                      inherited::mod_->name (),
                      inherited::configuration_->delayConfiguration->mode));
          goto error;
        }
      } // end SWITCH

      // schedule the delay interval timer
      resetTimeoutHandlerId_ =
        itimer_p->schedule_timer (&resetTimeoutHandler_,                                    // event handler handle
                                  NULL,                                                     // asynchronous completion token
                                  inherited::configuration_->delayConfiguration->interval,  // delay
                                  inherited::configuration_->delayConfiguration->interval); // interval
      if (unlikely (resetTimeoutHandlerId_ == -1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Common_ITimerCBBase::schedule_timer(%#T): \"%m\", aborting\n"),
                    inherited::mod_->name (),
                    &inherited::configuration_->delayConfiguration->interval));
        goto error;
      } // end IF
      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: scheduled interval timer (%#T, id: %d)\n"),
                  inherited::mod_->name (),
                  &inherited::configuration_->delayConfiguration->interval,
                  resetTimeoutHandlerId_));

      ACE_DEBUG ((LM_DEBUG,
                  ACE_TEXT ("%s: mode: %d, #tokens/interval: %d\n"),
                  inherited::mod_->name (),
                  inherited::configuration_->delayConfiguration->mode,
                  inherited::configuration_->delayConfiguration->averageTokensPerInterval));

      break;

error:
      this->notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_RESIZE:
    {
      unsigned int result = inherited::queue_.flush (false); // flush all data messages
      if (unlikely (result == static_cast<unsigned int> (-1)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_MessageQueue_T::flush(false): \"%m\", returning\n"),
                    inherited::mod_->name ()));
        return;
      } // end IF
      else if (result > 0)
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: resizing: flushed %u data messages\n"),
                    inherited::mod_->name (),
                    result));
      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
      if (likely (resetTimeoutHandlerId_ != -1))
      {
        const void* act_p = NULL;
        int result = itimer_p->cancel_timer (resetTimeoutHandlerId_,
                                             &act_p);
        if (unlikely (result <= 0))
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to Common_ITimerCBBase::cancel_timer(%d): \"%m\", continuing\n"),
                      inherited::mod_->name (),
                      resetTimeoutHandlerId_));
        else
          ACE_DEBUG ((LM_DEBUG,
                      ACE_TEXT ("%s: cancelled interval timer (id was: %d)\n"),
                      inherited::mod_->name (),
                      resetTimeoutHandlerId_));
        resetTimeoutHandlerId_ = -1;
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
          typename MediaType,
          typename UserDataType>
void
Stream_Module_Delay_2<ACE_SYNCH_USE,
                      TimePolicyType,
                      ConfigurationType,
                      ControlMessageType,
                      DataMessageType,
                      SessionMessageType,
                      MediaType,
                      UserDataType>::reset ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Module_Delay_2::reset"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->delayConfiguration);

  int result;

  { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, inherited::lock_);
    availableTokens_ =
      (inherited::configuration_->delayConfiguration->catchUp ? availableTokens_ + inherited::configuration_->delayConfiguration->averageTokensPerInterval
                                                              : inherited::configuration_->delayConfiguration->averageTokensPerInterval);

    result = condition_.broadcast ();
    if (unlikely (result == -1))
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_SYNCH_CONDITION::broadcast(): \"%m\", continuing\n"),
                  inherited::mod_->name ()));
  } // end lock scope
}
