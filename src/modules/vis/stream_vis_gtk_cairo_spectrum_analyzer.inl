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
#else
#define ALSA_PCM_NEW_HW_PARAMS_API
extern "C"
{
#include "alsa/asoundlib.h"
}
#endif // ACE_WIN32 || ACE_WIN64

#include "ace/Log_Msg.h"

#include "common_tools.h"

#include "common_ui_defines.h"

#include "stream_macros.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_lib_directshow_tools.h"
#include "stream_lib_directsound_tools.h"
#else
#include "stream_lib_alsa_common.h"
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_vis_defines.h"
#include "stream_vis_tools.h"

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T (typename inherited::ISTREAM_T* stream_in)
 : inherited (stream_in)
 , inherited2 (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_CHANNELS,
               STREAM_VIS_SPECTRUMANALYZER_DEFAULT_NUMBER_OF_BINS,
               STREAM_VIS_SPECTRUMANALYZER_DEFAULT_SAMPLE_RATE)
 , bufferedSamples_ (0)
 , CBData_ ()
 , channelFactor_ (0.0)
 , surface_ (NULL)
#if GTK_CHECK_VERSION (4,0,0)
 , drawingContext_ (NULL)
#endif // GTK_CHECK_VERSION (4,0,0)
#if GTK_CHECK_VERSION (3,22,0)
 , cairoRegion_ (NULL)
#endif // GTK_CHECK_VERSION (3,22,0)
 , idleUpdate_ (0)
 , inSession_ (false)
 , scaleFactorX_ (0.0)
 , scaleFactorX_2 (0.0)
 , scaleFactorY_ (0.0)
 , scaleFactorY_2 (0.0)
 , halfHeight_ (0)
 , height_ (0)
 , width_ (0)
 , sampleIterator_ (NULL)
 , y_bin_map_ ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T"));

  ACE_OS::memset (&CBData_, 0, sizeof (struct acestream_visualization_gtk_cairo_cbdata));
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::~Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T ()
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::~Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T"));

  if (unlikely (CBData_.context))
    cairo_destroy (CBData_.context);

  if (unlikely (surface_))
#if GTK_CHECK_VERSION (3,10,0)
    cairo_surface_destroy (surface_);
#else
    g_object_unref (surface_);
#endif // GTK_CHECK_VERSION (3,10,0)

#if GTK_CHECK_VERSION (4,0,0)
  if (drawingContext_)
    g_object_unref (drawingContext_);
#endif // GTK_CHECK_VERSION (4,0,0)
#if GTK_CHECK_VERSION (3,22,0)
  if (cairoRegion_)
    cairo_region_destroy (cairoRegion_);
#endif // GTK_CHECK_VERSION (3,22,0)
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
bool
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::initialize (const ConfigurationType& configuration_in,
                                                                              Stream_IAllocator* allocator_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::initialize"));

  if (unlikely (inherited::isInitialized_))
  {
    if (unlikely (surface_))
#if GTK_CHECK_VERSION (3,10,0)
      cairo_surface_destroy (surface_);
#else
      g_object_unref (surface_);
#endif // GTK_CHECK_VERSION (3,10,0)
    surface_ = NULL;

#if GTK_CHECK_VERSION (4,0,0)
    if (drawingContext_)
    {
      g_object_unref (drawingContext_); drawingContext_ = NULL;
    } // end IF
#endif // GTK_CHECK_VERSION (4,0,0)
#if GTK_CHECK_VERSION (3,22,0)
    if (cairoRegion_)
    {
      cairo_region_destroy (cairoRegion_); cairoRegion_ = NULL;
    } // end IF
#endif // GTK_CHECK_VERSION (3,22,0)

    // (re-)activate() the message queue
    // *NOTE*: as this is a 'passive' object, the queue needs to be explicitly
    //         (re-)activate()d (see below)
//    ACE_ASSERT (inherited::msg_queue_);
//    inherited::msg_queue_->deactivate ();

    bufferedSamples_ = 0;
    if (unlikely (CBData_.context))
      cairo_destroy (CBData_.context);
    ACE_OS::memset (&CBData_, 0, sizeof (struct acestream_visualization_gtk_cairo_cbdata));
    channelFactor_ = 0.0;
    idleUpdate_ = 0;
    inSession_ = false;

    scaleFactorX_ = 0.0;
    scaleFactorX_2 = 0.0;
    scaleFactorY_ = 0.0;
    scaleFactorY_2 = 0.0;
    halfHeight_ = 0;
    height_ = width_ = 0;
    sampleIterator_.buffer_ = NULL;
  } // end IF

  // initialize cairo context
  ACE_ASSERT (configuration_in.spectrumAnalyzerConfiguration);
  // *TODO*: remove type inferences
#if GTK_CHECK_VERSION (4,0,0)
  GdkSurface* window_h =
#else
  GdkWindow* window_h =
#endif // GTK_CHECK_VERSION (4,0,0)
    inherited3::convert (configuration_in.spectrumAnalyzerConfiguration->window);
  if (!window_h)
  {
    // sanity check(s)
    if (unlikely (!Common_UI_GTK_Tools::GTKInitialized &&
                  !Common_UI_GTK_Tools::initialize (0, NULL)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Common_UI_GTK_Tools::initialize(), aborting\n"),
                  inherited::mod_->name ()));
      return false;
    } // end IF

    Common_Image_Resolution_t resolution_s;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    resolution_s.cy = STREAM_VIS_DEFAULT_WINDOW_HEIGHT;
    resolution_s.cx = STREAM_VIS_DEFAULT_WINDOW_WIDTH;
#else
    resolution_s.height = STREAM_VIS_DEFAULT_WINDOW_HEIGHT;
    resolution_s.width = STREAM_VIS_DEFAULT_WINDOW_WIDTH;
#endif // ACE_WIN32 || ACE_WIN64
#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
    if (unlikely (!inherited::initialize_GTK (resolution_s)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_Module_Vis_GTK_Window_T::initialize_GTK(), aborting\n"),
                  inherited::mod_->name ()));
#if GTK_CHECK_VERSION (3,6,0)
#else
      gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
      return false;
    } // end IF
    ACE_ASSERT (inherited::window_);
#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
    CBData_.dispatch = this;
    CBData_.resizeNotification = this;
  } // end IF
  else
  {
    CBData_.window = window_h;
#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
#if GTK_CHECK_VERSION (4,0,0)
    width_ = gdk_surface_get_width (window_h);
    height_ = gdk_surface_get_height (window_h);
#elif GTK_CHECK_VERSION (3,0,0)
    gdk_window_get_geometry (window_h,
                             NULL,
                             NULL,
                             &width_,
                             &height_);
#elif GTK_CHECK_VERSION (2,0,0)
    gdk_window_get_geometry (window_h,
                             NULL,
                             NULL,
                             &width_,
                             &height_,
                             NULL);
#endif /* GTK_CHECK_VERSION (x,0,0) */

    if (unlikely (!initialize_Cairo (window_h,
                                     CBData_.context)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::initialize_Cairo(), aborting\n"),
                  inherited::mod_->name ()));
#if GTK_CHECK_VERSION (3,6,0)
#else
      gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
      return false;
    } // end IF

