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

#include "stream_vis_gtk_window.h"

#include "ace/Assert.h"

#include "stream_vis_defines.h"

const char libacestream_default_vis_gtk_window_module_name_string[] =
  ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_WINDOW_DEFAULT_NAME_STRING);

//////////////////////////////////////////

gboolean
acestream_gtk_window_resize_end (gpointer userData_in)
{
  // sanity check(s)
  struct acestream_gtk_window_cbdata* cb_data_p =
    static_cast<struct acestream_gtk_window_cbdata*> (userData_in);
  ACE_ASSERT (cb_data_p);
  ACE_ASSERT (cb_data_p->ibase);
  ACE_ASSERT (cb_data_p->widget);

  GtkAllocation allocation_s;
  gtk_widget_get_allocation (GTK_WIDGET (cb_data_p->widget),
                             &allocation_s);

  Common_Image_Resolution_t resolution_s;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  resolution_s.cx = allocation_s.width;
  resolution_s.cy = allocation_s.height;
#else
  resolution_s.width = allocation_s.width;
  resolution_s.height = allocation_s.height;
#endif // ACE_WIN32 || ACE_WIN64
  cb_data_p->ibase->resize (resolution_s);

  return G_SOURCE_REMOVE;
}

void
acestream_gtk_window_size_allocate_cb (GtkWidget* widget_in,
                                       GdkRectangle* allocation_in,
                                       gpointer userData_in)
{
  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (allocation_in);

  // sanity check(s)
  struct acestream_gtk_window_cbdata* cb_data_p =
    static_cast<struct acestream_gtk_window_cbdata*> (userData_in);
  ACE_ASSERT (cb_data_p);
  ACE_ASSERT (cb_data_p->ibase);

  //try {
  //  cb_data_p->ibase->resizing ();
  //} catch (...) {
  //  ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), returning\n")));
  //  return;
  //}

  static gint timer_id = 0;
  if (timer_id == 0)
  {
    timer_id =
      g_timeout_add (300, acestream_gtk_window_resize_end, userData_in);
    return;
  } // end IF
  g_source_remove (timer_id);
  timer_id = g_timeout_add (300, acestream_gtk_window_resize_end, userData_in);
}

#if GTK_CHECK_VERSION (3,0,0)
gboolean
acestream_gtk_window_draw_cb (GtkWidget* widget_in,
                              cairo_t* context_in,
                              gpointer userData_in)
{
  ACE_ASSERT (widget_in);
  ACE_ASSERT (context_in);
  GdkPixbuf* pixbuf_p = static_cast<GdkPixbuf*> (userData_in);
  ACE_ASSERT (pixbuf_p);

  gdk_cairo_set_source_pixbuf (context_in, pixbuf_p, 0.0, 0.0);
  cairo_paint (context_in);

  return TRUE; // do NOT propagate event
}
#else
gboolean
acestream_gtk_window_expose_event_cb (GtkWidget* widget_in,
                                      GdkEvent* event_in,
                                      gpointer userData_in)
{
  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (event_in);
  GdkPixbuf* pixbuf_p = static_cast<GdkPixbuf*> (userData_in);
  ACE_ASSERT (pixbuf_p);

  ACE_ASSERT (false); // *TODO*

  return TRUE; // do NOT propagate event
}
#endif // GTK_CHECK_VERSION (3,0,0)

gboolean
acestream_gtk_window_key_press_event_cb (GtkWidget* widget_in,
                                         GdkEventKey* eventKey_in,
                                         gpointer userData_in)
{
  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  ACE_ASSERT (eventKey_in);
  struct acestream_gtk_window_cbdata* cb_data_p =
    static_cast<struct acestream_gtk_window_cbdata*> (userData_in);
  ACE_ASSERT (cb_data_p);
  ACE_ASSERT (cb_data_p->ibase);
  ACE_ASSERT (cb_data_p->inotify);
  ACE_ASSERT (cb_data_p->widget);

  switch (eventKey_in->keyval)
  {
#if GTK_CHECK_VERSION (3,0,0)
    case GDK_KEY_Escape:
#else
    case GDK_Escape:
#endif // GTK_CHECK_VERSION (3,0,0)
    {
      GdkWindow* window_p = gtk_widget_get_window (cb_data_p->widget);
      ACE_ASSERT (window_p);
      GdkWindowState state_e = gdk_window_get_state (window_p);
      if (state_e & GDK_WINDOW_STATE_FULLSCREEN)
        gtk_window_unfullscreen (GTK_WINDOW (cb_data_p->widget));
      else
        cb_data_p->inotify->notify (); // stop stream

      break;
    }
#if GTK_CHECK_VERSION (3,0,0)
    case GDK_KEY_f:
    case GDK_KEY_F:
#else
    case GDK_f:
    case GDK_F:
#endif // GTK_CHECK_VERSION (3,0,0)
    {
      cb_data_p->ibase->toggle ();
      break;
    }
    default:
      return FALSE; // propagate
  } // end SWITCH

  return TRUE; // done (do not propagate further)
}

void
acestream_gtk_window_destroy_cb (GtkWidget* widget_in,
                                 gpointer userData_in)
{
  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (userData_in);

  // *NOTE*: called in handleSessionMessage ()
  //gtk_main_quit ();
}

gboolean
acestream_gtk_window_delete_event_cb (GtkWidget* widget_in,
                                      GdkEvent* event_in,
                                      gpointer userData_in)
{
  // sanity check(s)
  ACE_UNUSED_ARG (widget_in);
  ACE_UNUSED_ARG (event_in);
  struct acestream_gtk_window_cbdata* cb_data_p  =
    static_cast<struct acestream_gtk_window_cbdata*> (userData_in);
  ACE_ASSERT (cb_data_p);
  ACE_ASSERT (cb_data_p->inotify);

  cb_data_p->inotify->notify ();

  return FALSE; // propagate event
}
