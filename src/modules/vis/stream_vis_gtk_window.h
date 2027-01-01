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

#ifndef STREAM_VIS_GTK_WINDOW_H
#define STREAM_VIS_GTK_WINDOW_H

#include "gtk/gtk.h"

#include "ace/Global_Macros.h"
#include "ace/Synch_Traits.h"
#include "ace/Thread_Mutex.h"

#include "common_inotify.h"

#include "stream_task_base_synch.h"

#include "stream_lib_mediatype_converter.h"

#include "stream_vis_base.h"

//////////////////////////////////////////

extern const char libacestream_default_vis_gtk_window_module_name_string[];

//////////////////////////////////////////

struct acestream_gtk_window_cbdata
{
  Stream_Visualization_Base* ibase;   // window control
  Common_INotify*            inotify; // "window closed" notification
  GtkWidget*                 widget;  // main
};

void acestream_gtk_window_size_allocate_cb (GtkWidget*, GdkRectangle*, gpointer);
#if GTK_CHECK_VERSION (3,0,0)
gboolean acestream_gtk_window_draw_cb (GtkWidget*, cairo_t*, gpointer);
#else
gboolean acestream_gtk_window_expose_event_cb (GtkWidget*, GdkEvent*, gpointer);
#endif // GTK_CHECK_VERSION (3,0,0)
gboolean acestream_gtk_window_key_press_event_cb (GtkWidget*, GdkEventKey*, gpointer);
void acestream_gtk_window_destroy_cb (GtkWidget*, gpointer);
gboolean acestream_gtk_window_delete_event_cb (GtkWidget*, GdkEvent*, gpointer);

//////////////////////////////////////////

template <ACE_SYNCH_DECL,
          typename TimePolicyType,
          ////////////////////////////////
          typename ConfigurationType,
          ////////////////////////////////
          typename ControlMessageType,
          typename DataMessageType,
          typename SessionMessageType,
          ////////////////////////////////
          typename MediaType>
class Stream_Module_Vis_GTK_Window_T
 : public Stream_TaskBaseSynch_T<ACE_SYNCH_USE,
                                 TimePolicyType,
                                 ConfigurationType,
                                 ControlMessageType,
                                 DataMessageType,
                                 SessionMessageType,
                                 enum Stream_ControlType,
                                 enum Stream_SessionMessageType,
                                 struct Stream_UserData>
 , public Stream_Visualization_Base
 , public Stream_MediaFramework_MediaTypeConverter_T<MediaType>
 , public Common_INotify
{
  typedef Stream_TaskBaseSynch_T<ACE_SYNCH_USE,
                                 TimePolicyType,
                                 ConfigurationType,
                                 ControlMessageType,
                                 DataMessageType,
                                 SessionMessageType,
                                 enum Stream_ControlType,
                                 enum Stream_SessionMessageType,
                                 struct Stream_UserData> inherited;
  typedef Stream_Visualization_Base inherited2;
  typedef Stream_MediaFramework_MediaTypeConverter_T<MediaType> inherited3;

 public:
  // *TODO*: on MSVC 2015u3 the accurate declaration does not compile
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  typedef typename inherited::ISTREAM_T ISTREAM_T;
  Stream_Module_Vis_GTK_Window_T (ISTREAM_T*);                     // stream handle
#else
  Stream_Module_Vis_GTK_Window_T (typename inherited::ISTREAM_T*); // stream handle
#endif // ACE_WIN32 || ACE_WIN64
  virtual ~Stream_Module_Vis_GTK_Window_T ();

  virtual bool initialize (const ConfigurationType&,
                           Stream_IAllocator* = NULL);

  // implement (part of) Stream_ITaskBase_T
  virtual void handleDataMessage (DataMessageType*&, // data message handle
                                  bool&);            // return value: pass message downstream ?
  virtual void handleSessionMessage (SessionMessageType*&, // session message handle
                                     bool&);               // return value: pass message downstream ?

  // implement Common_UI_IFullscreen
  virtual void toggle ();

 protected:
  GtkWindow*        window_;
#if GTK_CHECK_VERSION (3,22,0)
  // GdkWindow*       window_2_;
#endif // GTK_CHECK_VERSION (3,22,0)
#if GTK_CHECK_VERSION (3,22,0)
  // cairo_region_t*  cairo_region_;
#endif // GTK_CHECK_VERSION (4,0,0)

  // *WARNING*: this calls into gtk --> enclose in gdk_threads_enter/leave
  bool initialize_GTK (const Common_Image_Resolution_t&); // window size

  virtual int svc (void);

 protected:
  // implement Common_INotify
  using inherited::notify;
  inline virtual void notify () { inherited::notify (STREAM_SESSION_MESSAGE_ABORT, true); }

  // override (part of) Stream_Visualization_IResize
  virtual void resize (const Common_Image_Resolution_t&);

 private:
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_Vis_GTK_Window_T ())
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_Vis_GTK_Window_T (const Stream_Module_Vis_GTK_Window_T&))
  ACE_UNIMPLEMENTED_FUNC (Stream_Module_Vis_GTK_Window_T& operator= (const Stream_Module_Vis_GTK_Window_T&))

  struct acestream_gtk_window_cbdata CBData_;

#if GTK_CHECK_VERSION (4,0,0)
  GdkCairoContext*  context_;
#elif GTK_CHECK_VERSION (3,0,0)
  cairo_t*          context_;
#endif // GTK_CHECK_VERSION
  GdkPixbuf*        pixbuf_;
  ACE_Thread_Mutex  pixbufLock_; // support resizing the window
};

// include template definition
#include "stream_vis_gtk_window.inl"

#endif
