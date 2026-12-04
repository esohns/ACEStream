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

#include "stream_module_llamacpp.h"

#include "stream_module_ml_defines.h"

const char libacestream_default_ml_llamacpp_module_name_string[] =
  ACE_TEXT_ALWAYS_CHAR (MODULE_ML_LLAMA_CPP_DEFAULT_NAME_STRING);

//////////////////////////////////////////

void
acestream_ggml_log_callback (enum ggml_log_level level_in,
                             const char* text_in,
                             void* userData_in)
{
  ACE_UNUSED_ARG (userData_in);

#if defined (_DEBUG)
    if (level_in >= GGML_LOG_LEVEL_NONE)
#else
    if (level_in >= GGML_LOG_LEVEL_ERROR)
#endif // _DEBUG
    {
      enum ACE_Log_Priority log_priority_e = LM_DEBUG;
      switch (level_in)
      {
        case GGML_LOG_LEVEL_NONE:
        case GGML_LOG_LEVEL_DEBUG:
          break;
        case GGML_LOG_LEVEL_INFO:
        case GGML_LOG_LEVEL_CONT:
          log_priority_e = LM_INFO;
          break;
        case GGML_LOG_LEVEL_WARN:
          log_priority_e = LM_WARNING;
          break;
        case GGML_LOG_LEVEL_ERROR:
          log_priority_e = LM_ERROR;
          break;
        default:
          break;
      } // end SWITCH

      ACE_DEBUG ((log_priority_e,
                  ACE_TEXT ("%s"),
                  ACE_TEXT (text_in)));
    } // end IF
}
