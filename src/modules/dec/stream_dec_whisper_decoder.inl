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
Stream_Decoder_WhisperCppDecoder_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::Stream_Decoder_WhisperCppDecoder_T (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , aborted_ (false)
 , buffer_ (NULL)
 , bufferedMs_ (0)
 , context_ (NULL)
 , parameters_ ()
 , parameters2_ ()
 , sampleSize_ (0)
 , sessionId_ (0)
 , state_ (NULL)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_WhisperCppDecoder_T::Stream_Decoder_WhisperCppDecoder_T"));

  parameters_ = whisper_context_default_params ();
  parameters_.flash_attn =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_FLASH_ATTENTION;

  parameters2_ = whisper_full_default_params (STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_SAMPLING_STRATEGY);
  //if (unlikely (!parameters_.use_gpu))
  parameters2_.n_threads = Common_Tools::getNumberOfCPUs (true);
  // *NOTE*: (hopefully) reduces repetitions
  parameters2_.n_max_text_ctx =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_MAX_TOKEN_CONTEXT;

  //parameters2_.translate = false;
  parameters2_.no_context =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_NO_CONTEXT;
  parameters2_.no_timestamps = true;
  //parameters2_.print_special = false;
  parameters2_.print_progress = false;
  //parameters2_.print_realtime = false;
  parameters2_.print_timestamps = false;

  //parameters2_.token_timestamps = false;
  parameters2_.max_len = 0;
  parameters2_.split_on_word = true;
  //parameters2_.max_tokens = 0;

  //parameters2_.debug_mode = false;
  parameters2_.audio_ctx =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_AUDIO_CONTEXT;

  //parameters2_.tdrz_enable = false;

  //parameters2_.detect_language = false;

  //parameters2_.suppress_blank = true;
  parameters2_.suppress_nst = true;

  parameters2_.temperature =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TEMPERATURE_F;
  parameters2_.length_penalty =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_LENGTH_PENALTY_F; // default: -1.0f

  parameters2_.temperature_inc =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TEMPERATURE_INCREMENT_F;

  // *NOTE*: (hopefully) reduces repetitions
  parameters2_.entropy_thold =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_ENTROPY_THRESHOLD_F; // default: 2.4f
  //parameters2_.logprob_thold = -1.0f; // default: -1.0f
  //parameters2_.no_speech_thold = 0.6f; // default: 0.55f

  parameters2_.greedy.best_of =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_GREEDY_BEST_OF;
  parameters2_.beam_search.beam_size =
    STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_BEAM_SIZE;

  parameters2_.progress_callback = acestream_dec_whispercpp_on_progress_cb;
  //parameters2_.progress_callback_user_data = NULL;

  parameters2_.encoder_begin_callback = acestream_dec_whispercpp_on_begin_cb;
  parameters2_.encoder_begin_callback_user_data = &aborted_;

  parameters2_.abort_callback = acestream_dec_whispercpp_abort_cb;
  parameters2_.abort_callback_user_data = &aborted_;

  if (STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_SUPPORT_VAD) // *TODO*
  {
    parameters2_.vad = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    parameters2_.vad_model_path = ACE_TEXT_ALWAYS_CHAR ("E:\\models\\ggml-silero-v5.1.2.bin");
#else
    parameters2_.vad_model_path = ACE_TEXT_ALWAYS_CHAR ("/mnt/win_e/models/ggml-silero-v5.1.2.bin");
#endif // ACE_WIN32 || ACE_WIN64
    parameters2_.vad_params = whisper_vad_default_params ();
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
Stream_Decoder_WhisperCppDecoder_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::~Stream_Decoder_WhisperCppDecoder_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_WhisperCppDecoder_T::~Stream_Decoder_WhisperCppDecoder_T"));

  if (unlikely (buffer_))
    buffer_->release ();
  if (unlikely (context_))
    whisper_free (context_);
  if (unlikely (state_))
    whisper_free_state (state_);
  // whisper_free_context_params (&parameters_);
  // whisper_free_params (&parameters2_);
  //whisper_vad_free_params (parameters2_.vad_params);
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
Stream_Decoder_WhisperCppDecoder_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::initialize (const ConfigurationType& configuration_in,
                                                           Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_WhisperCppDecoder_T::initialize"));

  if (inherited::isInitialized_)
  {
    aborted_ = false;
    if (unlikely (buffer_))
    {
      buffer_->release (); buffer_ = NULL;
    } // end IF
    bufferedMs_ = 0;
    if (unlikely (context_))
    {
      whisper_free (context_); context_ = NULL;
    } // end IF
    sampleSize_ = 0;
    sessionId_ = 0;
    if (unlikely (state_))
    {
      whisper_free_state (state_); state_ = NULL;
    } // end IF
  } // end IF

  whisper_log_set (acestream_dec_whispercpp_on_log_cb, NULL);
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: %s\n"),
              inherited::mod_->name (),
              ACE_TEXT (whisper_print_system_info ())));

  context_ =
    whisper_init_from_file_with_params (configuration_in.modelFile.c_str (),
                                        parameters_);
  if (unlikely (!context_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to whisper_init_from_file_with_params(\"%s\"), aborting\n"),
                inherited::mod_->name (),
                ACE_TEXT (configuration_in.modelFile.c_str ())));
    return false;
  } // end IF
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: using model file: \"%s\"\n"),
              inherited::mod_->name (),
              ACE_TEXT (configuration_in.modelFile.c_str ())));

  state_ = whisper_init_state (context_);
  if (unlikely (!state_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to whisper_init_state(%@), aborting\n"),
                inherited::mod_->name (),
                context_));
    return false;
  } // end IF

  if (!configuration_in.language.empty ()                                        &&
      ACE_OS::strcmp (parameters2_.language, configuration_in.language.c_str ()) &&
      whisper_is_multilingual (context_))
  {
    parameters2_.detect_language = false;
    parameters2_.translate = true;
    parameters2_.language = configuration_in.language.c_str ();
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: setting output language: \"%s\"\n"),
                inherited::mod_->name (),
                ACE_TEXT (configuration_in.language.c_str ())));
  } // end IF
  else
  {
    parameters2_.detect_language = false;
    parameters2_.translate = false;
    //parameters2_.language = NULL;
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: using default output language: \"%s\"\n"),
                inherited::mod_->name (),
                ACE_TEXT (parameters2_.language)));
  } // end ELSE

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
Stream_Decoder_WhisperCppDecoder_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::handleDataMessage (DataMessageType*& message_inout,
                                                                  bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_WhisperCppDecoder_T::handleDataMessage"));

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
  bufferedMs_ =
    static_cast<unsigned int> ((number_of_samples_i * 1000.0f) / static_cast<float> (WHISPER_SAMPLE_RATE));
  if (STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_USE_BUFFER && // input needs to be >100ms
      bufferedMs_ < STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_BUFFER_LENGTH_MS)
      //bufferedMs_ < 500) // for whisper_full_parallel()
  {
    message_inout = NULL;
    return;
  } // end IF
  message_inout = NULL;

  int n_segments, n_tokens;
  std::string buffer_string;
  typename DataMessageType::DATA_T* message_data_container_p = NULL;
  typename DataMessageType::DATA_T::DATA_T* message_data_p = NULL, *message_data_p_ = NULL;
  DataMessageType* message_p = NULL;
  static whisper_token const EOT_token = whisper_token_eot (context_);
  float token_probability_f;

  ACE_Message_Block* message_block_p = buffer_;
  Stream_Tools::crunch (message_block_p,
                        inherited::configuration_->messageAllocator);
  if (unlikely (message_block_p != buffer_))
    buffer_ = static_cast<DataMessageType*> (message_block_p);
  ACE_ASSERT (!buffer_->cont ());

  //parameters2_.duration_ms = bufferedMs_;
  if (unlikely (whisper_full_with_state (context_,
                                         state_,
                                         parameters2_,
                                         reinterpret_cast<float*> (buffer_->rd_ptr ()),
                                         number_of_samples_i) != 0))
  //if (unlikely (whisper_full_parallel (context_,
  //                                     parameters2_,
  //                                     reinterpret_cast<float*> (buffer_->rd_ptr ()),
  //                                     number_of_samples_i,
  //                                     4) != 0))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to whisper_full_with_state(), aborting\n"),
                inherited::mod_->name ()));
    goto error;
  } // end IF

  ACE_NEW_NORETURN (message_data_p,
                    typename DataMessageType::DATA_T::DATA_T ());
  if (unlikely (!message_data_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate message data, aborting\n"),
                inherited::mod_->name ()));
    goto error;
  } // end IF
  message_data_p_ = message_data_p;
  ACE_NEW_NORETURN (message_data_container_p,
                    typename DataMessageType::DATA_T (message_data_p_, true));
  if (unlikely (!message_data_container_p))
  {
    ACE_DEBUG ((LM_CRITICAL,
                ACE_TEXT ("%s: failed to allocate message data, aborting\n"),
                inherited::mod_->name ()));
    delete message_data_p; message_data_p = NULL;
    goto error;
  } // end IF

  n_segments = whisper_full_n_segments_from_state (state_);
  for (int i = 0; i < n_segments; ++i)
  {
    n_tokens = whisper_full_n_tokens_from_state (state_, i);
    for (int j = 0; j < n_tokens; ++j)
    {
      if (EOT_token <= whisper_full_get_token_id_from_state (state_, i, j))
        continue; // skip these tokens
      token_probability_f = whisper_full_get_token_p_from_state (state_, i, j);
      if (token_probability_f < STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TOKEN_P_THRESHOLD_F)
        continue; // skip low confidence tokens
      // *TODO*: remove type inference(s)
      message_data_p->STTResult.push_back (std::make_pair (whisper_full_get_token_text_from_state (context_, state_, i, j),
                                                           token_probability_f));
    } // end FOR
  } // end FOR

  //// filter tokens ?
  //static std::vector<std::string> token_filter_a = { ACE_TEXT_ALWAYS_CHAR ("<|endoftext|>"),
  //                                                   ACE_TEXT_ALWAYS_CHAR ("[_EOT_]") };
  //data_p->words.erase (std::remove_if (data_p->words.begin (), data_p->words.end (),
  //                                     [&] (const std::string& word_in) { return std::find (token_filter_a.begin (), token_filter_a.end (), word_in) != token_filter_a.end (); }),
  //                     data_p->words.end ());
  if (message_data_p->STTResult.empty ())
  {
    // nothing significant recognized; reset buffer and return
    buffer_->release (); buffer_ = NULL;
    bufferedMs_ = 0;
    message_data_container_p->decrease ();
    return;
  } // end IF

  // concatenate words
  buffer_string =
    std::accumulate (message_data_p->STTResult.begin (), message_data_p->STTResult.end (), std::string (),
                     [] (std::string& acc, const std::pair<std::string, float>& val) { return acc + val.first; });

  message_p =
    inherited::allocateMessage (inherited::configuration_->allocatorConfiguration->defaultBufferSize);
  if (unlikely (!message_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: allocateMessage(%u) failed: \"%m\", aborting\n"),
                inherited::mod_->name (),
                inherited::configuration_->allocatorConfiguration->defaultBufferSize));
    message_data_container_p->decrease (); message_data_container_p = NULL;
    goto error;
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
                ACE_TEXT ("%s: failed to ACE_Task::put_next(), aborting\n"),
                inherited::mod_->name ()));
    goto error;
  } // end IF
  buffer_->release (); buffer_ = NULL;
  bufferedMs_ = 0;

  return;