#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
    ACE_ASSERT (height_ && width_);
    halfHeight_ = height_ / 2;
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
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
void
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::handleDataMessage (DataMessageType*& message_inout,
                                                                                     bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::handleDataMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  ACE_ASSERT (inherited::configuration_->spectrumAnalyzerConfiguration);

  // step1: process inbound samples
  // *NOTE*: a 'data sample' consists of #channels 'sound sample's, which may
  //         arrive interleaved (e.g. (16 bit resolution) LLRRLLRRLLRR...), or
  //         'chunked' (i.e. LL...LLRR...RR...|LL...LLRR...RR...|...) at some
  //         interval. Note how 'chunked' data may need to be split/assembled
  //         before processing
  // *NOTE*: n-byte (n>1) 'sound sample's may have non-platform endian encoding

  // *TODO*: the current implementation assumes that all multi-channel data is
  //         interleaved like so: LR...LR... and arrives unfragmented, i.e. that
  //         inbound messages contain only complete samples. However, this
  //         largely depends on upstream configuration (i.e. data may be
  //         arriving over the network) and the hardware/driver/source module
  //         implementation
  //ACE_ASSERT (!(message_inout->length () % sampleIterator_.dataSampleSize_));
  //ACE_ASSERT (!(message_inout->length () % sampleIterator_.soundSampleSize_));

  unsigned int number_of_samples;
  unsigned int samples_to_write;
  size_t offset = 0;
  unsigned int tail_slot;
  ACE_Message_Block* message_block_p = message_inout;
  // *NOTE*: make sure there's no switch between computation of individual channels
  bool compute_fft_b =
    (inherited::configuration_->spectrumAnalyzerConfiguration->mode == STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTRUM ||
     inherited::configuration_->spectrumAnalyzerConfiguration->mode == STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTROGRAM);

next:
  number_of_samples =
    message_block_p->length () / sampleIterator_.dataSampleSize_;

  do
  {
    samples_to_write = std::min (inherited2::slots_, number_of_samples);
//    bufferedSamples_ += samples_to_write;
    tail_slot = inherited2::slots_ - samples_to_write;
    sampleIterator_.buffer_ =
      reinterpret_cast<uint8_t*> (message_block_p->rd_ptr ()) + offset;
    for (unsigned int i = 0; i < inherited2::channels_; ++i)
    {
      // step1a: copy the inbound sample data into the buffer array
      // *TODO*: in principle, this step can be avoided by keeping track of the
      //         'current' slot (see also: Common_Math_FFT::CopyIn())

      // make space for inbound samples at the end of the buffer, shifting
      // previous samples towards the beginning
      ACE_OS::memmove (&(inherited2::buffer_[i][0]), &(inherited2::buffer_[i][samples_to_write]), tail_slot * sizeof (ValueType));

      // copy the sample data to the tail end of the buffer as ValueType
      for (unsigned int j = 0; j < samples_to_write; ++j)
        inherited2::buffer_[i][tail_slot + j] = sampleIterator_.get (j, i);

      // step1b: apply window function ?
      switch (inherited::configuration_->spectrumAnalyzerConfiguration->windowFunction)
      {
        case STREAM_VISUALIZATION_WINDOWFUNCTION_NONE:
          break;
        case STREAM_VISUALIZATION_WINDOWFUNCTION_BLACKMAN:
        { // *NOTE*: alpha = 0.16
          for (unsigned int j = 0; j < samples_to_write; ++j)
            inherited2::buffer_[i][tail_slot + j] *= (static_cast<ValueType> (0.42) - static_cast<ValueType> (0.5) * std::cos ((static_cast<ValueType> (2.0 * M_PI) * j) / static_cast<ValueType> (samples_to_write - 1)) + static_cast<ValueType> (0.08) * std::cos ((static_cast<ValueType> (4.0 * M_PI) * j) / static_cast<ValueType> (samples_to_write - 1)));
          break;
        }
        case STREAM_VISUALIZATION_WINDOWFUNCTION_HAMMING:
        {
          for (unsigned int j = 0; j < samples_to_write; ++j)
            inherited2::buffer_[i][tail_slot + j] *= (static_cast<ValueType> (0.54) - static_cast<ValueType> (0.46) * std::cos ((static_cast<ValueType> (2.0 * M_PI) * j) / static_cast<ValueType> (samples_to_write - 1)));
          break;
        }
        case STREAM_VISUALIZATION_WINDOWFUNCTION_HANN:
        {
          for (unsigned int j = 0; j < samples_to_write; ++j)
            inherited2::buffer_[i][tail_slot + j] *= (static_cast<ValueType> (0.5) * (static_cast<ValueType> (1.0) - std::cos (static_cast<ValueType> (2.0 * M_PI) * (j / static_cast<ValueType> (samples_to_write - 1)))));
          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("%s: invalid/unknown window function type (was: %d), continuing\n"),
                      inherited::mod_->name (),
                      inherited::configuration_->spectrumAnalyzerConfiguration->windowFunction));
          break;
        }
      } // end SWITCH

      // step1c: process sample data ?
      if (compute_fft_b)
      {
        // initialize the FFT working set buffer(, transform to complex)
        inherited2::Setup (i);

//        if (bufferedSamples_ >= inherited2::slots_)
//        {
          // compute FFT
        inherited2::Compute (i);
//        } // end IF
      } // end IF
    } // end FOR
//    if (bufferedSamples_ >= inherited2::slots_)
//      bufferedSamples_ -= inherited2::slots_;

    offset += (sampleIterator_.dataSampleSize_ * samples_to_write);
    number_of_samples -= samples_to_write;
    if (likely (!number_of_samples))
    {
      message_block_p = message_block_p->cont ();
      if (unlikely (message_block_p))
      {
        offset = 0;
        goto next;
      } // end IF
    } // end IF
  } while (message_block_p);

  //if (compute_fft_b)
  //  inherited2::ComputeMaxValue ();
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
void
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::handleSessionMessage (SessionMessageType*& message_inout,
                                                                                        bool& passMessageDownstream_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::handleSessionMessage"));

  ACE_UNUSED_ARG (passMessageDownstream_out);

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);

  // int result = -1;
  unsigned int data_sample_size, sound_sample_size, channels, sample_rate;
  int sample_byte_order;
  bool is_signed_format, is_floating_point_format;
  double max_value_d;
  bool result_2;

  switch (message_inout->type ())
  {
    case STREAM_SESSION_MESSAGE_ABORT:
      goto end;
    case STREAM_SESSION_MESSAGE_BEGIN:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::configuration_);
      ACE_ASSERT (inherited::configuration_->spectrumAnalyzerConfiguration);
      ACE_ASSERT (inherited::sessionData_);
      SessionDataType& session_data_r =
        const_cast<SessionDataType&> (inherited::sessionData_->getR ());
      ACE_ASSERT (!session_data_r.formats.empty ());

      typename TimerManagerType::INTERFACE_T* itimer_manager_p = NULL;
      bool shutdown = false;

