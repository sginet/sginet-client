/* Settings window to edit ~/.sginet-properties */
#include "../include/x11-client.h"
#include "../include/cloudAPI.h"
#include "../include/str_tools.h"
#include <ctype.h>

#define SETTINGS_COLOR_MAX 63

#define SETTINGS_RESTART_TEXT "Changes take effect after restarting xsginet."

/* entries of the color menu next to the text field: label, value written to the field */
static const struct {
    const char *label;
    const char *value;
} color_choices[] = {
    { "default (" DEFAULT_TEXT_COLOR ")", DEFAULT_TEXT_COLOR },
    { "blue", "blue" },
    { "white", "white" },
    { "black", "black" },
    { "yellow", "yellow" },
    { "red", "red" },
};
#define NUM_COLOR_CHOICES (sizeof(color_choices) / sizeof(color_choices[0]))

static Widget settings_shell = NULL;
static Widget chk_splash = NULL;
static Widget txt_color = NULL;
static Pixmap arrow_pixmap = None;

/* down arrow label of the color menu button, 11x6 */
#define ARROW_WIDTH 11
#define ARROW_HEIGHT 6
static unsigned char arrow_bits[] = {
    0xff, 0x07, 0xfe, 0x03, 0xfc, 0x01, 0xf8, 0x00, 0x70, 0x00, 0x20, 0x00
};

static void settings_destroy_callback(Widget w, XtPointer client_data, XtPointer call_data) {
    if (arrow_pixmap != None) XFreePixmap(XtDisplay(w), arrow_pixmap);
    arrow_pixmap = None;
    settings_shell = NULL;
    chk_splash = NULL;
    txt_color = NULL;
}
static void settings_close(void) {
    if (settings_shell != NULL) XtDestroyWidget(settings_shell);
}
static void error_close_cb(Widget w, XtPointer client_data, XtPointer call_data) {
    XtDestroyWidget(XtParent(w)); /* the dialog shell */
}
static void settings_error(const char *msg) {
    Widget dialog, button;
    XmString message, title;

    message = XmStringCreateLtoR((char *)msg, XmFONTLIST_DEFAULT_TAG);
    title = XmStringCreateLocalized("xSGINet Settings");
    dialog = XmCreateErrorDialog(settings_shell, "settings_error_dialog", NULL, 0);
    XtVaSetValues(dialog,
                  XmNmessageString, message,
                  XmNdialogTitle, title,
                  NULL);
    XmStringFree(message);
    XmStringFree(title);

    button = XmMessageBoxGetChild(dialog, XmDIALOG_CANCEL_BUTTON);
    if (button) XtUnmanageChild(button);
    button = XmMessageBoxGetChild(dialog, XmDIALOG_HELP_BUTTON);
    if (button) XtUnmanageChild(button);
    XtAddCallback(dialog, XmNokCallback, error_close_cb, NULL);

    XtManageChild(dialog);
}
/* same characters text_color_init() in main.c accepts, and a color the X server knows */
static int color_valid(const char *color) {
    const char *p;
    XColor xc;
    Display *dpy;

    if (color[0] == '\0') return 0;
    for (p = color; *p != '\0'; p++) {
        if (!isalnum((unsigned char)*p) && *p != '#' && *p != ' ') return 0;
    }
    dpy = XtDisplay(settings_shell);
    return XParseColor(dpy, DefaultColormapOfScreen(XtScreen(settings_shell)), color, &xc) != 0;
}
static void settings_save_cb(Widget w, XtPointer client_data, XtPointer call_data) {
    char color[SETTINGS_COLOR_MAX + 1];
    char msg[160];
    char *value;
    int disable_splash;

    value = XmTextFieldGetString(txt_color);
    snprintf(color, sizeof(color), "%s", trim_whitespaces(value));
    XtFree(value);
    if (color[0] == '\0') snprintf(color, sizeof(color), "%s", DEFAULT_TEXT_COLOR);

    if (!color_valid(color)) {
        snprintf(msg, sizeof(msg), "Unknown color \"%s\".\n\nEnter an X color name (e.g. yellow) or #rrggbb.", color);
        settings_error(msg);
        return;
    }
    disable_splash = XmToggleButtonGetState(chk_splash) ? 1 : 0;

    if (property_set_int(PROP_DISABLE_SPLASH, disable_splash) != 0
            || property_set_string(PROP_TEXT_COLOR, color) != 0) {
        settings_error("Could not save the settings to ~/.sginet-properties");
        return;
    }
    settings_close();
}
static void settings_cancel_cb(Widget w, XtPointer client_data, XtPointer call_data) {
    settings_close();
}
static void color_choice_cb(Widget w, XtPointer client_data, XtPointer call_data) {
    int i = (int)(long)client_data;
    if (txt_color == NULL) return;
    XmTextFieldSetString(txt_color, (char *)color_choices[i].value);
}
static Widget create_button(Widget form, char *name, char *label) {
    Widget button;
    XmString str;
    str = XmStringCreateLocalized(label);
    button = XtVaCreateManagedWidget(name, xmPushButtonWidgetClass, form,
        XmNlabelString, str,
        NULL);
    XmStringFree(str);
    return button;
}

