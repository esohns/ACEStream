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

#include "test_i_stream.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#define ALSA_PCM_NEW_HW_PARAMS_API
extern "C"
{
#include "alsa/asoundlib.h"
}
#endif // ACE_WIN32 || ACE_WIN64

#include "ace/Log_Msg.h"

#include "common_file_tools.h"
#include "common_string_tools.h"

#include "stream_macros.h"

#include "stream_dec_defines.h"

#include "stream_file_defines.h"

#include "stream_vis_defines.h"

Test_I_Stream::Test_I_Stream ()
 : inherited ()
 , FileSource_ (this,
                ACE_TEXT_ALWAYS_CHAR (STREAM_FILE_SOURCE_DEFAULT_NAME_STRING))
#if defined (MPG123_SUPPORT)
 , Mp3Source_ (this,
               ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_MPEG_1LAYER3_DEFAULT_NAME_STRING))
#endif // MPG123_SUPPORT
#if defined (FFMPEG_SUPPORT)
 , FfmpegDecoder_ (this,
                   ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_AUDIO_DECODER_DEFAULT_NAME_STRING))
#endif // FFMPEG_SUPPORT
#if defined (FAAD_SUPPORT)
 , FaadDecoder_ (this,
                 ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_FAAD_DEFAULT_NAME_STRING))
#endif // FAAD_SUPPORT
 , statisticReport_ (this,
                     ACE_TEXT_ALWAYS_CHAR (MODULE_STAT_REPORT_DEFAULT_NAME_STRING))
 , distributor_ (this,
                 ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_DISTRIBUTOR_DEFAULT_NAME_STRING))
 , delay_ (this,
           ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_DELAY_DEFAULT_NAME_STRING))
 , consoleVUMeter_ (this,
                    ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_CONSOLE_AUDIO_DEFAULT_NAME_STRING))
 , consoleVUMeter_2_ (this,
                      ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_CONSOLE_AUDIO_DEFAULT_NAME_STRING))
#if defined (GTK_SUPPORT)
 , spectrumAnalyzer_ (this,
                      ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_SPECTRUM_ANALYZER_DEFAULT_NAME_STRING))
#endif // GTK_SUPPORT
#if defined (SOX_SUPPORT)
 , SoXResampler_ (this,
                  ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_ENCODER_SOX_RESAMPLER_DEFAULT_NAME_STRING))
 #endif // SOX_SUPPORT
#if defined (ACE_WIN32) || defined (ACE_WIN64)
 , waveOutPlayer_ (this,
                   ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_WAVEOUT_RENDER_DEFAULT_NAME_STRING))
 , WASAPIPlayer_ (this,
                  ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_WASAPI_RENDER_DEFAULT_NAME_STRING))
 , xaudio2Player_ (this,
                   ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_XAUDIO2_RENDER_DEFAULT_NAME_STRING))
#else
 , ALSAPlayer_ (this,
                ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_TARGET_ALSA_DEFAULT_NAME_STRING))
#if defined (LIBPIPEWIRE_SUPPORT)
 , PipewirePlayer_ (this,
                    ACE_TEXT_ALWAYS_CHAR (STREAM_DEV_TARGET_PIPEWIRE_DEFAULT_NAME_STRING))
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64
//, WAVEncoder_ (this,
//               ACE_TEXT_ALWAYS_CHAR ("WAVEncoder"))
//, FileSink_ (this,
//             ACE_TEXT_ALWAYS_CHAR ("FileSink"))
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::Test_I_Stream"));

}