#if defined (ACE_WIN32) || defined (ACE_WIN64)
      struct _AMMediaType media_type_s;
      ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
      inherited::getMediaType (session_data_r.formats.back (),
                               STREAM_MEDIATYPE_AUDIO,
                               media_type_s);
      ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_WaveFormatEx));
      struct tWAVEFORMATEX* waveformatex_p =
        reinterpret_cast<struct tWAVEFORMATEX*> (media_type_s.pbFormat);
      ACE_ASSERT (waveformatex_p);
      sound_sample_size = (waveformatex_p->wBitsPerSample / 8);
      //data_sample_size = waveformatex_p->nBlockAlign;
      data_sample_size = waveformatex_p->nChannels * sound_sample_size;
      // *NOTE*: apparently, all Win32 sound data is little endian only
      sample_byte_order = 0x0123;
      // *NOTE*: "...If the audio contains 8 bits per sample, the audio samples
      //         are unsigned values. (Each audio sample has the range 0255.)
      //         If the audio contains 16 bits per sample or higher, the audio
      //         samples are signed values. ..."
      is_signed_format = !(sound_sample_size == 1);
      is_floating_point_format =
        Stream_MediaFramework_DirectSound_Tools::isFloat (*waveformatex_p);

      channels = waveformatex_p->nChannels;
      sample_rate = waveformatex_p->nSamplesPerSec;

      Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
      struct Stream_MediaFramework_ALSA_MediaType media_type_s;
      inherited::getMediaType (session_data_r.formats.back (),
                               STREAM_MEDIATYPE_AUDIO,
                               media_type_s);
      sound_sample_size = (snd_pcm_format_width (media_type_s.format) / 8);
      data_sample_size = sound_sample_size * media_type_s.channels;
      sample_byte_order =
        ((snd_pcm_format_little_endian (media_type_s.format) == 1) ? 0x0123
                                                                   : -1);
      is_signed_format = (snd_pcm_format_signed (media_type_s.format) == 1);
      is_floating_point_format =
        (snd_pcm_format_linear (media_type_s.format) == 0);
      if (is_floating_point_format)
        is_signed_format = true;

      channels = media_type_s.channels;
      sample_rate = media_type_s.rate;
#endif // ACE_WIN32 || ACE_WIN64

#if GTK_CHECK_VERSION (4,0,0)
      GdkSurface* window_h =
#else
      GdkWindow* window_h =
#endif // GTK_CHECK_VERSION (4,0,0)
        NULL;

      result_2 = sampleIterator_.initialize (data_sample_size,
                                             sound_sample_size,
                                             is_signed_format,
                                             is_floating_point_format,
                                             sample_byte_order);
      if (unlikely (!result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to initialize sample iterator, aborting\n"),
                    inherited::mod_->name ()));
        goto error;
      } // end IF

      result_2 =
        inherited2::Initialize (channels,
                                inherited::configuration_->spectrumAnalyzerConfiguration->numberOfBins,
                                sample_rate);
      if (unlikely (!result_2))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Common_Math_FFT(W)::initialize(), aborting\n"),
                    inherited::mod_->name ()));
        goto error;
      } // end IF

      channelFactor_ = width_ / static_cast<double> (inherited2::channels_);
      scaleFactorX_ =
        width_ / static_cast<double> (inherited2::channels_ * inherited2::slots_);
      // *NOTE*: there are only (N/2)-1 meaningful values for real-valued data
      scaleFactorX_2 =
        width_ / static_cast<double> (inherited2::channels_ * (inherited2::halfSlots_ - 1));
      max_value_d =
        static_cast<double> (Common_Tools::max<ACE_UINT64> (sound_sample_size, is_signed_format));
      scaleFactorY_ =
        (is_floating_point_format ? static_cast<double> (halfHeight_)
                                  : is_signed_format ? static_cast<double> (halfHeight_) / max_value_d
                                                     : static_cast<double> (height_) / max_value_d);
      scaleFactorY_2 = scaleFactorY_ * 2.0;

      window_h =
        inherited::configuration_->spectrumAnalyzerConfiguration->window ? inherited3::convert (inherited::configuration_->spectrumAnalyzerConfiguration->window)
                                                                         : NULL/*inherited::window_*/;
      if (!window_h)
        goto continue_;
      setP (window_h);
      if (unlikely (!surface_))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to Stream_Module_Vis_GTK_Cairo_T::setP(%@), aborting\n"),
                    inherited::mod_->name (),
                    window_h));
        goto error;
      } // end IF

continue_:
      // handle the main loop ?
      inherited::threadCount_ =
        //(inherited::window_ ? 2 : 1); // mainloop + renderer : renderer only
        (inherited::window_ ? 1 : 0); // mainloop : N/A
      if (inherited::threadCount_)
        inherited::start (NULL);
      inherited::threadCount_ = 0;
      shutdown = true;

      inSession_ = true;

      break;

