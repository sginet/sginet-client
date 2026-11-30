#ifndef HEADER_X11CLIENT
#define HEADER_X11CLIENT

/* Motif 1.2 API only: IRIX ships Motif 1.2 headers by default */
#include <Xm/Xm.h>
#include <Xm/MainW.h>
#include <Xm/RowColumn.h>
#include <Xm/CascadeB.h>
#include <Xm/List.h>
#include <Xm/PushB.h>
#include <Xm/MessageB.h>
#include <Xm/ScrolledW.h>
#include <Xm/Form.h>
#include <Xm/Label.h>
#include <Xm/Text.h>
#include <Xm/TextF.h>
#include <Xm/DialogS.h>
#include <Xm/Scale.h>
#include <Xm/ToggleB.h>
#include <Xm/Separator.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#define MAX_SYSTEM_LIST_LINE_LENGTH 1024
#ifdef IRIX5
#define THIS_CLIENT_VERSION "V20261130-1614-X_5" /* max 23 chars */
#define THIS_CLIENT_TYPE "X_5" /* must be 3 chars */
#else
#define THIS_CLIENT_VERSION "V20261130-1614-X_6" /* max 23 chars */
#define THIS_CLIENT_TYPE "X_6" /* must be 3 chars */
#endif
#define SCREENSHOT_FULLSCREEN 0
#define SCREENSHOT_REGION 1

#define MSG_NO_CONNECTION "Unable to communicate with sginet.flexion.io"

extern char G_CLIENTID[64];

int loadSystemsList(void);
int argParser(int argc, char* argv[]);
void error_usage(void);
Widget attachMainMenuBar(Widget main_win);

/* busy cursor while blocking on the cloud API (main.c) */
void busy_begin(Widget w);
void busy_end(Widget w);

void about_callback(Widget w, XtPointer client_data, XtPointer call_data);
void sysinfo_callback(Widget w, XtPointer client_data, XtPointer call_data);
void shoutbox_menu_item_callback(Widget w, XtPointer client_data, XtPointer call_data);
void screenshot_menu_item_callback(Widget w, XtPointer client_data, XtPointer call_data);
void sysadvisor_menu_item_callback(Widget w, XtPointer client_data, XtPointer call_data);
void show_update_callback(Widget widget, XtPointer client_data, XtPointer call_data);
void show_swsearch_callback(Widget widget, XtPointer client_data, XtPointer call_data);
void onQuit(void);

/* startup splash screen and fatal errors (w_startup.c) */
void splash_show(Widget parent);
void splash_hide(void);
void show_fatal_error(Widget parent, const char *msg);
Pixmap pixmap_from_xpm(Widget w, char **xpm, Pixel bg, Dimension *width, Dimension *height, unsigned long *track, int *num_track);
char **sgicube_xpm_data(void);

/* container below the systems list for the volume and CPU load bars (main.c).
   resize_window: grow/shrink the window height by the strip (menu toggle), not on startup */
void bottom_area_show(Widget child, Boolean show, Boolean resize_window);

/* user settings in ~/.sginet-properties (properties.c) */
#define PROP_SHOW_VOLUME "xsginet_show_volume_control"
#define PROP_SHOW_CPU_LOAD "xsginet_show_cpu_load"
/* main window geometry: client window position (inside the window manager frame) and size */
#define PROP_WINDOW_X "xsginet_window_x"
#define PROP_WINDOW_Y "xsginet_window_y"
#define PROP_WINDOW_WIDTH "xsginet_window_width"
#define PROP_WINDOW_HEIGHT "xsginet_window_height"
/* 0: do not restore the saved position / width on startup (like --norestore-position / --norestore-width) */
#define PROP_RESTORE_POSITION "xsginet_restore_position"
#define PROP_RESTORE_WIDTH "xsginet_restore_width"
/* text color of the systems list, HINV values and screenshot dialog (X color name or #rrggbb) */
#define PROP_TEXT_COLOR "xsginet_text_color"
/* 1: no splash screen on startup (like --nosplash) */
#define PROP_DISABLE_SPLASH "xsginet_disable_splashscreen"
int property_get_int(const char *key, int default_value);
int property_get_string(const char *key, char *buf, size_t size, const char *default_value);
int property_set_int(const char *key, int value);
int property_set_string(const char *key, const char *value);
#define DEFAULT_TEXT_COLOR "#0602d8"

/* settings window, File menu (w_settings.c) */
void settings_callback(Widget w, XtPointer client_data, XtPointer call_data);

/* volume control bar for the analog output (w_volume.c) */
Widget volume_create(Widget parent);
void volume_show(Boolean show, Boolean resize_window);
void volume_toggle_callback(Widget w, XtPointer client_data, XtPointer call_data);

/* gr_osview style CPU load bars, IRIX only (w_cpuload.c) */
Widget cpuload_create(Widget parent);
void cpuload_show(Boolean show, Boolean resize_window);
void cpuload_toggle_callback(Widget w, XtPointer client_data, XtPointer call_data);

/* registration form (w_register.c) */
void register_show(Widget parent, void (*registered)(void));

#endif /* HEADER_X11CLIENT */
