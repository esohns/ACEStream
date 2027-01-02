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

#ifndef STREAM_DEC_DEFINES_H
#define STREAM_DEC_DEFINES_H

#define STREAM_DEC_DECODER_AVI_DEFAULT_NAME_STRING                   "AVI_Decoder"

#define STREAM_DEC_DECODER_DEEPSPEECH_DEFAULT_NAME_STRING            "DeepSpeech"

#define STREAM_DEC_DECODER_FAAD_DEFAULT_NAME_STRING                  "FAAD"

#define STREAM_DEC_DECODER_ESPEAK_NG_DEFAULT_NAME_STRING             "ESpeakNG"
#define STREAM_DEC_DECODER_FESTIVAL_DEFAULT_NAME_STRING              "Festival"
#define STREAM_DEC_DECODER_FLITE_DEFAULT_NAME_STRING                 "Flite"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#define STREAM_DEC_DECODER_SAPI_STT_DEFAULT_NAME_STRING              "SAPI_STT"
#define STREAM_DEC_DECODER_SAPI_TTS_DEFAULT_NAME_STRING              "SAPI_TTS"
#endif // ACE_WIN32 || ACE_WIN64

#define STREAM_DEC_DECODER_IMAGEMAGICK_DEFAULT_NAME_STRING           "ImageMagick_ImageDecoder"

#define STREAM_DEC_DECODER_LIBAV_AUDIO_DECODER_DEFAULT_NAME_STRING   "LibAV_Audio_Decoder"
#define STREAM_DEC_DECODER_LIBAV_CONVERTER_DEFAULT_NAME_STRING       "LibAV_Converter"
#define STREAM_DEC_DECODER_LIBAV_DECODER_DEFAULT_NAME_STRING         "LibAV_Decoder"
#define STREAM_DEC_DECODER_LIBAV_DEMUXER_DEFAULT_NAME_STRING         "LibAV_Demuxer"
#define STREAM_DEC_DECODER_LIBAV_FILTER_DEFAULT_NAME_STRING          "LibAV_Filter"
#define STREAM_DEC_DECODER_LIBAV_HW_DECODER_DEFAULT_NAME_STRING      "LibAV_HW_Decoder"
#define STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING         "LibAV_Encoder"
#define STREAM_DEC_DECODER_LIBAV_IMG_DECODER_DEFAULT_NAME_STRING     "LibAV_ImageDecoder"
#define STREAM_DEC_DECODER_LIBAV_SOURCE_DEFAULT_NAME_STRING          "LibAV_Source"
#define STREAM_DEC_DECODER_LIBAV_MPEG_TS_DEMUXER_DEFAULT_NAME_STRING "LibAV_MPEG_TS_Demuxer"

#define STREAM_DEC_DECODER_MPEG_4_DEFAULT_NAME_STRING                "MPEG_4_Decoder"
#define STREAM_DEC_DECODER_MPEG_TS_DEFAULT_NAME_STRING               "MPEG_TS_Decoder"
#define STREAM_DEC_DECODER_MPEG_1LAYER3_DEFAULT_NAME_STRING          "MP3_Decoder"
#define STREAM_DEC_DECODER_M3U_DEFAULT_NAME_STRING                   "M3U_Decoder"

#define STREAM_DEC_DECODER_OPENCV_QR_DECODER_DEFAULT_NAME_STRING     "OpenCV_QRDecoder"
#define STREAM_DEC_DECODER_TESSERACT_DECODER_DEFAULT_NAME_STRING     "Tesseract_Decoder"

#define STREAM_DEC_DECODER_OPUS_DEFAULT_NAME_STRING                  "Opus_Decoder"
#define STREAM_DEC_DECODER_THEORA_VORBIS_DEFAULT_NAME_STRING         "TheoraVorbis_Decoder"
#define STREAM_DEC_DECODER_VORBIS_DEFAULT_NAME_STRING                "Vorbis_Decoder"
#define STREAM_DEC_DECODER_WEBM_DEMUXER_DEFAULT_NAME_STRING          "WebM_Demuxer"

#define STREAM_DEC_DECODER_RGB_HFLIP_DEFAULT_NAME_STRING             "RGB_HFlip"
#define STREAM_DEC_DECODER_ZIP_DEFAULT_NAME_STRING                   "ZIP_Decoder"

