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

#include <algorithm>
#include <numeric>

#include "ace/Log_Msg.h"
#include "ace/OS.h"

#include "common_tools.h"

#include "stream_macros.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#include "stream_lib_alsa_common.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_dec_defines.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::Stream_Decoder_TranscribeCppDecoder_T (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , buffer_ (NULL)
 , runParameters_ ()
 , sampleSize_ (0)
 , session_ (NULL)
 , sessionId_ (0)
 , sessionParameters_ ()
 , streamParameters_ ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::Stream_Decoder_TranscribeCppDecoder_T"));

  transcribe_run_params_init (&runParameters_);
  transcribe_session_params_init (&sessionParameters_);
  transcribe_stream_params_init (&streamParameters_);
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataContainerType,
          typename MediaType>
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::~Stream_Decoder_TranscribeCppDecoder_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::~Stream_Decoder_TranscribeCppDecoder_T"));

  if (unlikely (buffer_))
    buffer_->release ();
  if (unlikely (session_))
    transcribe_session_free (session_);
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
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::initialize (const ConfigurationType& configuration_in,
                                                              Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::initialize"));

  if (inherited::isInitialized_)
  {
    if (unlikely (buffer_))
    {
      buffer_->release (); buffer_ = NULL;
    } // end IF
    sampleSize_ = 0;
    if (unlikely (session_))
    {
      transcribe_session_free (session_); session_ = NULL;
    } // end IF
    sessionId_ = 0;
  } // end IF

  static bool is_first_b = true;
  if (is_first_b)
  { is_first_b = false;
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: version: %s; commit: %s\n"),
                inherited::mod_->name (),
                ACE_TEXT (transcribe_version ()),
                ACE_TEXT (transcribe_version_commit ())));

    transcribe_log_set (acestream_dec_transcribecpp_on_log_cb, NULL);
  } // end IF

  struct transcribe_model_load_params load_params;
  transcribe_model_load_params_init (&load_params);

  transcribe_status status =
    transcribe_open (configuration_in.modelFile.c_str (),
                     &load_params,
                     &sessionParameters_,
                     &session_);
  if (unlikely ((status != TRANSCRIBE_OK) || !session_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to transcribe_open(\"%s\"): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (configuration_in.modelFile.c_str ()),
                ACE_TEXT (transcribe_status_string (status))));
    return false;
  } // end IF
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: using model file: \"%s\"\n"),
              inherited::mod_->name (),
              ACE_TEXT (configuration_in.modelFile.c_str ())));

  struct transcribe_capabilities caps;
  transcribe_capabilities_init (&caps);
  status = transcribe_model_get_capabilities (transcribe_get_model (session_),
                                              &caps);
  if (unlikely (status != TRANSCRIBE_OK))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to transcribe_model_get_capabilities(): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (transcribe_status_string (status))));
    transcribe_session_free (session_); session_ = NULL;
    return false;
  } // end IF
  if (unlikely (!caps.supports_streaming))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: model does not support streaming, aborting\n"),
                inherited::mod_->name ()));
    transcribe_session_free (session_); session_ = NULL;
    return false;
  } // end IF

  if (!configuration_in.language.empty ())
  {
    bool is_language_supported_b = false;
    for (int i = 0; i < caps.n_languages; ++i)
      if (ACE_OS::strcmp (caps.languages[i], configuration_in.language.c_str ()) == 0)
      {
        is_language_supported_b = true;
        break;
      } // end IF
    if (!is_language_supported_b &&
        !caps.supports_translate)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: language \"%s\" is not supported, aborting\n"),
                  inherited::mod_->name (),
                  ACE_TEXT (configuration_in.language.c_str ())));
      transcribe_session_free (session_); session_ = NULL;
      return false;
    } // end IF

    if (!caps.supports_language_detect)
      runParameters_.language = configuration_in.language.c_str ();
    runParameters_.target_language = configuration_in.language.c_str ();
    runParameters_.task =
      (runParameters_.language && (runParameters_.language != runParameters_.target_language)) ? TRANSCRIBE_TASK_TRANSLATE
                                                                                               : TRANSCRIBE_TASK_TRANSCRIBE;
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
          typename SessionDataContainerType,
          typename MediaType>