error:
      if (shutdown)
      {
        //inherited::control (ACE_Message_Block::MB_STOP);
        if (inherited::window_)
        {
#if GTK_CHECK_VERSION (3,6,0)
#else
          gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
          //if (inherited::thr_count_ == 2)
#if GTK_CHECK_VERSION (3,10,0)
          gtk_window_close (inherited::window_); inherited::window_ = NULL;
#else
          gtk_widget_destroy (GTK_WIDGET (inherited::window_)); inherited::window_ = NULL;
#endif // GTK_CHECK_VERSION (3,10,0)
          gtk_main_quit ();
#if GTK_CHECK_VERSION (3,6,0)
#else
          gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
        } // end IF
      } // end IF

      inherited::TASK_BASE_T::notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_RESIZE:
    {
      // sanity check(s)
      ACE_ASSERT (inherited::configuration_);
      ACE_ASSERT (inherited::configuration_->spectrumAnalyzerConfiguration);
      // ACE_ASSERT (inherited::sessionData_);
      // typename SessionDataContainerType::DATA_T& session_data_r =
      //   const_cast<typename SessionDataContainerType::DATA_T&> (inherited::sessionData_->getR ());
      // // *TODO*: remove type inference
      // ACE_ASSERT (!session_data_r.formats.empty ());
      // ACE_ASSERT (session_data_r.lock);

// #if defined (ACE_WIN32) || defined (ACE_WIN64)
//       struct _AMMediaType media_type_s;
//       ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
//       inherited::getMediaType (session_data_r.formats.back (),
//                                STREAM_MEDIATYPE_AUDIO,
//                                media_type_s);
//       ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_WaveFormatEx));
//       struct tWAVEFORMATEX* waveformatex_p =
//         reinterpret_cast<struct tWAVEFORMATEX*> (media_type_s.pbFormat);
//       ACE_ASSERT (waveformatex_p);
//       sound_sample_size = (waveformatex_p->wBitsPerSample / 8);
//       //data_sample_size = waveformatex_p->nBlockAlign;
//       data_sample_size = waveformatex_p->nChannels * sound_sample_size;
//       // *NOTE*: apparently, all Win32 sound data is little endian only
//       sample_byte_order = 0x0123;
//       // *NOTE*: "...If the audio contains 8 bits per sample, the audio samples
//       //         are unsigned values. (Each audio sample has the range 0255.)
//       //         If the audio contains 16 bits per sample or higher, the audio
//       //         samples are signed values. ..."
//       is_signed_format = !(sound_sample_size == 1);
//       is_floating_point_format =
//         Stream_MediaFramework_DirectSound_Tools::isFloat (*waveformatex_p);

//       channels = waveformatex_p->nChannels;
//       sample_rate = waveformatex_p->nSamplesPerSec;

//       Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
// #else
//       struct Stream_MediaFramework_ALSA_MediaType media_type_s;
//       inherited::getMediaType (session_data_r.formats.back (),
//                                STREAM_MEDIATYPE_AUDIO,
//                                media_type_s);
//       sound_sample_size = (snd_pcm_format_width (media_type_s.format) / 8);
//       data_sample_size = sound_sample_size * media_type_s.channels;
//       sample_byte_order =
//         ((snd_pcm_format_little_endian (media_type_s.format) == 1) ? 0x0123
//                                                                    : -1);
//       is_signed_format = (snd_pcm_format_signed (media_type_s.format) == 1);
//       is_floating_point_format =
//         (snd_pcm_format_linear (media_type_s.format) == 0);
//       if (is_floating_point_format)
//         is_signed_format = true;
//       channels = media_type_s.channels;
//       sample_rate = media_type_s.rate;
// #endif // ACE_WIN32 || ACE_WIN64

#if GTK_CHECK_VERSION (4,0,0)
      GdkSurface* window_h = NULL;
#else
      GdkWindow* window_h = NULL;
#endif // GTK_CHECK_VERSION (4,0,0)

//       result_2 = sampleIterator_.initialize (data_sample_size,
//                                              sound_sample_size,
//                                              is_signed_format,
//                                              is_floating_point_format,
//                                              sample_byte_order);
//       if (unlikely (!result_2))
//       {
//         ACE_DEBUG ((LM_ERROR,
//                     ACE_TEXT ("%s: failed to initialize sample iterator, aborting\n"),
//                     inherited::mod_->name ()));
//         goto error_2;
//       } // end IF

//       result_2 =
//         inherited2::Initialize (channels,
//                                 inherited::configuration_->spectrumAnalyzerConfiguration->numberOfBins,
//                                 sample_rate);
//       if (unlikely (!result_2))
//       {
//         ACE_DEBUG ((LM_ERROR,
//                     ACE_TEXT ("%s: failed to Common_Math_FFT(W)::initialize(), aborting\n"),
//                     inherited::mod_->name ()));
//         goto error_2;
//       } // end IF

      window_h =
        inherited3::convert (inherited::configuration_->spectrumAnalyzerConfiguration->window);
      ACE_ASSERT (window_h);
      setP (window_h);

      inherited::resizing_ = false;

      break;

error_2:
      inherited::TASK_BASE_T::notify (STREAM_SESSION_MESSAGE_ABORT);

      break;
    }
    case STREAM_SESSION_MESSAGE_END:
    {
end:
      inSession_ = false;

      if (idleUpdate_)
      {
        g_source_remove (idleUpdate_); idleUpdate_ = 0;
      } // end IF

      if (inherited::window_)
      {
#if GTK_CHECK_VERSION (3,6,0)
#else
        gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
        //if (inherited::thr_count_ == 2)
        if (inherited::thr_count_ > 0)
        {
#if GTK_CHECK_VERSION (3,10,0)
          gtk_window_close (inherited::window_); inherited::window_ = NULL;
#else
          gtk_widget_destroy (GTK_WIDGET (inherited::window_)); inherited::window_ = NULL;
#endif // GTK_CHECK_VERSION (3,10,0)
          gtk_main_quit ();
        } // end IF
#if GTK_CHECK_VERSION (3,6,0)
#else
        gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)

        if (likely (CBData_.context))
          cairo_destroy (CBData_.context);
        ACE_OS::memset (&CBData_, 0, sizeof (struct acestream_visualization_gtk_cairo_cbdata));
      } // end IF
//      if (likely (inherited::mainLoop_ &&
//                  g_main_loop_is_running (inherited::mainLoop_)))
//        g_main_loop_quit (inherited::mainLoop_);

      // *IMPORTANT NOTE*: at this stage no new data should be arriving
      //                   --> join with the renderer thread
      //if (inherited::thr_count_ > 0)
      //{
      //  Common_ITask* itask_p = this;
      //  itask_p->stop (true,   // wait ?
      //                 false); // high priority ?
      //  ACE_DEBUG ((LM_DEBUG,
      //              ACE_TEXT ("%s: joined renderer thread\n"),
      //              inherited::mod_->name ()));
      //} // end IF

//      if (likely (inherited::mainLoop_))
//      {
//        g_main_loop_unref (inherited::mainLoop_); inherited::mainLoop_ = NULL;
//      } // end IF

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
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
int
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::svc (void)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::svc"));

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#if COMMON_OS_WIN32_TARGET_PLATFORM (0x0A00) // _WIN32_WINNT_WIN10
  Common_Error_Tools::setThreadName (inherited::threadName_, NULL);
#else
  Common_Error_Tools::setThreadName (inherited::threadName_, 0);
#endif // _WIN32_WINNT_WIN10
#endif // ACE_WIN32 || ACE_WIN64

  static bool is_first_b = true;
  bool is_first_2 = false;
  int result = 0;
  int result_2 = -1;
  ACE_Message_Block* message_block_p = NULL;
  int error = 0;

  { ACE_GUARD_RETURN (ACE_Thread_Mutex, aGuard, inherited::lock_, -1);
    if (is_first_b)
    {
      is_first_b = false;
      is_first_2 = true; // *TODO*: there must be a better way to do this...
    } // end IF
  } // end lock scope
  if (is_first_2 && inherited::window_)
  {
    ACE_DEBUG ((LM_DEBUG,
                ACE_TEXT ("%s: gtk dispatch thread (id: %t, group: %d) starting\n"),
                inherited::mod_->name (),
                inherited::grp_id_));

#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_enter ();
#endif // GTK_CHECK_VERSION (3,6,0)
    GtkWidget* widget_p = GTK_WIDGET (inherited::window_);

    // *NOTE*: GTK3 seems not to support drawing on a window itself
    //         --> draw into a drawing area instead
    // *TODO*: GTK2 does support drawing on a window, but resizing it does not
    //         extend the canvas...
#if GTK_CHECK_VERSION (3,0,0)
    GtkWidget* box_p = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add (GTK_CONTAINER (inherited::window_), box_p);
    GtkWidget* drawing_area_p = gtk_drawing_area_new ();
    gtk_box_pack_start (GTK_BOX (box_p), drawing_area_p, TRUE, TRUE, 0);
    widget_p = drawing_area_p;
#endif // GTK_CHECK_VERSION (3,0,0)
    gtk_widget_set_app_paintable (widget_p, TRUE);
    gtk_widget_set_double_buffered (widget_p, FALSE);
    gtk_widget_show_all (GTK_WIDGET (inherited::window_));

#if GTK_CHECK_VERSION (4,0,0)
    GtkNative* native_p = gtk_widget_get_native (widget_p);
    ACE_ASSERT (native_p);
    CBData_.window = gtk_native_get_surface (native_p);
#else
    CBData_.window = gtk_widget_get_window (widget_p);
#endif // GTK_CHECK_VERSION (4,0,0)
    ACE_ASSERT (CBData_.window);
    if (unlikely (!initialize_Cairo (CBData_.window,
                                     CBData_.context)))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::initialize_Cairo(), aborting\n"),
                  inherited::mod_->name ()));