bool
Test_I_Stream::load (Stream_ILayout* layout_in,
                     bool& delete_out)
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::load"));

  // initialize return value(s)
  delete_out = false;

  // sanity check(s)
  ACE_ASSERT (inherited::configuration_);
  inherited::CONFIGURATION_T::ITERATOR_T iterator =
    inherited::configuration_->find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator != inherited::configuration_->end ());
  ACE_ASSERT (!(*iterator).second.second->fileIdentifier.identifier.empty ());

  typename inherited::MODULE_T* branch_p = NULL; // NULL: 'main' branch
  unsigned int index_i = 0;
  Stream_Branches_t branches_a;

  std::string extension_string =
    Common_String_Tools::tolower (Common_File_Tools::fileExtension ((*iterator).second.second->fileIdentifier.identifier,
                                                                    false));
  bool is_mp3_file_b =
    !ACE_OS::strcmp (extension_string.c_str (),
                     ACE_TEXT_ALWAYS_CHAR ("mp3"));
  if (is_mp3_file_b)
    layout_in->append (&Mp3Source_, NULL, 0);
  else
  {
    layout_in->append (&FileSource_, NULL, 0);
#if defined (FFMPEG_SUPPORT)
    layout_in->append (&FfmpegDecoder_, NULL, 0);
#endif // FFMPEG_SUPPORT
  } // end ELSE
  layout_in->append (&statisticReport_, NULL, 0);

  switch (inherited::configuration_->configuration_->renderer)
  {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    case STREAM_DEVICE_RENDERER_WAVEOUT:
    {
      layout_in->append (&waveOutPlayer_, NULL, 0);
      break;
    }
    case STREAM_DEVICE_RENDERER_WASAPI:
    {
#if defined (SOX_SUPPORT)
      layout_in->append (&SoXResampler_, NULL, 0);
#endif // SOX_SUPPORT

      if (inherited::configuration_->configuration_->analyzerMode != STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_INVALID)
      {
        //layout_in->append (&delay_, NULL, 0);

        layout_in->append (&distributor_, NULL, 0);
        branch_p = &distributor_;
        branches_a.push_back (ACE_TEXT_ALWAYS_CHAR (STREAM_SUBSTREAM_PLAYBACK_NAME));
        branches_a.push_back (ACE_TEXT_ALWAYS_CHAR (STREAM_SUBSTREAM_DISPLAY_NAME));
        Stream_IDistributorModule* idistributor_p =
          dynamic_cast<Stream_IDistributorModule*> (distributor_.writer ());
        ACE_ASSERT (idistributor_p);
        idistributor_p->initialize (branches_a);

        layout_in->append (&WASAPIPlayer_, branch_p, index_i);
        ++index_i;
        layout_in->append (&delay_, branch_p, index_i);

        switch (inherited::configuration_->configuration_->visualizationRenderer)
        {
          case STREAM_VISUALIZATION_AUDIORENDERER_CONSOLE:
          {
            switch (inherited::configuration_->configuration_->analyzerMode)
            {
              case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_OSCILLOSCOPE:
              {
                layout_in->append (&consoleVUMeter_, branch_p, index_i);
                break;
              }
              case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTRUM:
              {
                layout_in->append (&consoleVUMeter_2_, branch_p, index_i);
                break;
              }
              default:
              {
                ACE_DEBUG ((LM_ERROR,
                            ACE_TEXT ("%s: invalid/unknown analyzer mode (was: %d), aborting\n"),
                            ACE_TEXT (stream_name_string_),
                            inherited::configuration_->configuration_->analyzerMode));
                return false;
              }
            } // end SWITCH
            break;
          }
#if defined (GTK_SUPPORT)
          case STREAM_VISUALIZATION_AUDIORENDERER_GTK_CAIRO_SPECTRUMANALYZER:
          {
            layout_in->append (&spectrumAnalyzer_, branch_p, index_i);
            break;
          }
#endif // GTK_SUPPORT
          default:
          {
            ACE_DEBUG ((LM_ERROR,
                       ACE_TEXT ("%s: invalid/unknown visualization framework (was: %d), aborting\n"),
                       ACE_TEXT (stream_name_string_),
                       inherited::configuration_->configuration_->visualizationRenderer));
            return false;
          }
        } // end SWITCH
      } // end IF
      else
        layout_in->append (&WASAPIPlayer_, NULL, 0);

      break;
    }
    case STREAM_DEVICE_RENDERER_XAUDIO2:
    {
      layout_in->append (&xaudio2Player_, NULL, 0);
      break;
    }
#else
    case STREAM_DEVICE_RENDERER_ALSA:
    {
#if defined (SOX_SUPPORT)
      layout_in->append (&SoXResampler_, NULL, 0);
#endif // SOX_SUPPORT

      if (inherited::configuration_->configuration_->visualizationRenderer != STREAM_VISUALIZATION_AUDIORENDERER_INVALID)
      {
        //layout_in->append (&delay_, NULL, 0);

        layout_in->append (&distributor_, NULL, 0);
        branch_p = &distributor_;
        branches_a.push_back (ACE_TEXT_ALWAYS_CHAR (STREAM_SUBSTREAM_PLAYBACK_NAME));
        branches_a.push_back (ACE_TEXT_ALWAYS_CHAR (STREAM_SUBSTREAM_DISPLAY_NAME));
        Stream_IDistributorModule* idistributor_p =
          dynamic_cast<Stream_IDistributorModule*> (distributor_.writer ());
        ACE_ASSERT (idistributor_p);
        idistributor_p->initialize (branches_a);

        layout_in->append (&ALSAPlayer_, branch_p, index_i);
        ++index_i;
        layout_in->append (&delay_, branch_p, index_i);

        switch (inherited::configuration_->configuration_->visualizationRenderer)
        {
          case STREAM_VISUALIZATION_AUDIORENDERER_CONSOLE:
          {
            switch (inherited::configuration_->configuration_->analyzerMode)
            {
              case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_OSCILLOSCOPE:
              {
                layout_in->append (&consoleVUMeter_, branch_p, index_i);
                break;
              }
              case STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTRUM:
              {
                layout_in->append (&consoleVUMeter_2_, branch_p, index_i);
                break;
              }
              default:
              {
                ACE_DEBUG ((LM_ERROR,
                           ACE_TEXT ("%s: invalid/unknown console VU meter mode (was: %d), aborting\n"),
                           ACE_TEXT (stream_name_string_),
                           inherited::configuration_->configuration_->analyzerMode));
                return false;
              }
            } // end SWITCH

            break;
          }
#if defined (GTK_SUPPORT)
          case STREAM_VISUALIZATION_AUDIORENDERER_GTK_CAIRO_SPECTRUMANALYZER:
          {
            layout_in->append (&spectrumAnalyzer_, branch_p, index_i);
            break;
          }
#endif // GTK_SUPPORT
          default:
          {
            ACE_DEBUG ((LM_ERROR,
                       ACE_TEXT ("%s: invalid/unknown visualization framework (was: %d), aborting\n"),
                       ACE_TEXT (stream_name_string_),
                       inherited::configuration_->configuration_->visualizationRenderer));
            return false;
          }
        } // end SWITCH
      } // end IF
      else
        layout_in->append (&ALSAPlayer_, NULL, 0);
      break;
    }
    case STREAM_DEVICE_RENDERER_PIPEWIRE:
    {
#if defined (LIBPIPEWIRE_SUPPORT)
      layout_in->append (&PipewirePlayer_, NULL, 0);
#endif // LIBPIPEWIRE_SUPPORT
      break;
    }
#endif // ACE_WIN32 || ACE_WIN64
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: invalid/unknown renderer type (was: %d), aborting\n"),
                  ACE_TEXT (stream_name_string_),
                  inherited::configuration_->configuration_->renderer));
      return false;
    }
  } // end SWITCH

  // layout_in->append (&WAVEncoder_, NULL, 0);
  // layout_in->append (&FileSink_, NULL, 0);

  return true;
}

