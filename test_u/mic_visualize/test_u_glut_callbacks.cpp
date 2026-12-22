#include "stdafx.h"

#include "test_u_glut_callbacks.h"

#include "GL/glew.h"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "gl/GL.h"
#else
#include "GL/gl.h"
#endif // ACE_WIN32 || ACE_WIN64
#include "GL/freeglut.h"

#include "glm/gtc/matrix_transform.hpp"

#include "ace/Assert.h"
#include "ace/Log_Msg.h"

#include "common_tools.h"

#include "common_image_tools.h"

#include "common_gl_tools.h"

#include "test_u_mic_visualize_common.h"
#include "test_u_mic_visualize_defines.h"

void* glut_timer_cb_data_p = NULL;

void
test_u_glut_close ()
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  // glutDestroyWindow (cb_data_p->windowId);
  cb_data_p->windowId = -1;

  glutLeaveMainLoop ();
}

void
test_u_glut_reshape (int width_in,
                     int height_in)
{
  glViewport (0, 0, width_in, height_in);

  glMatrixMode (GL_PROJECTION);

  glLoadIdentity ();

  ACE_ASSERT (height_in);
  gluPerspective (TEST_U_OPENGL_PERSPECTIVE_FOVY_D,
                  width_in / static_cast<GLdouble> (height_in),
                  TEST_U_OPENGL_PERSPECTIVE_ZNEAR_D, TEST_U_OPENGL_PERSPECTIVE_ZFAR_D);
  //glOrtho (static_cast<GLdouble> (-width_in / 2.0), static_cast<GLdouble> (width_in / 2.0),
  //         static_cast<GLdouble> (height_in / 2.0), static_cast<GLdouble> (-height_in / 2.0), 150.0, -150.0);

  glMatrixMode (GL_MODELVIEW);
}

void
test_u_glut_key (unsigned char key_in,
                 int x,
                 int y)
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  switch (key_in)
  {
    case 27: /* Escape */
      glutLeaveMainLoop ();
      break;
  } // end SWITCH
}

void
test_u_glut_key_special (int key_in,
                         int x,
                         int y)
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  int modifiers_i = glutGetModifiers ();
  cb_data_p->shiftPressed = (modifiers_i & GLUT_ACTIVE_SHIFT) != 0;

  switch (key_in)
  {
    case GLUT_KEY_F12:
    {
      std::string path = Common_File_Tools::getTempDirectory ();
      path += ACE_DIRECTORY_SEPARATOR_CHAR_A;
      path += ACE_TEXT_ALWAYS_CHAR (TEST_U_DEFAULT_SCREENSHOT_FILE);
      Common_GL_Tools::screenShot (path);
      break;
    }
    case GLUT_KEY_LEFT:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::LEFT,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_RIGHT:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::RIGHT,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_UP:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::UP,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_DOWN:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::DOWN,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_PAGE_UP:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::FORWARD,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_PAGE_DOWN:
      cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::BACKWARD,
                                        cb_data_p->shiftPressed ? 0.03f : 0.25f);
      break;
    case GLUT_KEY_HOME:
      cb_data_p->camera.position_.x = 0.0f;
      cb_data_p->camera.position_.y = 800.0f;
      cb_data_p->camera.position_.z = 500.0f;
      break;
  } // end SWITCH

  cb_data_p->shiftPressed = false;
}

void
test_u_glut_menu (int entry_in)
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  switch (entry_in)
  {
    case 0:
      cb_data_p->wireframe = !cb_data_p->wireframe;
      break;
    default:
      break;
  } // end SWITCH
}

void
test_u_glut_mouse_button (int button,
                          int state,
                          int x,
                          int y)
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  switch (button)
  {
    case GLUT_LEFT_BUTTON:
    {
      cb_data_p->mouseLMBPressed = (state == GLUT_DOWN);
      break;
    }
    case 3:
    {
      if (state == GLUT_DOWN)
        cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::FORWARD,
                                          0.25f);
      break;
    }
    case 4:
    {
      if (state == GLUT_DOWN)
        cb_data_p->camera.updatePosition (Common_GL_Camera::Direction::BACKWARD,
                                          0.25f);
      break;
    }
    default:
      break;
  } // end IF
}

