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

#ifndef STREAM_VISUALIZATION_COMMON_H
#define STREAM_VISUALIZATION_COMMON_H

#if defined (GTK_SUPPORT)
#include "gtk/gtk.h"
#endif // GTK_SUPPORT

#if defined (PROJECTM_SUPPORT)
#include "projectM-4/projectM.h"
#include "projectM-4/playlist.h"
#endif // PROJECTM_SUPPORT

#include "stream_vis_defines.h"

enum Stream_Visualization_Framework
{
  STREAM_VISUALIZATION_FRAMEWORK_CONSOLE = 0,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  STREAM_VISUALIZATION_FRAMEWORK_DIRECTDRAW,
  STREAM_VISUALIZATION_FRAMEWORK_DIRECTSHOW,
  STREAM_VISUALIZATION_FRAMEWORK_GDI,
  STREAM_VISUALIZATION_FRAMEWORK_MEDIAFOUNDATION,
#else
  STREAM_VISUALIZATION_FRAMEWORK_X11,
  STREAM_VISUALIZATION_FRAMEWORK_WAYLAND,
#endif // ACE_WIN32 || ACE_WIN64
  STREAM_VISUALIZATION_FRAMEWORK_GTK,
  STREAM_VISUALIZATION_FRAMEWORK_OPENCV,
  STREAM_VISUALIZATION_FRAMEWORK_OPENGL,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_FRAMEWORK_MAX,
  STREAM_VISUALIZATION_FRAMEWORK_INVALID
};

enum Stream_Visualization_AudioRenderer
{
  STREAM_VISUALIZATION_AUDIORENDERER_CONSOLE = 0,
  STREAM_VISUALIZATION_AUDIORENDERER_GTK_CAIRO_SPECTRUMANALYZER,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_AUDIORENDERER_MAX,
  STREAM_VISUALIZATION_AUDIORENDERER_INVALID = -1
};

enum Stream_Visualization_VideoRenderer
{
  STREAM_VISUALIZATION_VIDEORENDERER_CONSOLE = 0,
  STREAM_VISUALIZATION_VIDEORENDERER_CURSES,
  STREAM_VISUALIZATION_VIDEORENDERER_GTK_CAIRO,
  STREAM_VISUALIZATION_VIDEORENDERER_GTK_PIXBUF,
  STREAM_VISUALIZATION_VIDEORENDERER_GTK_WINDOW,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  STREAM_VISUALIZATION_VIDEORENDERER_GDI,
  STREAM_VISUALIZATION_VIDEORENDERER_DIRECTDRAW_2D,
  STREAM_VISUALIZATION_VIDEORENDERER_DIRECTDRAW_3D,
  STREAM_VISUALIZATION_VIDEORENDERER_DIRECTDRAW_3D_11,
  STREAM_VISUALIZATION_VIDEORENDERER_DIRECTDRAW_3D_12,
  STREAM_VISUALIZATION_VIDEORENDERER_DIRECTSHOW,
  STREAM_VISUALIZATION_VIDEORENDERER_MEDIAFOUNDATION,
#else
  STREAM_VISUALIZATION_VIDEORENDERER_X11,
  STREAM_VISUALIZATION_VIDEORENDERER_WAYLAND,
#endif // ACE_WIN32 || ACE_WIN64
  STREAM_VISUALIZATION_VIDEORENDERER_OPENGL_GLUT,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_VIDEORENDERER_MAX,
  STREAM_VISUALIZATION_VIDEORENDERER_INVALID = -1
};

enum Stream_Visualization_InstructionType
{
  STREAM_VISUALIZATION_INSTRUCTION_CHANGE_ROTATION,
  STREAM_VISUALIZATION_INSTRUCTION_ROTATE,
  STREAM_VISUALIZATION_INSTRUCTION_SET_COLOR_BG,
  STREAM_VISUALIZATION_INSTRUCTION_SET_COLOR_FG,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_INSTRUCTION_MAX,
  STREAM_VISUALIZATION_INSTRUCTION_INVALID
};

enum Stream_Visualization_SpectrumAnalyzer_2DMode
{
  STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_OSCILLOSCOPE = 0,
  STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTRUM,
  STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_SPECTROGRAM,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_MAX,
  STREAM_VISUALIZATION_SPECTRUMANALYZER_2DMODE_INVALID
};

enum Stream_Visualization_SpectrumAnalyzer_3DMode
{
  STREAM_VISUALIZATION_SPECTRUMANALYZER_3DMODE_DEFAULT = 0,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_SPECTRUMANALYZER_3DMODE_MAX,
  STREAM_VISUALIZATION_SPECTRUMANALYZER_3DMODE_INVALID
};

enum Stream_Visualization_WindowFunctionType
{
  STREAM_VISUALIZATION_WINDOWFUNCTION_NONE = 0,
  STREAM_VISUALIZATION_WINDOWFUNCTION_BLACKMAN,
  STREAM_VISUALIZATION_WINDOWFUNCTION_HAMMING,
  STREAM_VISUALIZATION_WINDOWFUNCTION_HANN,
  ////////////////////////////////////////
  STREAM_VISUALIZATION_WINDOWFUNCTION_MAX,
  STREAM_VISUALIZATION_WINDOWFUNCTION_INVALID
};

#if defined (PROJECTM_SUPPORT)
struct Stream_Visualization_ProjectM_Configuration
{
  Stream_Visualization_ProjectM_Configuration ()
   : handle (NULL)
   , playlist (NULL)
   , presetIsLocked (false)
  {}

  projectm_handle          handle;
  projectm_playlist_handle playlist;
  bool                     presetIsLocked;
};
#endif // PROJECTM_SUPPORT

struct Stream_Visualization_SpectrumAnalyzer_Configuration
{
  Stream_Visualization_SpectrumAnalyzer_Configuration ()
   : mode (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_2DMODE)
   , numberOfBins (STREAM_VIS_SPECTRUMANALYZER_DEFAULT_NUMBER_OF_BINS)
   , windowFunction (STREAM_VISUALIZATION_WINDOWFUNCTION_NONE)
  {}

  enum Stream_Visualization_SpectrumAnalyzer_2DMode mode;
  unsigned int                                      numberOfBins;
  enum Stream_Visualization_WindowFunctionType      windowFunction;
};

#if defined (GTK_SUPPORT)
struct Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_Configuration
 : Stream_Visualization_SpectrumAnalyzer_Configuration
{
  Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_Configuration ()
   : Stream_Visualization_SpectrumAnalyzer_Configuration ()
   , window (NULL)
  {}

#if GTK_CHECK_VERSION (4,0,0)
  GdkSurface* window;
#else
  GdkWindow*  window;
#endif // GTK_CHECK_VERSION (4,0,0)
};
#endif // GTK_SUPPORT

#endif