#if GTK_CHECK_VERSION (3,6,0)
#else
      gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)
      result = -1;
      goto done;
    } // end IF
    setP (CBData_.window);

    gulong result_3 =
#if GTK_CHECK_VERSION (3,0,0)
      g_signal_connect (G_OBJECT (widget_p),
                        ACE_TEXT_ALWAYS_CHAR ("draw"),
                        G_CALLBACK (acestream_visualization_gtk_cairo_draw_cb),
                        &CBData_);
    ACE_ASSERT (result_3);
#else
      g_signal_connect (G_OBJECT (widget_p),
                        ACE_TEXT_ALWAYS_CHAR ("expose-event"),
                        G_CALLBACK (acestream_visualization_gtk_cairo_expose_event_cb),
                        &CBData_);
    ACE_ASSERT (result_3);
//    result_3 =
//      g_signal_connect (G_OBJECT (widget_p),
//                        ACE_TEXT_ALWAYS_CHAR ("configure-event"),
//                        G_CALLBACK (acestream_visualization_gtk_cairo_configure_event_cb),
//                        &CBData_);
//    ACE_ASSERT (result_3);
#endif // GTK_CHECK_VERSION(3,0,0)
    result_3 =
      g_signal_connect (G_OBJECT (widget_p),
                        ACE_TEXT_ALWAYS_CHAR ("size-allocate"),
                        G_CALLBACK (acestream_visualization_gtk_cairo_size_allocate_cb),
                        &CBData_);
    ACE_ASSERT (result_3);

    idleUpdate_ = g_timeout_add (COMMON_UI_REFRESH_DEFAULT_VIDEO_MS,
                                 acestream_visualization_gtk_cairo_idle_update_cb,
                                 &CBData_);
#if GTK_CHECK_VERSION (3,6,0)
#else
    gdk_threads_leave ();
#endif // GTK_CHECK_VERSION (3,6,0)

    result = inherited::svc ();

    goto done;
  } // end IF

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: renderer thread (id: %t, group: %d) starting\n"),
              inherited::mod_->name (),
              inherited::grp_id_));

  // process update events
  do
  {
    message_block_p = NULL;
    result_2 = inherited::getq (message_block_p, NULL);
    if (unlikely (result_2 == -1))
    {
      error = ACE_OS::last_error ();
      if (error != EWOULDBLOCK) // Win32: 10035
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: failed to ACE_Task::getq(): \"%m\", aborting\n"),
                    inherited::mod_->name ()));
      break;
    } // end IF
    ACE_ASSERT (message_block_p);

    switch (message_block_p->msg_type ())
    {
      case ACE_Message_Block::MB_STOP:
      {
        message_block_p->release (); message_block_p = NULL;
        goto done;
      }
      case ACE_Message_Block::MB_EVENT:
      {
        dispatch (&CBData_);
        // *WARNING*: control falls through
        ACE_FALLTHROUGH;
      }
      default:
      {
        message_block_p->release (); message_block_p = NULL;
        break;
      }
    } // end SWITCH
  } while (true);
  result = -1;

done:
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("%s: %s thread (id: %t, group: %d) leaving\n"),
              ((is_first_2 && inherited::window_) ? ACE_TEXT ("gtk dispatch") : ACE_TEXT ("renderer")),
              inherited::mod_->name (),
              inherited::grp_id_));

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
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
bool
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
#if GTK_CHECK_VERSION (4,0,0)
                                                  AlgorithmType>::initialize_Cairo (GdkSurface* window_in,
#else
                                                  AlgorithmType>::initialize_Cairo (GdkWindow* window_in,
#endif // GTK_CHECK_VERSION (4,0,0)
                                                                                    cairo_t*& cairoContext_out)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::initialize_Cairo"));

  // sanity check(s)
  ACE_ASSERT (window_in);
  ACE_ASSERT (!cairoContext_out);

#if GTK_CHECK_VERSION (3,22,0)
  if (cairoRegion_)
  {
    cairo_region_destroy (cairoRegion_); cairoRegion_ = NULL;
  } // end IF
#endif // GTK_CHECK_VERSION (3,22,0)

#if GTK_CHECK_VERSION (4,0,0)
  if (drawingContext_)
  {
    g_object_unref (drawingContext_); drawingContext_ = NULL;
  } // end IF

  drawingContext_ = gdk_surface_create_cairo_context (window_in);
  if (unlikely (!drawingContext_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_surface_create_cairo_context(), aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF
  cairoContext_out = gdk_drawing_context_get_cairo_context (drawingContext_);
#endif // GTK_CHECK_VERSION (4,0,0)
#if GTK_CHECK_VERSION (3,22,0)
  cairoRegion_ = cairo_region_create ();
  ACE_ASSERT (cairoRegion_);
#else
  cairoContext_out = gdk_cairo_create (window_in);
  if (unlikely (!cairoContext_out))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_cairo_create(), aborting\n"),
                inherited::mod_->name ()));
    return false;
  } // end IF
#endif // GTK_CHECK_VERSION (3,22,0)

  if (cairoContext_out)
  {
    //cairo_set_line_cap (cairoContext_out, CAIRO_LINE_CAP_BUTT);
    cairo_set_line_width (cairoContext_out, 1.0);
    //cairo_set_line_join (cairoContext_out, CAIRO_LINE_JOIN_MITER);
    //cairo_set_dash (cairoContext_out, NULL, 0, 0.0);
  } // end IF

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
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
void
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
#if GTK_CHECK_VERSION (4,0,0)
                                                  AlgorithmType>::setP (GdkSurface* window_in)
#else
                                                  AlgorithmType>::setP (GdkWindow* window_in)
#endif // GTK_CHECK_VERSION (4,0,0)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::setP"));

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  if (!inherited::sessionData_)
    return;
  if (likely (surface_))
  {
    g_object_unref (surface_); surface_ = NULL;
  } // end IF
  ACE_ASSERT (window_in);

  unsigned int sample_rate = 0;
  unsigned int sound_sample_size = 0;
  bool is_floating_point_format = false;
  const SessionDataType& session_data_r = inherited::sessionData_->getR ();
  ACE_ASSERT (!session_data_r.formats.empty ());

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _AMMediaType media_type_s;
  ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
  inherited::getMediaType (session_data_r.formats.back (),
                           STREAM_MEDIATYPE_AUDIO,
                           media_type_s);
  ACE_ASSERT (InlineIsEqualGUID (media_type_s.formattype, FORMAT_WaveFormatEx));
  struct tWAVEFORMATEX* waveformatex_p =
    reinterpret_cast<struct tWAVEFORMATEX*> (media_type_s.pbFormat);
  ACE_ASSERT (waveformatex_p);
  sample_rate = waveformatex_p->nSamplesPerSec;
  sound_sample_size = waveformatex_p->wBitsPerSample / 8;
  is_floating_point_format =
    Stream_MediaFramework_DirectSound_Tools::isFloat (*waveformatex_p);
  Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#else
  struct Stream_MediaFramework_ALSA_MediaType media_type_s;
  inherited::getMediaType (session_data_r.formats.back (),
                           STREAM_MEDIATYPE_AUDIO,
                           media_type_s);
  sample_rate = media_type_s.rate;
  sound_sample_size = (snd_pcm_format_width (media_type_s.format) / 8);
  is_floating_point_format =
    (snd_pcm_format_linear (media_type_s.format) == 0);