bool
Test_I_Stream::initialize (const Test_I_StreamConfiguration_t& configuration_in)
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::initialize"));

  // sanity check(s)
  ACE_ASSERT (!this->isRunning ());

  bool setup_pipeline = configuration_in.configuration_->setupPipeline;
  bool reset_setup_pipeline = false;
  struct Test_I_MP3Player_SessionData* session_data_p = NULL;
  typename inherited::CONFIGURATION_T::ITERATOR_T iterator =
    const_cast<Test_I_StreamConfiguration_t&> (configuration_in).find (ACE_TEXT_ALWAYS_CHAR (""));
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _AMMediaType media_type_s;
#else
  struct Stream_MediaFramework_ALSA_MediaType media_type_s;
#endif // ACE_WIN32 || ACE_WIN64
  Test_I_SessionManager_t* session_manager_p =
    Test_I_SessionManager_t::SINGLETON_T::instance ();

  // sanity check(s)
  ACE_ASSERT (iterator != configuration_in.end ());
  ACE_ASSERT (session_manager_p);
  if (unlikely ((*iterator).second.second->fileIdentifier.identifier.empty ()))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: invalid/empty file identifier, aborting\n"),
                ACE_TEXT (stream_name_string_)));
    return false;
  } // end IF
  (*iterator).second.second->resize = this;

  // allocate a new session state, reset stream
  const_cast<Test_I_StreamConfiguration_t&> (configuration_in).configuration_->setupPipeline =
    false;
  reset_setup_pipeline = true;
  if (unlikely (!inherited::initialize (configuration_in)))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_Base_T::initialize(), aborting\n"),
                ACE_TEXT (stream_name_string_)));
    goto failed;
  } // end IF
  const_cast<Test_I_StreamConfiguration_t&> (configuration_in).configuration_->setupPipeline =
    setup_pipeline;
  reset_setup_pipeline = false;

  session_data_p =
    &const_cast<struct Test_I_MP3Player_SessionData&> (session_manager_p->getR (inherited::id_));
  // *TODO*: remove type inferences
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
//  Stream_MediaFramework_DirectShow_Tools::copy ((*iterator).second.second->outputFormat,
//                                                media_type_s);
//  session_data_p->formats.push_back (media_type_s);
#else
//  media_type_s = (*iterator).second.second->outputFormat;
#endif // ACE_WIN32 || ACE_WIN64
  session_data_p->targetFileName =
    configuration_in.configuration_->fileIdentifier.identifier;

  // ---------------------------------------------------------------------------
  // *TODO*: remove type inferences

  if (configuration_in.configuration_->setupPipeline)
    if (unlikely (!inherited::setup ()))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to set up pipeline, aborting\n"),
                  ACE_TEXT (stream_name_string_)));
      goto failed;
    } // end IF

  // -------------------------------------------------------------

  inherited::isInitialized_ = true;

  return true;