#define STREAM_DEC_ENCODER_AVI_DEFAULT_NAME_STRING                   "AVI_Encoder"

#define STREAM_DEC_ENCODER_SOX_EFFECT_DEFAULT_NAME_STRING            "SoX_Effect"
#define STREAM_DEC_ENCODER_SOX_RESAMPLER_DEFAULT_NAME_STRING         "SoX_Resampler"

#define STREAM_DEC_ENCODER_NOISE_SOURCE_DEFAULT_NAME_STRING          "Noise_Source"

#define STREAM_DEC_ENCODER_WAV_DEFAULT_NAME_STRING                   "WAV_Encoder"

//////////////////////////////////////////

#define STREAM_DEC_DECODER_TRANSCRIBECPP_DEFAULT_NAME_STRING         "TranscribeCpp"
#define STREAM_DEC_DECODER_TRANSCRIBECPP_SAMPLE_RATE_HZ              16000

#if defined (WHISPERCPP_SUPPORT)
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_FLASH_ATTENTION        false
//#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_SAMPLING_STRATEGY   WHISPER_SAMPLING_BEAM_SEARCH
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_SAMPLING_STRATEGY      WHISPER_SAMPLING_GREEDY
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_NAME_STRING            "WhisperCpp"
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_USE_BUFFER             true
#define STREAM_DEC_DECODER_WHISPERCPP_MINIMUM_BUFFER_LENGTH_MS       100 // *NOTE*: WhisperCpp input needs to be >100ms
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_BUFFER_LENGTH_MS       1000
// *NOTE*: these values should reduce repetitions
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_NO_CONTEXT             false
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_MAX_TOKEN_CONTEXT      64
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_AUDIO_CONTEXT          0 // default
// *NOTE*: "...as T approaches 0, the probability of choosing the token with
//         the highest log-prob tends towards 100%..."
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TEMPERATURE_F          0.1f // *NOTE*: 1.0f: "no" temperature
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_LENGTH_PENALTY_F       0.6f
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TEMPERATURE_INCREMENT_F 0.0f
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_ENTROPY_THRESHOLD_F    2.8f
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_GREEDY_BEST_OF         1
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_BEAM_SIZE              5
#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_SUPPORT_VAD            false

#define STREAM_DEC_DECODER_WHISPERCPP_DEFAULT_TOKEN_P_THRESHOLD_F    0.5f
#endif // WHISPERCPP_SUPPORT

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_CONVERT_PCM_L              L"WAV Converter"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_CONVERT_RGB_L              L"Color Space Converter"
//#define STREAM_DEV_CAM_DIRECTSHOW_FILTER_NAME_CONVERT_YUV_L     L"AVI Decoder"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_CONVERT_YUV_L              L"Color Converter DSP DMO"
// *NOTE*: the 'AVI decompressor' (CLSID_AVIDec) supports conversions of YUV
//         to RGB formats via the MSYUV Color Space Converter Codec
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_DECOMPRESS_AVI_L           L"AVI Decompressor"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_DECOMPRESS_H264_L          L"H264 Decompressor"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_DECOMPRESS_MJPG_L          L"MJPG Decompressor"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_RESIZER_VIDEO_L            L"Video Resizer DSP DMO"
#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_SPLIT_AVI_L                L"AVI Splitter"

#define STREAM_DEC_DIRECTSHOW_FILTER_NAME_EFFECT_AUDIO_L             L"Audio Effect"
#endif // ACE_WIN32 || ACE_WIN64

// zlib
#define STREAM_DEC_DEFAULT_ZLIB_WINDOWBITS                           15 // 0,(-)[8-15], see zlib.h
#define STREAM_DEC_ZLIB_WINDOWBITS_GZIP_OFFSET                       16

// noise
#define STREAM_DEC_NOISE_BUFFER_LATENCY_MS                           10 // ms

// "crunch" messages (for easier decoding/parsing/processing) ?
// *NOTE*: this comes at the cost of alloc/free, memcopy and locking per
//         (fragmented) message, i.e. should probably be avoided ...
//         OTOH, setting up the buffer correctly allows using the
//         yy_scan_buffer() (instead of yy_scan_bytes()) method, avoiding a copy
//         of the data at that stage --> adding the easier/more robust parsing,
//         this MAY be a viable tradeoff...
// *NOTE*: the current implementation uses both approaches in different phases:
//         - yy_scan_bytes (extra copy) for bisecting the frames
//         - yy_scan_buffer (crunching) during parsing/analysis
// *TODO*: write a (robust) flex-scanner/bison parser that can handle
//         switching of buffers/"backing-up" reliably and stress-test the
//         application to see which option proves to be more efficient...
#define STREAM_DEC_DEFAULT_CRUNCH_MESSAGES                           true