#endif // ACE_WIN32 || ACE_WIN64

#if GTK_CHECK_VERSION (4,0,0)
   width_ = gdk_surface_get_width (window_in);
   height_ = gdk_surface_get_height (window_in);
#elif GTK_CHECK_VERSION (3,0,0)
   gdk_window_get_geometry (window_in,
                            NULL,
                            NULL,
                            &width_,
                            &height_);
#elif GTK_CHECK_VERSION (2,0,0)
  gdk_window_get_geometry (window_in,
                           NULL,
                           NULL,
                           &width_,
                           &height_,
                           NULL);
#endif /* GTK_CHECK_VERSION (x,0,0) */
  ACE_ASSERT (height_); ACE_ASSERT (width_);
  halfHeight_ = height_ / 2;

  channelFactor_ = width_ / static_cast<double> (inherited2::channels_);
  scaleFactorX_ =
    width_ / static_cast<double> (inherited2::channels_ * inherited2::slots_);
  // *NOTE*: there are only (N/2)-1 meaningful values for real-valued data
  scaleFactorX_2 =
    width_ / static_cast<double> (inherited2::channels_ * (inherited2::halfSlots_ - 1));
  double max_value_d =
    static_cast<double> (Common_Tools::max<ACE_UINT64> (sound_sample_size, sampleIterator_.isSignedSampleFormat_));
  scaleFactorY_ =
    (is_floating_point_format ? static_cast<double> (halfHeight_)
                              : sampleIterator_.isSignedSampleFormat_ ? static_cast<double> (halfHeight_) / max_value_d
                                                                      : static_cast<double> (height_) / max_value_d);
  scaleFactorY_2 = scaleFactorY_ * 2.0;

  //#if GTK_CHECK_VERSION (3,6,0)
  //#else
  //  GDK_THREADS_ENTER ();
  //#endif // GTK_CHECK_VERSION (3,6,0)

  surface_ =
#if GTK_CHECK_VERSION (4,0,0)
    gdk_surface_create_similar_surface (window_in,
                                        CAIRO_CONTENT_COLOR_ALPHA,
                                        gdk_surface_get_width (window_in),
                                        gdk_surface_get_height (window_in));
  if (unlikely (!surface_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_surface_create_similar_surface(%@), returning\n"),
                inherited::mod_->name (),
                window_in));
    return;
  } // end IF
#elif GTK_CHECK_VERSION (3,10,0)
    gdk_window_create_similar_image_surface (window_in,
                                             CAIRO_FORMAT_ARGB32,
                                             gdk_window_get_width (window_in),
                                             gdk_window_get_height (window_in),
                                             gdk_window_get_scale_factor (window_in));
  if (unlikely (!surface_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_window_create_similar_image_surface(%@), returning\n"),
                inherited::mod_->name (),
                window_in));
    return;
  } // end IF
#elif GTK_CHECK_VERSION (3,0,0)
    //gdk_pixbuf_get_from_window (window_in,
    //                            0, 0,
    //                            gdk_window_get_width (window_in),
    //                            gdk_window_get_height (window_in));
    gdk_pixbuf_new (GDK_COLORSPACE_RGB,
                    TRUE,
                    8,
                    gdk_window_get_width (window_in),
                    gdk_window_get_height (window_in));
  if (unlikely (!surface_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_pixbuf_new(%@): \"%m\", returning\n"),
                inherited::mod_->name (),
                window_in));
    //#if GTK_CHECK_VERSION (3,6,0)
    //#else
    //    GDK_THREADS_LEAVE ();
    //#endif // GTK_CHECK_VERSION (3,6,0)
    return;
  } // end IF
//  GdkPixbuf* scaled_pixbuf_p = gdk_pixbuf_scale_simple (surface_,
//#if defined (ACE_WIN32) || defined (ACE_WIN64)
//                                                        resolution_s.cx,
//                                                        resolution_s.cy,
//#else
//                                                        resolution_s.width,
//                                                        resolution_s.height,
//#endif // ACE_WIN32 || ACE_WIN64
//                                                        GDK_INTERP_NEAREST);
//  ACE_ASSERT (scaled_pixbuf_p);
//  g_object_unref (surface_);
//  surface_ = scaled_pixbuf_p;
#elif GTK_CHECK_VERSION (2,0,0)
    gdk_pixbuf_get_from_drawable (NULL,
                                  GDK_DRAWABLE (window_in),
                                  NULL,
                                  0, 0,
                                  0, 0,
                                  gdk_window_get_width (window_in),
                                  gdk_window_get_height (window_in));
  if (unlikely (!surface_))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to gdk_pixbuf_get_from_drawable(%@), returning\n"),
                inherited::mod_->name (),
                window_in));
    //#if GTK_CHECK_VERSION (3,6,0)
    //#else
    //    GDK_THREADS_LEAVE ();
    //#endif // GTK_CHECK_VERSION (3,6,0)
    return;
  } // end IF
#else
    NULL;
  ACE_ASSERT (false);
  ACE_NOTSUP_RETURN (false);
  ACE_NOTREACHED (return;)
#endif // GTK_CHECK_VERSION

#if GTK_CHECK_VERSION (3,10,0)
  ACE_ASSERT (cairo_surface_status (surface_) == CAIRO_STATUS_SUCCESS);
  ACE_ASSERT (cairo_surface_get_type (surface_) == CAIRO_SURFACE_TYPE_IMAGE);
#else
  ACE_ASSERT (GDK_IS_PIXBUF (surface_));