void
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                                     bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::handleDataMessage"));

  int result = -1;

  // this module buffers data
  passMessageDownstream_out = false;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->allocatorConfiguration);
  ACE_ASSERT (inherited::configuration_->messageAllocator);

  if (!buffer_)
    buffer_ = message_inout;
  else
    Stream_Tools::append (buffer_,
                          message_inout);

  int number_of_samples_i =
    static_cast<int> (buffer_->total_length () / sampleSize_);
  //bufferedMs_ =
  //  static_cast<unsigned int> ((number_of_samples_i * 1000.0f) / static_cast<float> (TRANSCRIBE_SAMPLE_RATE));
  //if (STREAM_DEC_DECODER_TRANSCRIBECPP_DEFAULT_USE_BUFFER && // input needs to be >100ms
  //    bufferedMs_ < STREAM_DEC_DECODER_TRANSCRIBECPP_DEFAULT_BUFFER_LENGTH_MS)
  //    //bufferedMs_ < 500) // for whisper_full_parallel()
  //{
  //  message_inout = NULL;
  //  return;
  //} // end IF
  message_inout = NULL;

  transcribe_status status;
  static int feed_idx = 0;

  ACE_Message_Block* message_block_p = buffer_;
  Stream_Tools::crunch (message_block_p,
                        inherited::configuration_->messageAllocator);
  if (unlikely (message_block_p != buffer_))
    buffer_ = static_cast<DataMessageType*> (message_block_p);
  ACE_ASSERT (!buffer_->cont ());

  struct transcribe_stream_update upd;
  transcribe_stream_update_init (&upd);
  status =
    transcribe_stream_feed (session_,
                            reinterpret_cast<float*> (buffer_->rd_ptr ()),
                            number_of_samples_i,
                            &upd);
  if (unlikely (status != TRANSCRIBE_OK))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to transcribe_stream_feed(): \"%s\", aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (transcribe_status_string (status))));
    goto error;
  } // end IF
  ++feed_idx;
  //ACE_DEBUG ((LM_DEBUG,
  //            ACE_TEXT ("%s: feed[%d]: input=%q ms buffered=%q ms%s\n"),
  //            inherited::mod_->name (),
  //            feed_idx,
  //            (long long)upd.input_received_ms, (long long)upd.buffered_ms,
  //            (upd.result_changed ? ACE_TEXT (" (result changed)") : ACE_TEXT (""))));
  if (!upd.result_changed)
  {
    // nothing significant recognized; reset buffer and return
    buffer_->release (); buffer_ = NULL;
    return;
  } // end IF

  decode_partial ();

  buffer_->release (); buffer_ = NULL;

  return;

error:
  if (buffer_)
  {
    buffer_->release (); buffer_ = NULL;
  } // end IF

  this->notify (STREAM_SESSION_MESSAGE_ABORT);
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
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                        bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::handleSessionMessage"));

  // don't care (implies yes per default, if part of a stream)
  ACE_UNUSED_ARG (passMessageDownstream_out);

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
    {
      if (buffer_)
      {
        buffer_->release (); buffer_ = NULL;
      } // end IF
      //bufferedMs_ = 0;
      goto end;
    }
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      const typename SessionDataContainerType::DATA_T& session_data_r =
        inherited::sessionData_->getR ();
      ACE_ASSERT (!session_data_r.formats.empty ());
      ACE_ASSERT (session_);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      struct _AMMediaType media_type_s;
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      struct tWAVEFORMATEX* waveformatex_p =
        Stream_MediaFramework_DirectShow_Tools::toWaveFormatEx (media_type_s);
      ACE_ASSERT (waveformatex_p);
      if (unlikely (!Stream_MediaFramework_DirectSound_Tools::isFloat (*waveformatex_p)))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample format, aborting\n"),
                    inherited::mod_->name ()));
        CoTaskMemFree (waveformatex_p); waveformatex_p = NULL;
        goto error;
      } // end IF
      if (unlikely (waveformatex_p->nSamplesPerSec != STREAM_DEC_DECODER_TRANSCRIBECPP_SAMPLE_RATE_HZ))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample rate (expected %u; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    STREAM_DEC_DECODER_TRANSCRIBECPP_SAMPLE_RATE_HZ, waveformatex_p->nSamplesPerSec));
        CoTaskMemFree (waveformatex_p); waveformatex_p = NULL;
        goto error;
      } // end IF
      if (unlikely (waveformatex_p->wBitsPerSample != 32))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample resolution (expected %d; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    32, waveformatex_p->wBitsPerSample));
        CoTaskMemFree (waveformatex_p); waveformatex_p = NULL;
        goto error;
      } // end IF
      if (unlikely (waveformatex_p->nChannels != 1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid channels (expected %d; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    1, waveformatex_p->nChannels));
        CoTaskMemFree (waveformatex_p); waveformatex_p = NULL;
        goto error;
      } // end IF
      sampleSize_ = (waveformatex_p->wBitsPerSample / 8);
      CoTaskMemFree (waveformatex_p); waveformatex_p = NULL;
      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
      struct Stream_MediaFramework_ALSA_MediaType media_type_s;
      inherited2::getMediaType (session_data_r.formats.back (),
                                STREAM_MEDIATYPE_AUDIO,
                                media_type_s);
      if (unlikely (snd_pcm_format_linear (media_type_s.format) == 1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample format (expected \"%s\"; was: \"%s\"), aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (snd_pcm_format_name (SND_PCM_FORMAT_FLOAT)), ACE_TEXT (snd_pcm_format_name (media_type_s.format))));
        goto error;
      } // end IF
      if (unlikely (media_type_s.rate != STREAM_DEC_DECODER_TRANSCRIBECPP_SAMPLE_RATE_HZ))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample rate (expected %u; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    STREAM_DEC_DECODER_TRANSCRIBECPP_SAMPLE_RATE_HZ, media_type_s.rate));
        goto error;
      } // end IF
      if (unlikely (snd_pcm_format_width (media_type_s.format) != 32))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample resolution (expected %d; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    32, snd_pcm_format_width (media_type_s.format)));
        goto error;
      } // end IF
      if (unlikely (media_type_s.channels != 1))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid channels (expected %d; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    1, media_type_s.channels));
        goto error;
      } // end IF

      sampleSize_ = snd_pcm_format_width (media_type_s.format) / 8;