error:
  if (message_p)
    message_p->release ();
  if (buffer_)
  {
    buffer_->release (); buffer_ = NULL;
  } // end IF
  bufferedMs_ = 0;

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
Stream_Decoder_WhisperCppDecoder_T<ACE_SYNCH_USE,
                                   TimePolicyType,
                                   ConfigurationType,
                                   ControlMessageType,
                                   DataMessageType,
                                   SessionMessageType,
                                   SessionDataContainerType,
                                   MediaType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                     bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Decoder_WhisperCppDecoder_T::handleSessionMessage"));

  // don't care (implies yes per default, if part of a stream)
  ACE_UNUSED_ARG (passMessageDownstream_out);

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
    {
      aborted_ = true;
      if (buffer_)
      {
        buffer_->release (); buffer_ = NULL;
      } // end IF
      bufferedMs_ = 0;
      goto end;
    }
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::sessionData_);
      const typename SessionDataContainerType::DATA_T& session_data_r =
        inherited::sessionData_->getR ();
      ACE_ASSERT (!session_data_r.formats.empty ());
      ACE_ASSERT (context_);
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
      if (unlikely (waveformatex_p->nSamplesPerSec != WHISPER_SAMPLE_RATE))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample rate (expected %u; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    WHISPER_SAMPLE_RATE, waveformatex_p->nSamplesPerSec));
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
      if (unlikely (media_type_s.rate != WHISPER_SAMPLE_RATE))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid sample rate (expected %u; was: %u), aborting\n"),
                    inherited::mod_->name (),
                    WHISPER_SAMPLE_RATE, media_type_s.rate));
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
      if (likely (state_))
      {
        whisper_free_state (state_); state_ = NULL;
      } // end IF
      if (likely (context_))
      {
        whisper_free (context_); context_ = NULL;
      } // end IF

      break;
    }
    default:
      break;
  } // end SWITCH
}