#endif // GTK_CHECK_VERSION (3,10,0)

  //#if GTK_CHECK_VERSION (3,6,0)
  //#else
  //  GDK_THREADS_LEAVE ();
  //#endif // GTK_CHECK_VERSION (3,6,0)

  y_bin_map_.clear ();
  for (int y = 0; y < height_; ++y)
  {
    double norm_y = 1.0 - ((double)y / (double)(height_ - 1));
    double log_min =
      std::log10 (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_MIN_FREQUENCY_HZ_D);
    double log_max =
      std::log10 (static_cast<double> (sample_rate) / 2.0); // *NOTE*: this is the maximum frequency that can be represented by the FFT (Nyquist frequency)
      //std::log10 (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_MAX_FREQUENCY_HZ_D);
    double freq = std::pow (10.0, log_min + norm_y * (log_max - log_min));

    double bin_width = (double)sample_rate / (double)inherited2::slots_;
    int bin = (int)(freq / bin_width);
    if (bin < 1)
      bin = 1;
    else if (bin >= inherited2::halfSlots_ + 1)
      bin = inherited2::halfSlots_ + 1 - 1;

    y_bin_map_.push_back (bin);
  } // end FOR
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
void
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::dispatch (void* userData_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::dispatch"));

  if (unlikely (inherited::resizing_ || !inSession_))
    return;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  struct acestream_visualization_gtk_cairo_cbdata* cbdata_p =
    static_cast<struct acestream_visualization_gtk_cairo_cbdata*> (userData_in);
  ACE_ASSERT (cbdata_p);
  ACE_ASSERT (cbdata_p->window);

  cairo_t* context_p = NULL;
#if GTK_CHECK_VERSION (4,0,0)
  ACE_ASSERT (cairoRegion_);
  ACE_ASSERT (drawingContext_);
  gdk_draw_context_begin_frame (GDK_DRAW_CONTEXT (drawingContext_),
                                cairoRegion_);
  context_p = gdk_cairo_context_cairo_create (drawingContext_);
#elif GTK_CHECK_VERSION (3,22,0)
  ACE_ASSERT (cairoRegion_);
  GdkDrawingContext* drawing_context_p =
    gdk_window_begin_draw_frame (cbdata_p->window,
                                 cairoRegion_);
  ACE_ASSERT (drawing_context_p);
  context_p = gdk_drawing_context_get_cairo_context (drawing_context_p);
#elif GTK_CHECK_VERSION (3,10,0)
  ACE_ASSERT (cbdata_p->context);
  cairo_surface_t* surface_p = NULL;
  context_p = cbdata_p->context;
#else
/*#define CAIRO_ERROR_WORKAROUND(X)                                \
 if (cairo_status (X) != CAIRO_STATUS_SUCCESS) {                \
   cairo_destroy (cbdata_p->context); cbdata_p->context = NULL; \
   cbdata_p->context = gdk_cairo_create (cbdata_p->window);     \
   ACE_ASSERT (cbdata_p->context);                              \
   cairo_set_line_width (cbdata_p->context, 1.0);               \
 } // end IF*/
  ACE_ASSERT (cbdata_p->context);
  context_p = cbdata_p->context;
#endif // GTK_CHECK_VERSION ()
  ACE_ASSERT (context_p);

  // step1: clear the window(s)
  // *NOTE*: not required if the widget is double-buffered...
  cairo_set_source_rgb (context_p, 0.0, 0.0, 0.0);
  cairo_rectangle (context_p, 0.0, 0.0, width_, height_);
  cairo_fill (context_p);

  // step2a: draw signal graphics
  cairo_set_source_rgb (context_p, 0.0, 1.0, 0.0); // green
  for (unsigned int i = 0; i < inherited2::channels_; ++i)
  {
    switch (inherited::configuration_->spectrumAnalyzerConfiguration->mode)
    {
      case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_OSCILLOSCOPE:
      {
        // step2aa: draw a thin polyline
        cairo_move_to (context_p,
                       static_cast<double> (i) * channelFactor_,
                       (sampleIterator_.isSignedSampleFormat_ ? static_cast<double> (halfHeight_)
                                                              : static_cast<double> (height_)));
        for (unsigned int j = 0; j < inherited2::slots_; ++j)
          cairo_line_to (context_p,
                         (static_cast<double> (i) * channelFactor_) + (static_cast<double> (j) * scaleFactorX_),
                         (sampleIterator_.isSignedSampleFormat_ ? static_cast<double> (halfHeight_) - (inherited2::buffer_[i][j] * scaleFactorY_)
                                                                : static_cast<double> (height_) - (inherited2::buffer_[i][j] * scaleFactorY_2)));

        break;
      }
      case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTRUM:
      {
        double x, y, magnitude_d;
        // step2aa: draw thin columns
        // *IMPORTANT NOTE*: - the first ('DC'-)slot does not contain frequency
        //                     information --> j = 1
        //                   - the slots N/2 - N are mirrored and do not contain
        //                     additional information
        //                     --> there are only N/2 - 1 meaningful values

        //static double logMinFreq_d = log10 (100.0); // <-- min frequency to display
        for (unsigned int j = 1; j < inherited2::halfSlots_; ++j)
        {
          // method2: logarithmic scale
          //x =
          //  (static_cast<double> (i) * channelFactor_) + 
          //  (log10 (static_cast<double> (inherited2::Frequency (j))) - logMinFreq_d) * ((width_ - 1) / 2.0) / (log10 (inherited2::sampleRate_ / 2.0) - logMinFreq_d);
          // method1: linear scale
          x =
            (static_cast<double> (i) * channelFactor_) + (static_cast<double> (j - 1) * scaleFactorX_2);
          cairo_move_to (context_p,
                         x, static_cast<double> (height_));

          // method2: dB scale
          // *TODO*: needs normalization
          //magnitude_d = 10.0 * log10 (inherited2::SqMagnitude (j, i, false));
          //y = magnitude_d;
          // method1: (normalized-) magnitude
          //magnitude_d = inherited2::Magnitude (j, i, true);
          //y = static_cast<double> (height_) * magnitude_d;
          // *NOTE*: set 'normalize' (3rd parameter) to 'true' for more realism
          // magnitude_d = inherited2::Magnitude (j, i, false) / 5.0;
          //magnitude_d = inherited2::Magnitude2 (j, i, true) / 10.0; // *NOTE*: <-- tested with sine wave
          magnitude_d = inherited2::Magnitude (j, i, false);
          y =
            sampleIterator_.isSignedSampleFormat_ ? magnitude_d * scaleFactorY_ : magnitude_d * scaleFactorY_2;
          cairo_line_to (context_p,
                         x, static_cast<double> (height_) - y);
        } // end FOR

        break;
      }
      case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTROGRAM:
        break;
      case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_INVALID:
        break;
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("%s: invalid 2D mode (was: %d), returning\n"),
                    inherited::mod_->name (),
                    inherited::configuration_->spectrumAnalyzerConfiguration->mode));
        goto error;
      }
    } // end SWITCH
    cairo_stroke (context_p);

    // step2ab: draw a thin line between channels
    if (inherited::configuration_->spectrumAnalyzerConfiguration->mode != STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTROGRAM &&
        i > 0)
    {
      cairo_set_source_rgb (context_p, 1.0, 0.0, 0.0); //  red
      cairo_move_to (context_p,
                     static_cast<double> (i) * channelFactor_,
                     0);
      cairo_line_to (context_p,
                     static_cast<double> (i) * channelFactor_,
                     height_);
      cairo_stroke (context_p);
      cairo_set_source_rgb (context_p, 0.0, 1.0, 0.0); // green
    } // end IF
  } // end FOR

  if (inherited::configuration_->spectrumAnalyzerConfiguration->mode == STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTROGRAM)
  {
    std::vector<double> magnitudes_db (inherited2::halfSlots_ + 1, 0.0);
    // Compute magnitude in decibels (dB)
    double magnitude_d;
    for (unsigned int j = 1; j < inherited2::halfSlots_ + 1; ++j)
    {
      magnitude_d =
        sampleIterator_.isFloatingPointFormat_ ? inherited2::Magnitude (j, 0, false) / static_cast<double> (inherited2::halfSlots_)
                                               : inherited2::Magnitude (j, 0, false) / (static_cast<double> (inherited2::halfSlots_) * static_cast<double> (Common_Tools::max<ACE_UINT64> (sampleIterator_.soundSampleSize_, sampleIterator_.isSignedSampleFormat_)));
      magnitudes_db[j] = 20.0 * std::log10 (magnitude_d + 1e-12);
    } // end FOR

    // Shift entire 2D pixel buffer left by 1 pixel

    ACE_UINT32* pixels = NULL;
#if GTK_CHECK_VERSION (3,10,0)
    cairo_surface_flush (surface_);
    pixels =
      reinterpret_cast<ACE_UINT32*> (cairo_image_surface_get_data (surface_));
#else
    pixels =
      reinterpret_cast<ACE_UINT32*> (gdk_pixbuf_get_pixels (surface_));
#endif // GTK_CHECK_VERSION (3,10,0)
    ACE_ASSERT (pixels);
    ACE_UINT32* row;
    int bin;
    double norm_db;
    for (unsigned int y = 0; y < height_; ++y)
    {
      row = &pixels[y * width_];
      ACE_OS::memmove (row, row + 1, (width_ - 1) * sizeof (ACE_UINT32));

      // Draw newest frequency slice on the far-right column (WIDTH - 1)
      bin = y_bin_map_[y];
      norm_db =
        (magnitudes_db[bin] - STREAM_VIS_SPECTRUMANALYZER_DEFAULT_MIN_DB_D) / (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_MAX_DB_D - STREAM_VIS_SPECTRUMANALYZER_DEFAULT_MIN_DB_D);
      row[width_ - 1] = intensity_to_argb (norm_db);
    } // end FOR

#if GTK_CHECK_VERSION (3,10,0)
    cairo_surface_mark_dirty (surface_);
    ACE_ASSERT (context_p);
    cairo_set_source_surface (context_p, surface_, 0.0, 0.0);
    cairo_paint (context_p);
#elif GTK_CHECK_VERSION (3,0,0)
    //gdk_pixbuf_save (surface_, ACE_TEXT_ALWAYS_CHAR ("acestream_module gtk_cairo_pixbuf.png"), ACE_TEXT_ALWAYS_CHAR ("png"), NULL, NULL);

    ACE_ASSERT (context_p);
    gdk_cairo_set_source_pixbuf (context_p, surface_, 0.0, 0.0);
    //cairo_pattern_t* pattern_p = cairo_get_source (context_p);
    //ACE_ASSERT (pattern_p);
    //cairo_surface_t* surface_p = NULL;
    //cairo_pattern_get_surface (pattern_p, &surface_p);
    //ACE_ASSERT (surface_p);
    //cairo_surface_flush (surface_p);
    //cairo_surface_write_to_png (surface_p,
    //                            ACE_TEXT_ALWAYS_CHAR ("acestream_module gtk_cairo_in.png"));
    cairo_paint (context_p);
#else
    ACE_UNUSED_ARG (context_p);

    // sanity check(s)
    // ACE_ASSERT (inherited::configuration_);
    ACE_ASSERT (surface_);
    GdkWindow* window_h = cbdata_p->window;
      // inherited3::convert (inherited::configuration_->window);
    ACE_ASSERT (window_h);

    gdk_draw_pixbuf (GDK_DRAWABLE (window_h),
                     NULL,
                     surface_,
                     0, 0, 0, 0,
                     gdk_pixbuf_get_width (surface_),
                     gdk_pixbuf_get_height (surface_),
                     GDK_RGB_DITHER_NONE, 0, 0);
#endif // GTK_CHECK_VERSION (3,10,0)

    // #if GTK_CHECK_VERSION (3,0,0)
    //       cairo_surface_t* surface_p = cairo_get_target (context_p);
    //       ACE_ASSERT (surface_p);
    //       cairo_surface_flush (surface_p);
    //       //cairo_surface_write_to_png (surface_p,
    //       //                            ACE_TEXT_ALWAYS_CHAR ("acestream_module gtk_cairo_out.png"));
    // #endif // GTK_CHECK_VERSION (3,0,0)
  } // end IF