failed:
  if (reset_setup_pipeline)
    const_cast<Test_I_StreamConfiguration_t&> (configuration_in).configuration_->setupPipeline = setup_pipeline;
  if (!inherited::reset ())
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Stream_Base_T::reset(): \"%m\", continuing\n"),
                ACE_TEXT (stream_name_string_)));

  return false;
}

bool
Test_I_Stream::collect (struct Stream_Statistic& data_out)
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::collect"));

  Test_I_SessionManager_t* session_manager_p =
    Test_I_SessionManager_t::SINGLETON_T::instance ();

  // sanity check(s)
  ACE_ASSERT (session_manager_p);

  int result = -1;
  struct Test_I_MP3Player_SessionData& session_data_r =
    const_cast<struct Test_I_MP3Player_SessionData&> (session_manager_p->getR (inherited::id_));

  //Test_I_Statistic_WriterTask_t* statistic_impl =
  //  dynamic_cast<Test_I_Statistic_WriterTask_t*> (statisticReport_.writer ());
  //if (!statistic_impl)
  //{
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: dynamic_cast<Test_I_Statistic_WriterTask_t> failed, aborting\n"),
  //              ACE_TEXT (stream_name_string_)));
  //  return false;
  //} // end IF

  // synch access
  if (session_data_r.lock)
  {
    result = session_data_r.lock->acquire ();
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_SYNCH_MUTEX::acquire(): \"%m\", aborting\n"),
                  ACE_TEXT (stream_name_string_)));
      return false;
    } // end IF
  } // end IF

  session_data_r.statistic.timeStamp = COMMON_TIME_NOW;

  // delegate to the statistics module...
  bool result_2 = false;
  try {
    //result_2 = statistic_impl->collect (data_out);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: caught exception in Common_IStatistic_T::collect(), continuing\n"),
                ACE_TEXT (stream_name_string_)));
  }
  if (!result_2)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("%s: failed to Common_IStatistic_T::collect(), aborting\n"),
                ACE_TEXT (stream_name_string_)));
  else
    session_data_r.statistic = data_out;

  if (session_data_r.lock)
  {
    result = session_data_r.lock->release ();
    if (result == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("%s: failed to ACE_SYNCH_MUTEX::release(): \"%m\", continuing\n"),
                  ACE_TEXT (stream_name_string_)));
  } // end IF

  return result_2;
}

void
Test_I_Stream::report () const
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::report"));

//   Test_I_Stream_Statistic_WriterTask_t* runtimeStatistic_impl = NULL;
//   runtimeStatistic_impl = dynamic_cast<Test_I_Stream_Statistic_WriterTask_t*> (//runtimeStatistic_.writer ());
//   if (!runtimeStatistic_impl)
//   {
//     ACE_DEBUG ((LM_ERROR,
//                 ACE_TEXT ("dynamic_cast<Test_I_Stream_Statistic_WriterTask_t*> failed, returning\n")));
//
//     return;
//   } // end IF
//
//   // delegate to this module...
//   return (runtimeStatistic_impl->report ());

  ACE_ASSERT (false);
  ACE_NOTSUP;

  ACE_NOTREACHED (return;)
}

void
Test_I_Stream::resize (const Common_Image_Resolution_t& resolution_in)
{
  STREAM_TRACE (ACE_TEXT ("Test_I_Stream::resize"));

  ACE_UNUSED_ARG (resolution_in);

  inherited::notify (STREAM_SESSION_MESSAGE_RESIZE,
                     false, // recurse upstream ?
                     true); // expedite ?
}