void
test_u_glut_mouse_move (int x,
                        int y)
{
  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);

  cb_data_p->mouseX = x;
  cb_data_p->mouseY = y;
}

void
test_u_glut_timer (int value_in)
{
  // sanity check(s)
  struct Test_U_GLUT_CBData* cb_data_p = NULL;
#if defined (ACE_LINUX)
  ACE_ASSERT (ACE_SIZEOF_INT == 4);
  uint64_t value_i = static_cast<ACE_UINT32> (value_in) + 0x7FFF00000000;
  // uint64_t value_i = static_cast<ACE_UINT32> (value_in) + 0x7BFF00000000; // ASAN
  cb_data_p = reinterpret_cast<struct Test_U_GLUT_CBData*> (value_i);
#else
  ACE_ASSERT (glut_timer_cb_data_p);
  cb_data_p =
    reinterpret_cast<struct Test_U_GLUT_CBData*> (glut_timer_cb_data_p);
#endif // ACE_LINUX
  ACE_ASSERT (cb_data_p);

  if (likely (cb_data_p->windowId != -1))
  {
    glutPostRedisplay ();

    glutTimerFunc (1000 / TEST_U_GLUT_DEFAULT_FPS, test_u_glut_timer, value_in);
  } // end IF
}

void
test_u_glut_draw (void)
{
  static int frame_count_i = 1;
  float x, y, z, x1, y1, z1;
  int i = 0;
  float r, g, b, a_increment_f;
  std::vector<float> spectrum_0, spectrum_1;
  static float x_offset_f = 250.0f;
  static float rad_to_deg_f = 180.0f / static_cast<float> (M_PI);
  // static float x_rot_f = -static_cast<float> (M_PI_4) * rad_to_deg_f;

  struct Test_U_GLUT_CBData* cb_data_p =
    static_cast<struct Test_U_GLUT_CBData*> (glutGetWindowData ());
  ACE_ASSERT (cb_data_p);
  float y_factor_f = 1.0f;

  // collect fft data
  if (unlikely (!cb_data_p->lock))
    goto draw_no_fft; // --> stream not running

  //{ ACE_GUARD (ACE_Thread_Mutex, aGuard, *cb_data_p->lock);
  cb_data_p->lock->acquire ();
  if (likely (cb_data_p->fft))
  {
    typename Common_Math_FFT_t::ITERATOR_T sample_iterator =
      cb_data_p->fft->Iterator ();
    if (sample_iterator.isFloatingPointFormat_)
      y_factor_f = static_cast<float> (Common_Tools::max<ACE_UINT64> (2, true));

    spectrum_0 = cb_data_p->fft->Spectrum (0, false); // normalize ?
    spectrum_1 = cb_data_p->fft->Spectrum (1, false); // normalize ?
  } // end IF
  else
  {
draw_no_fft:
    spectrum_0.resize ((STREAM_VIS_SPECTRUMANALYZER_DEFAULT_NUMBER_OF_BINS / 2) - 1, 0.0f);
    spectrum_1.resize ((STREAM_VIS_SPECTRUMANALYZER_DEFAULT_NUMBER_OF_BINS / 2) - 1, 0.0f);
    if (likely (!cb_data_p->lock))
      goto continue_;
  } // end ELSE
  cb_data_p->lock->release ();
  //} // end lock scope

continue_:
  glPolygonMode (GL_FRONT_AND_BACK,
                 cb_data_p->wireframe ? GL_LINE : GL_FILL);

  glClear (GL_COLOR_BUFFER_BIT /* | GL_DEPTH_BUFFER_BIT*/);

  // reset transformations
  glMatrixMode (GL_MODELVIEW);
  glLoadIdentity ();

  // set the camera
  if (unlikely (cb_data_p->mouseLMBPressed))
    cb_data_p->camera.mouseLook (cb_data_p->mouseX, cb_data_p->mouseY);

  gluLookAt (cb_data_p->camera.position_.x, cb_data_p->camera.position_.y, cb_data_p->camera.position_.z,
             cb_data_p->camera.looking_at_.x, cb_data_p->camera.looking_at_.y, cb_data_p->camera.looking_at_.z,
             cb_data_p->camera.up_.x, cb_data_p->camera.up_.y, cb_data_p->camera.up_.z);

  // draw a red x-axis, a green y-axis, and a blue z-axis. each axis has a
  // length of 100 units
  if (cb_data_p->wireframe)
  {
    glBegin (GL_LINES);
    glColor3f (1.0f, 0.0f, 0.0f); glVertex3i (0, 0, 0); glVertex3i (100, 0, 0);
    glColor3f (0.0f, 1.0f, 0.0f); glVertex3i (0, 0, 0); glVertex3i (0, 100, 0);
    glColor3f (0.0f, 0.0f, 1.0f); glVertex3i (0, 0, 0); glVertex3i (0, 0, 100);
    glEnd ();
  } // end IF

  glPushMatrix ();
  //glRotatef (x_rot_f, 1.0f, 0.0f, 0.0f);
  glTranslatef (-x_offset_f, 0.0f, 0.0f);
  glRotatef (frame_count_i / 100.0f * rad_to_deg_f, 0.0f, 1.0f, 0.0f);

  for (int k = 0; k < TEST_U_GLUT_DEFAULT_LAYERS; k++)
  {
    Common_Image_Tools::HSVToRGB (std::fmod (k * 18.0f, 360.0f),
                                  80 / 100.0f,
                                  100 / 100.0f,
                                  r, g, b);
    glColor3f (r, g, b);

    glBegin (GL_LINE_STRIP);
    a_increment_f =
      1.0f / (TEST_U_GLUT_DEFAULT_XZ_AMP_FACTOR * static_cast<float> (k + 1));
    for (float a = 0.0f; a < 2.0f * static_cast<float> (M_PI); a += a_increment_f)
    {
      x = TEST_U_GLUT_DEFAULT_D * k * std::cos (a);
      y =
        (spectrum_0[i++ % spectrum_0.size ()] * y_factor_f * TEST_U_GLUT_DEFAULT_Y_AMP_FACTOR);
      z = TEST_U_GLUT_DEFAULT_D * k * std::sin (a);

      if (unlikely (a == 0.0f))
      {
        x1 = x;
        y1 = y;
        z1 = z;
      } // end IF

      glVertex3f (x, y, z);
    } // end FOR
    glVertex3f (x1, y1, z1);
    glEnd ();
  } // end FOR

  glPopMatrix ();

  i = 0;

  //glTranslatef (x_offset_f, 0.0f, 0.0f);

  glPushMatrix ();
  //glRotatef (x_rot_f, 1.0f, 0.0f, 0.0f);
  glTranslatef (x_offset_f, 0.0f, 0.0f);
  glRotatef (frame_count_i / 100.0f * rad_to_deg_f, 0.0f, 1.0f, 0.0f);

  for (int k = 0; k < TEST_U_GLUT_DEFAULT_LAYERS; k++)
  {
    Common_Image_Tools::HSVToRGB (std::fmod (k * 18.0f, 360.0f),
                                  80 / 100.0f,
                                  100 / 100.0f,
                                  r, g, b);
    glColor3f (r, g, b);

    glBegin (GL_LINE_STRIP);
    a_increment_f =
      1.0f / (TEST_U_GLUT_DEFAULT_XZ_AMP_FACTOR * static_cast<float> (k + 1));
    for (float a = 0.0f; a < 2.0f * static_cast<float> (M_PI); a += a_increment_f)
    {
      x = TEST_U_GLUT_DEFAULT_D * k * std::cos (a);
      y =
        (spectrum_1[i++ % spectrum_1.size ()] * y_factor_f * TEST_U_GLUT_DEFAULT_Y_AMP_FACTOR);
      z = TEST_U_GLUT_DEFAULT_D * k * std::sin (a);

      if (unlikely (a == 0.0f))
      {
        x1 = x;
        y1 = y;
        z1 = z;
      } // end IF

      glVertex3f (x, y, z);
    } // end FOR
    glVertex3f (x1, y1, z1);
    glEnd ();
  } // end FOR

  glPopMatrix ();

  //glPopMatrix ();

  glutSwapBuffers ();

  ++frame_count_i;
}

void
test_u_glut_idle (void)
{
  //glutPostRedisplay ();
}

void
test_u_glut_visible (int vis)
{
  // glutIdleFunc ((vis == GLUT_VISIBLE) ? test_u_glut_idle : NULL);
}