#if GTK_CHECK_VERSION (4,0,0)
  gdk_draw_context_end_frame (GDK_DRAW_CONTEXT (drawingContext_));
#elif GTK_CHECK_VERSION (3,22,0)
  gdk_window_end_draw_frame (cbdata_p->window,
                             drawing_context_p);
#elif GTK_CHECK_VERSION (3,10,0)
  surface_p = cairo_get_target (context_p);
  ACE_ASSERT (surface_p);
  cairo_surface_mark_dirty (surface_p);
  //ACE_ASSERT (cairo_surface_status (surface_p) == CAIRO_STATUS_SUCCESS);
  cairo_surface_flush (surface_p);
  //ACE_ASSERT (cairo_surface_status (surface_p) == CAIRO_STATUS_SUCCESS);
#else
  // *IMPORTANT NOTE*: this assert fails intermittently on Gtk2 Win32;
  //                   the result is CAIRO_STATUS_NO_MEMORY
  //ACE_ASSERT (cairo_status (context_p) == CAIRO_STATUS_SUCCESS);
  //CAIRO_ERROR_WORKAROUND (context_p);
#endif // GTK_CHECK_VERSION (4,0,0)

error:
  ;
}

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          typename ConfigurationType,
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          typename SessionDataType,
          typename SessionDataContainerType,
          typename TimerManagerType,
          typename MediaType,
          typename ValueType,
          enum Common_Math_FFT_AlgorithmType AlgorithmType>
ACE_UINT32
Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T<ACE_SYNCH_USE,
                                                  TimePolicyType,
                                                  ConfigurationType,
                                                  ControlMessageType,
                                                  DataMessageType,
                                                  SessionMessageType,
                                                  SessionDataType,
                                                  SessionDataContainerType,
                                                  TimerManagerType,
                                                  MediaType,
                                                  ValueType,
                                                  AlgorithmType>::intensity_to_argb (double intensity_in)
{
  STREAM_TRACE (ACE_TEXT ("Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_T::intensity_to_argb"));

  if (intensity_in < 0.0) intensity_in = 0.0;
  if (intensity_in > 1.0) intensity_in = 1.0;

  ACE_UINT8 r = 0, g = 0, b = 0;

  if (intensity_in < 0.25)
  {
    // Black -> Deep Blue
    b = (ACE_UINT8)(intensity_in / 0.25 * 255);
  } // end IF
  else if (intensity_in < 0.5)
  {
    // Deep Blue -> Purple/Magenta
    double t = (intensity_in - 0.25) / 0.25;
    r = (ACE_UINT8)(t * 255);
    b = 255;
  } // end ELSE IF
  else if (intensity_in < 0.75)
  {
    // Magenta -> Orange/Red
    double t = (intensity_in - 0.5) / 0.25;
    r = 255;
    b = (ACE_UINT8)((1.0 - t) * 255);
    g = (ACE_UINT8)(t * 128);
  } // end ELSE IF
  else
  {
    // Orange -> Bright Yellow/White
    double t = (intensity_in - 0.75) / 0.25;
    r = 255;
    g = (ACE_UINT8)(128 + t * 127);
    b = (ACE_UINT8)(t * 255);
  } // end ELSE

  return (0xFF << 24) | (r << 16) | (g << 8) | b;
}