void settings_callback(Widget w, XtPointer client_data, XtPointer call_data) {
    Widget parent = (Widget)client_data;
    Widget form, lbl_color, color_bar, color_menu, cascade, lbl_restart, sep, btn_save, btn_cancel, item;
    Pixel fg = 0, bg = 0;
    int depth = 0;
    XmString str;
    char color[SETTINGS_COLOR_MAX + 1];
    unsigned int i;

    if (settings_shell != NULL) {
        /* already open: bring it to the front */
        XtPopup(settings_shell, XtGrabNone);
        if (XtIsRealized(settings_shell)) XRaiseWindow(XtDisplay(settings_shell), XtWindow(settings_shell));
        return;
    }

    settings_shell = XtVaCreatePopupShell("Settings",
        topLevelShellWidgetClass, parent,
        XmNtitle, "xSGINet Settings",
        XmNdeleteResponse, XmDESTROY,
        NULL);
    XtAddCallback(settings_shell, XmNdestroyCallback, settings_destroy_callback, NULL);

    form = XtVaCreateManagedWidget("settings_form", xmFormWidgetClass, settings_shell,
        XmNmarginWidth, 12,
        XmNmarginHeight, 12,
        XmNfractionBase, 100,
        NULL);

    /* disable startup splash screen */
    str = XmStringCreateLocalized("Disable startup splash screen");
    chk_splash = XtVaCreateManagedWidget("chkSplash", xmToggleButtonWidgetClass, form,
        XmNlabelString, str,
        XmNset, property_get_int(PROP_DISABLE_SPLASH, 0) ? True : False,
        XmNtopAttachment, XmATTACH_FORM,
        XmNleftAttachment, XmATTACH_FORM,
        NULL);
    XmStringFree(str);

    /* "Systems list text color: [field][v]" */
    str = XmStringCreateLocalized("Systems list text color:");
    lbl_color = XtVaCreateManagedWidget("lblColor", xmLabelWidgetClass, form,
        XmNlabelString, str,
        XmNalignment, XmALIGNMENT_BEGINNING,
        XmNtopAttachment, XmATTACH_WIDGET,
        XmNtopWidget, chk_splash,
        XmNtopOffset, 14,
        XmNleftAttachment, XmATTACH_FORM,
        NULL);
    XmStringFree(str);

    txt_color = XtVaCreateManagedWidget("txtColor", xmTextFieldWidgetClass, form,
        XmNmaxLength, SETTINGS_COLOR_MAX,
        XmNcolumns, 16,
        XmNtopAttachment, XmATTACH_OPPOSITE_WIDGET,
        XmNtopWidget, lbl_color,
        XmNtopOffset, -4,
        XmNleftAttachment, XmATTACH_WIDGET,
        XmNleftWidget, lbl_color,
        XmNleftOffset, 6,
        NULL);
    property_get_string(PROP_TEXT_COLOR, color, sizeof(color), DEFAULT_TEXT_COLOR);
    XmTextFieldSetString(txt_color, color);

    /* presets pulldown menu, motif 1.2 compatible */
    color_bar = XmCreateMenuBar(form, "color_bar", NULL, 0);
    XtVaSetValues(color_bar,
        XmNmarginWidth, 0,
        XmNmarginHeight, 0,
        XmNspacing, 0,
        XmNtopAttachment, XmATTACH_OPPOSITE_WIDGET,
        XmNtopWidget, txt_color,
        XmNbottomAttachment, XmATTACH_OPPOSITE_WIDGET,
        XmNbottomWidget, txt_color,
        XmNleftAttachment, XmATTACH_WIDGET,
        XmNleftWidget, txt_color,
        XmNleftOffset, 2,
        XmNrightAttachment, XmATTACH_FORM,
        NULL);

    color_menu = XmCreatePulldownMenu(color_bar, "color_menu", NULL, 0);
    for (i = 0; i < NUM_COLOR_CHOICES; i++) {
        str = XmStringCreateLocalized((char *)color_choices[i].label);
        item = XtVaCreateManagedWidget(color_choices[i].value, xmPushButtonWidgetClass, color_menu,
            XmNlabelString, str,
            NULL);
        XmStringFree(str);
        XtAddCallback(item, XmNactivateCallback, color_choice_cb, (XtPointer)(long)i);
    }

    str = XmStringCreateLocalized("v"); /* replaced by the arrow pixmap below */
    cascade = XtVaCreateManagedWidget("btnColors", xmCascadeButtonWidgetClass, color_bar,
        XmNlabelString, str,
        XmNsubMenuId, color_menu,
        NULL);
    XmStringFree(str);
    XtVaGetValues(cascade, XmNforeground, &fg, XmNbackground, &bg, XmNdepth, &depth, NULL);
    arrow_pixmap = XCreatePixmapFromBitmapData(XtDisplay(cascade),
        RootWindowOfScreen(XtScreen(cascade)), (char *)arrow_bits, ARROW_WIDTH, ARROW_HEIGHT,
        fg, bg, depth);
    if (arrow_pixmap != None) {
        XtVaSetValues(cascade,
            XmNlabelType, XmPIXMAP,
            XmNlabelPixmap, arrow_pixmap,
            NULL);
    }
    XtManageChild(color_bar);

    str = XmStringCreateLtoR(SETTINGS_RESTART_TEXT, XmFONTLIST_DEFAULT_TAG);
    lbl_restart = XtVaCreateManagedWidget("lblRestart", xmLabelWidgetClass, form,
        XmNlabelString, str,
        XmNalignment, XmALIGNMENT_BEGINNING,
        XmNtopAttachment, XmATTACH_WIDGET,
        XmNtopWidget, txt_color,
        XmNtopOffset, 14,
        XmNleftAttachment, XmATTACH_FORM,
        XmNrightAttachment, XmATTACH_FORM,
        NULL);
    XmStringFree(str);

    sep = XtVaCreateManagedWidget("sep", xmSeparatorWidgetClass, form,
        XmNtopAttachment, XmATTACH_WIDGET,
        XmNtopWidget, lbl_restart,
        XmNtopOffset, 12,
        XmNleftAttachment, XmATTACH_FORM,
        XmNrightAttachment, XmATTACH_FORM,
        NULL);

    btn_save = create_button(form, "btnSave", "Save");
    XtVaSetValues(btn_save,
        XmNtopAttachment, XmATTACH_WIDGET,
        XmNtopWidget, sep,
        XmNtopOffset, 12,
        XmNleftAttachment, XmATTACH_POSITION,
        XmNleftPosition, 10,
        XmNrightAttachment, XmATTACH_POSITION,
        XmNrightPosition, 45,
        XmNbottomAttachment, XmATTACH_FORM,
        NULL);
    XtAddCallback(btn_save, XmNactivateCallback, settings_save_cb, NULL);

    btn_cancel = create_button(form, "btnCancel", "Cancel");
    XtVaSetValues(btn_cancel,
        XmNtopAttachment, XmATTACH_WIDGET,
        XmNtopWidget, sep,
        XmNtopOffset, 12,
        XmNleftAttachment, XmATTACH_POSITION,
        XmNleftPosition, 55,
        XmNrightAttachment, XmATTACH_POSITION,
        XmNrightPosition, 90,
        XmNbottomAttachment, XmATTACH_FORM,
        NULL);
    XtAddCallback(btn_cancel, XmNactivateCallback, settings_cancel_cb, NULL);

    XtVaSetValues(form,
        XmNdefaultButton, btn_save,
        XmNcancelButton, btn_cancel,
        NULL);

    XtPopup(settings_shell, XtGrabNone);
}