// ---------------------------------------

// AVI
#define STREAM_DEC_AVI_JUNK_CHUNK_ALIGN                              2048 // bytes
#define STREAM_DEC_AVI_INDEX_ALLOCATION_SIZE                         1048576 // 1 MB

// DeepSpeech STT
// *NOTE*: feed this much sample data between DS_IntermediateDecode calls
#define STREAM_DEC_DEEPSPEECH_DECODE_BUFFER_LENGTH_MS                500 // ms
// *NOTE*: make a new stream after this many decoded words
#define STREAM_DEC_DEEPSPEECH_RESTREAM_WORD_LIMIT                    7 // #words
// *NOTE*: higher values lead to better inference at the cost of computation
#define STREAM_DEC_DEEPSPEECH_DEFAULT_BEAM_WIDTH                     512

// espeak-ng TTS
#define STREAM_DEC_ESPEAK_NG_DECODE_BUFFER_LENGTH_MS                 500 // ms
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#define STREAM_DEC_ESPEAK_NG_DECODE_DEFAULT_VOICES_DIRECTORY         "/usr/share/espeak-ng-data"
#endif // ACE_WIN32 || ACE_WIN64

// festival TTS
#define STREAM_DEC_FESTIVAL_DECODE_ENV_FESTLIBDIR                    "FESTLIBDIR"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
#define STREAM_DEC_FESTIVAL_DECODE_DEFAULT_FESTLIBDIR                "/usr/share/festival"
#endif // ACE_WIN32 || ACE_WIN64

// flite TTS
#define STREAM_DEC_FLITE_VOICE_FILENAME_EXTENSION_STRING             ".flitevox"

// MPEG
#define STREAM_DEC_MPEG_TS_PACKET_ID_PAT                             0
#define STREAM_DEC_MPEG_TS_PACKET_ID_NULL                            0x1FFF
#define STREAM_DEC_MPEG_TS_TABLE_ID_PAT                              0
#define STREAM_DEC_MPEG_TS_TABLE_ID_PMT                              2
#define STREAM_DEC_MPEG_TS_PACKET_SIZE                               188 // bytes
#define STREAM_DEC_MPEG_TS_SYNCHRONIZATION_BYTE                      0x47
#define STREAM_DEC_MPEG_TS_STREAM_TYPE_PADDING                       0xBE
#define STREAM_DEC_MPEG_TS_STREAM_TYPE_PRIVATE_2_NAVIGATION_DATA     0xBF

// h264
#define STREAM_DEC_H264_NAL_START_CODE_SIZE                          3 // bytes

// ---------------------------------------

// faad
#define STREAM_DEC_DEFAULT_FAAD_BUFFER_DURATION_F                    0.25f // second(s)

#if defined (FFMPEG_SUPPORT)
// libav/ffmpeg
#define STREAM_DEC_DEFAULT_LIBAV_OUTPUT_SAMPLE_FORMAT                AV_SAMPLE_FMT_S16
#define STREAM_DEC_DEFAULT_LIBAV_OUTPUT_PIXEL_FORMAT                 AV_PIX_FMT_RGB24
#endif // FFMPEG_SUPPORT
#define STREAM_DEC_DEFAULT_LIBAV_IO_BUFFER_SIZE                      32768 // bytes

// OpenCV
#define STREAM_DEC_DEFAULT_OPENCV_WINDOW_NAME                        "ACEStream OpenCV display"

// ---------------------------------------

// SoX
#define STREAM_DEC_SOX_BUFFER_SIZE                                   32768 // bytes (default: 8192)
#define STREAM_DEC_SOX_FORMAT_RAW_STRING                             "raw"
#define STREAM_DEC_SOX_FORMAT_WAV_STRING                             "waveaudio"
#define STREAM_DEC_SOX_SAMPLE_BUFFERS                                8192

// WebM
#define STREAM_DEC_WEBM_MAX_BUFFER_SIZE                              5*1024*1024 // 5 Mb

#endif
