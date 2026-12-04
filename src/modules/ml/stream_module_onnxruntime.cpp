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

#include "stream_module_onnxruntime.h"

#include "stream_module_ml_defines.h"

const char libacestream_default_ml_onnxruntime_module_name_string[] =
  ACE_TEXT_ALWAYS_CHAR (MODULE_ML_ONNXRUNTIME_DEFAULT_NAME_STRING);

//////////////////////////////////////////

void ORT_API_CALL
acestream_onnx_module_logging_cb (void* param_in,
                                  OrtLoggingLevel level_in,
                                  const char* category_in,
                                  const char* logId_in,
                                  const char* codeLocation_in,
                                  const char* message_in)
{
  ACE_UNUSED_ARG (param_in);

  enum ACE_Log_Priority log_priority_e = LM_DEBUG;
  switch (level_in)
  {
    case ORT_LOGGING_LEVEL_VERBOSE:
      break;
    case ORT_LOGGING_LEVEL_INFO:
      log_priority_e = LM_INFO;
      break;
    case ORT_LOGGING_LEVEL_WARNING:
      log_priority_e = LM_WARNING;
      break;
    case ORT_LOGGING_LEVEL_ERROR:
      log_priority_e = LM_ERROR;
      break;
    case ORT_LOGGING_LEVEL_FATAL:
      log_priority_e = LM_CRITICAL;
      break;
    default:
      break;
  } // end SWITCH

  ACE_DEBUG ((log_priority_e,
              ACE_TEXT ("%s [%s] @ %s: %s\n"),
              ACE_TEXT (category_in),
              ACE_TEXT (logId_in),
              ACE_TEXT (codeLocation_in),
              ACE_TEXT (message_in)));
}