#endif // ACE_WIN32 || ACE_WIN64

      transcribe_status status = transcribe_stream_begin (session_,
                                                          &runParameters_,
                                                          &streamParameters_);
      if (unlikely (status != TRANSCRIBE_OK))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to transcribe_stream_begin(): \"%s\", aborting\n"),
                    inherited::mod_->name (),
                    ACE_TEXT (transcribe_status_string (status))));
        goto error;
      } // end IF

      // *TODO*: remove type inference
      sessionId_ = session_data_r.sessionId;

      break;

error:
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#endif // ACE_WIN32 || ACE_WIN64

      this->notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      if (likely (session_))
      {
        struct transcribe_stream_update fin;
        transcribe_stream_update_init (&fin);
        transcribe_status status = transcribe_stream_finalize (session_,
                                                               &fin);
        if (unlikely (status != TRANSCRIBE_OK))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: failed to transcribe_stream_finalize(): \"%s\", aborting\n"),
                      inherited::mod_->name (),
                      ACE_TEXT (transcribe_status_string (status))));
          goto continue_;
        } // end IF
        ACE_DEBUG ((LM_DEBUG,
                    ACE_TEXT ("%s: finalize: revision=%d input=%q ms committed=%q ms\n"),
                    inherited::mod_->name (),
                    fin.revision,
                    (long long)fin.input_received_ms, (long long)fin.audio_committed_ms));

        decode_partial ();

continue_:
        transcribe_session_free (session_); session_ = NULL;
      } // end IF

      if (buffer_)
      {
        buffer_->release (); buffer_ = NULL;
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
Stream_Decoder_TranscribeCppDecoder_T<ACE_SYNCH_USE,
                                      TimePolicyType,
                                      ConfigurationType,
                                      ControlMessageType,
                                      DataMessageType,
                                      SessionMessageType,
                                      SessionDataContainerType,
                                      MediaType>::decode_partial ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_TranscribeCppDecoder_T::decode_partial"));

  // sanity check(s)
  ACE_ASSERT (session_);
  ACE_ASSERT (sessionId_);

  transcribe_status status;
  typename DataMessageType::DATA_T* message_data_container_p = NULL;
  typename DataMessageType::DATA_T::DATA_T* message_data_p = NULL, *message_data_p_ = NULL;
  DataMessageType* message_p = NULL;
  struct transcribe_stream_text text;
  std::string buffer_string;
  int result;

  transcribe_stream_text_init (&text);
  status = transcribe_stream_get_text (session_, &text);
  if (unlikely (status != TRANSCRIBE_OK))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to transcribe_stream_get_text(): \"%s\", returning\n"),
                inherited::mod_->name (),
                ACE_TEXT (transcribe_status_string (status))));
    return;
  } // end IF
  if (unlikely (text.full_text == NULL || *text.full_text == '\0'))
    return;

  ACE_NEW_NORETURN (message_data_p,
                    typename DataMessageType::DATA_T::DATA_T ());
  if (unlikely (!message_data_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate message data, returning\n"),
                inherited::mod_->name ()));
    return;
  } // end IF
  message_data_p_ = message_data_p;
  ACE_NEW_NORETURN (message_data_container_p,
                    typename DataMessageType::DATA_T (message_data_p_, true));
  if (unlikely (!message_data_container_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate message data, returning\n"),
                inherited::mod_->name ()));
    delete message_data_p; message_data_p = NULL;
    return;
  } // end IF

  message_data_p->STTResult.push_back (std::make_pair (text.full_text,
                                                       1.0f));

  // concatenate words
  buffer_string =
    std::accumulate (message_data_p->STTResult.begin (), message_data_p->STTResult.end (), std::string (),
                     [] (std::string& acc, const std::pair<std::string, float>& val) { return acc + val.first; });

  message_p =
    inherited::allocateMessage (inherited::configuration_->allocatorConfiguration->defaultBufferSize);
  if (unlikely (!message_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: allocateMessage(%u) failed: \"%m\", returning\n"),
                inherited::mod_->name (),
                inherited::configuration_->allocatorConfiguration->defaultBufferSize));
    message_data_container_p->decrease (); message_data_container_p = NULL;
    return;
  } // end IF
  ACE_ASSERT (message_p->space () >= buffer_string.size () + 1);
  result = message_p->copy (buffer_string.c_str ());
  ACE_ASSERT (result == 0);

  message_p->initialize (message_data_container_p,
                         sessionId_,
                         NULL);

  result = inherited::put_next (message_p, NULL);
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to ACE_Task::put_next(), returning\n"),
                inherited::mod_->name ()));
    message_p->release ();
    return;
  } // end IF
}
