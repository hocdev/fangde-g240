/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

/*
 *  Nemo
 *
 *  Copyright (C) 1999, 2000, 2004 Red Hat, Inc.
 *  Copyright (C) 1999, 2000, 2001 Eazel, Inc.
 *
 *  Nemo is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 *
 *  Nemo is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public
 *  License along with this program; if not, write to the Free
 *  Software Foundation, Inc., 51 Franklin Street, Suite 500, MA 02110-1335, USA.
 *
 *  Authors: Elliot Lee <sopwith@redhat.com>
 *  	     John Sullivan <sullivan@eazel.com>
 *           Alexander Larsson <alexl@redhat.com>
 */

/* nemo-window.c: Implementation of the main window object */

#include <config.h>

#include "nemo-window-private.h"

#include "nemo-actions.h"
#include "nemo-application.h"
#include "nemo-bookmarks-window.h"
#include "nemo-location-bar.h"
#include "nemo-mime-actions.h"
#include "nemo-notebook.h"
#include "nemo-places-sidebar.h"
#include "nemo-tree-sidebar.h"
#include "nemo-view-factory.h"
#include "nemo-window-manage-views.h"
#include "nemo-window-bookmarks.h"
#include "nemo-window-slot.h"
#include "nemo-window-menus.h"
#include "nemo-icon-view.h"
#include "nemo-list-view.h"
#include "nemo-index-view.h"
#include "nemo-statusbar.h"

#include <eel/eel-debug.h>
#include <eel/eel-gtk-extensions.h>
#include <eel/eel-string.h>
#include <eel/eel-vfs-extensions.h>

#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gdk/gdkx.h>
#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>
#include <glib/gi18n.h>
#ifdef HAVE_X11_XF86KEYSYM_H
#include <X11/XF86keysym.h>
#endif
#include <libnemo-private/nemo-file-utilities.h>
#include <libnemo-private/nemo-file-attributes.h>
#include <libnemo-private/nemo-global-preferences.h>
#include <libnemo-private/nemo-metadata.h>
#include <libnemo-private/nemo-clipboard.h>
#include <libnemo-private/nemo-undo.h>
#include <libnemo-private/nemo-search-directory.h>
#include <libnemo-private/nemo-signaller.h>

#define DEBUG_FLAG NEMO_DEBUG_WINDOW
#include <libnemo-private/nemo-debug.h>

#include <math.h>
#include <sys/time.h>

#define MAX_TITLE_LENGTH 180

/* Forward and back buttons on the mouse */
static gboolean mouse_extra_buttons = TRUE;
static guint mouse_forward_button = 9;
static guint mouse_back_button = 8;

static void mouse_back_button_changed		     (gpointer                  callback_data);
static void mouse_forward_button_changed	     (gpointer                  callback_data);
static void use_extra_mouse_buttons_changed          (gpointer              callback_data);
static void side_pane_id_changed                    (NemoWindow            *window);
static void toggle_menubar                          (NemoWindow            *window,
                                                     gint                   action);
static void nemo_window_reload                      (NemoWindow            *window);

/* Sanity check: highest mouse button value I could find was 14. 5 is our
 * lower threshold (well-documented to be the one of the button events for the
 * scrollwheel), so it's hardcoded in the functions below. However, if you have
 * a button that registers higher and want to map it, file a bug and
 * we'll move the bar. Makes you wonder why the X guys don't have
 * defined values for these like the XKB stuff, huh?
 */
#define UPPER_MOUSE_LIMIT 14

enum {
	PROP_DISABLE_CHROME = 1,
    PROP_SIDEBAR_VIEW_TYPE,
    PROP_SHOW_SIDEBAR,
	NUM_PROPERTIES,
};

enum {
	GO_UP,
	RELOAD,
	PROMPT_FOR_LOCATION,
	LOADING_URI,
	HIDDEN_FILES_MODE_CHANGED,
	SLOT_ADDED,
	SLOT_REMOVED,
	LAST_SIGNAL
};

enum {
    MENU_HIDE,
    MENU_SHOW,
    MENU_TOGGLE
};

static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

G_DEFINE_TYPE (NemoWindow, nemo_window, GTK_TYPE_APPLICATION_WINDOW);

static const struct {
	unsigned int keyval;
	const char *action;
} extra_window_keybindings [] = {
#ifdef HAVE_X11_XF86KEYSYM_H
	{ XF86XK_AddFavorite,	NEMO_ACTION_ADD_BOOKMARK },
	{ XF86XK_Favorites,	NEMO_ACTION_EDIT_BOOKMARKS },
	{ XF86XK_Go,		NEMO_ACTION_EDIT_LOCATION },
	{ XF86XK_HomePage,      NEMO_ACTION_GO_HOME },
	{ XF86XK_OpenURL,	NEMO_ACTION_EDIT_LOCATION },
	{ XF86XK_Refresh,	NEMO_ACTION_REFRESH },
	{ XF86XK_Reload,	NEMO_ACTION_REFRESH },
	{ XF86XK_Search,	NEMO_ACTION_SEARCH },
	{ XF86XK_Start,		NEMO_ACTION_GO_HOME },
	{ XF86XK_Stop,		NEMO_ACTION_STOP },
	{ XF86XK_ZoomIn,	NEMO_ACTION_ZOOM_IN },
	{ XF86XK_ZoomOut,	NEMO_ACTION_ZOOM_OUT },
	{ XF86XK_Back,		NEMO_ACTION_BACK },
	{ XF86XK_Forward,	NEMO_ACTION_FORWARD }

#endif
};

void
nemo_window_push_status (NemoWindow *window,
			     const char *text)
{
	g_return_if_fail (NEMO_IS_WINDOW (window));

	/* clear any previous message, underflow is allowed */
	gtk_statusbar_pop (GTK_STATUSBAR (window->details->statusbar), 0);

	if (text != NULL && text[0] != '\0') {
		gtk_statusbar_push (GTK_STATUSBAR (window->details->statusbar), 0, text);
	}
}

void
nemo_window_go_to (NemoWindow *window, GFile *location)
{
	g_return_if_fail (NEMO_IS_WINDOW (window));

	nemo_window_slot_open_location (nemo_window_get_active_slot (window),
					    location, 0);
}

void
nemo_window_go_to_tab (NemoWindow *window, GFile *location)
{
	g_return_if_fail (NEMO_IS_WINDOW (window));

	nemo_window_slot_open_location (nemo_window_get_active_slot (window),
					    location, NEMO_WINDOW_OPEN_FLAG_NEW_TAB);
}

void
nemo_window_go_to_full (NemoWindow *window,
			    GFile          *location,
			    NemoWindowGoToCallback callback,
			    gpointer        user_data)
{
	g_return_if_fail (NEMO_IS_WINDOW (window));

	nemo_window_slot_open_location_full (nemo_window_get_active_slot (window),
						 location, 0, NULL, callback, user_data);
}

static void
nemo_window_go_up_signal (NemoWindow *window)
{
	nemo_window_slot_go_up (nemo_window_get_active_slot (window), 0);
}

void
nemo_window_slot_removed (NemoWindow *window,  NemoWindowSlot *slot)
{
	g_signal_emit (window, signals[SLOT_REMOVED], 0, slot);
}

void
nemo_window_slot_added (NemoWindow *window,  NemoWindowSlot *slot)
{
    g_signal_emit (window, signals[SLOT_ADDED], 0, slot);
}

void
nemo_window_new_tab (NemoWindow *window)
{
	NemoWindowSlot *current_slot;
	NemoWindowSlot *new_slot;
	NemoWindowOpenFlags flags;
	GFile *location;
	int new_slot_position;
	char *scheme;

	current_slot = nemo_window_get_active_slot (window);
	location = nemo_window_slot_get_location (current_slot);

	if (location != NULL) {
		flags = 0;

		new_slot_position = g_settings_get_enum (nemo_preferences, NEMO_PREFERENCES_NEW_TAB_POSITION);
		if (new_slot_position == NEMO_NEW_TAB_POSITION_END) {
			flags = NEMO_WINDOW_OPEN_SLOT_APPEND;
		}

		scheme = g_file_get_uri_scheme (location);
		if (!strcmp (scheme, "x-nemo-search")) {
			g_object_unref (location);
			location = g_file_new_for_path (g_get_home_dir ());
		}
		g_free (scheme);

		new_slot = nemo_window_pane_open_slot (current_slot->pane, flags);
		nemo_window_set_active_slot (window, new_slot);
		nemo_window_slot_open_location (new_slot, location, 0);
		g_object_unref (location);
	}
}

static void
update_cursor (NemoWindow *window)
{
	NemoWindowSlot *slot;
	GdkCursor *cursor;

	slot = nemo_window_get_active_slot (window);

	if (slot && slot->allow_stop) {
		cursor = gdk_cursor_new (GDK_WATCH);
                gdk_window_set_cursor (gtk_widget_get_window (GTK_WIDGET (window)), cursor);
		g_object_unref (cursor);
	} else {
                gdk_window_set_cursor (gtk_widget_get_window (GTK_WIDGET (window)), NULL);
        }
}

void
nemo_window_sync_allow_stop (NemoWindow *window,
				 NemoWindowSlot *slot)
{
	GtkAction *stop_action;
	GtkAction *reload_action;
	gboolean allow_stop, slot_is_active;
	NemoNotebook *notebook;

	stop_action = gtk_action_group_get_action (nemo_window_get_main_action_group (window),
						   NEMO_ACTION_STOP);
	reload_action = gtk_action_group_get_action (nemo_window_get_main_action_group (window),
						     NEMO_ACTION_REFRESH);
	allow_stop = gtk_action_get_sensitive (stop_action);

	slot_is_active = (slot == nemo_window_get_active_slot (window));

	if (!slot_is_active ||
	    allow_stop != slot->allow_stop) {
		if (slot_is_active) {
			gtk_action_set_visible (stop_action, slot->allow_stop);
			gtk_action_set_visible (reload_action, !slot->allow_stop);
		}

		if (gtk_widget_get_realized (GTK_WIDGET (window))) {
			update_cursor (window);
		}

		notebook = NEMO_NOTEBOOK (slot->pane->notebook);
		nemo_notebook_sync_loading (notebook, slot);
	}
}

static void
nemo_window_prompt_for_location (NemoWindow *window,
				     const char     *initial)
{
	NemoWindowPane *pane;

	g_return_if_fail (NEMO_IS_WINDOW (window));

	if (initial) {
		nemo_window_show_location_entry(window);
		pane = window->details->active_pane;
		nemo_location_bar_set_location (NEMO_LOCATION_BAR (pane->location_bar),
						    initial);
	}
}

/* Set the default after the window type is known. */
static void
nemo_window_set_initial_window_geometry (NemoWindow *window)
{
	gtk_window_set_default_size (GTK_WINDOW (window),
	                             NEMO_WINDOW_DEFAULT_WIDTH,
	                             NEMO_WINDOW_DEFAULT_HEIGHT);
}

static gboolean
save_sidebar_width_cb (gpointer user_data)
{
	NemoWindow *window = user_data;

	window->details->sidebar_width_handler_id = 0;

	DEBUG ("Saving sidebar width: %d", window->details->side_pane_width);

	g_settings_set_int (nemo_window_state,
			    NEMO_WINDOW_STATE_SIDEBAR_WIDTH,
			    window->details->side_pane_width);

	return FALSE;
}

/* side pane helpers */
static void
side_pane_size_allocate_callback (GtkWidget *widget,
				  GtkAllocation *allocation,
				  gpointer user_data)
{
	NemoWindow *window;

	window = user_data;

	if (window->details->sidebar_width_handler_id != 0) {
		g_source_remove (window->details->sidebar_width_handler_id);
		window->details->sidebar_width_handler_id = 0;
	}

	if (allocation->width != window->details->side_pane_width &&
	    allocation->width > 1) {
		window->details->side_pane_width = allocation->width;

		window->details->sidebar_width_handler_id =
			g_timeout_add (100, save_sidebar_width_cb, window);
	}
}

static void
setup_side_pane_width (NemoWindow *window)
{
	g_return_if_fail (window->details->sidebar != NULL);

	window->details->side_pane_width =
		g_settings_get_int (nemo_window_state,
				    NEMO_WINDOW_STATE_SIDEBAR_WIDTH);

	gtk_paned_set_position (GTK_PANED (window->details->window_paned),
				window->details->side_pane_width);
}

static void
nemo_window_set_up_sidebar (NemoWindow *window)
{
	GtkWidget *sidebar;

	DEBUG ("Setting up sidebar id %s", window->details->sidebar_id);

	window->details->sidebar = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	gtk_style_context_add_class (gtk_widget_get_style_context (window->details->sidebar),
				     GTK_STYLE_CLASS_SIDEBAR);

	gtk_paned_pack1 (GTK_PANED (window->details->window_paned),
			 GTK_WIDGET (window->details->sidebar),
			 FALSE, FALSE);

	setup_side_pane_width (window);
	g_signal_connect (window->details->sidebar,
			  "size_allocate",
			  G_CALLBACK (side_pane_size_allocate_callback),
			  window);

    g_signal_connect_object (NEMO_WINDOW (window), "notify::sidebar-view-id",
                             G_CALLBACK (side_pane_id_changed), window, 0);

    if (g_strcmp0 (window->details->sidebar_id, NEMO_WINDOW_SIDEBAR_PLACES) == 0) {
        sidebar = nemo_places_sidebar_new (window);
    } else if (g_strcmp0 (window->details->sidebar_id, NEMO_WINDOW_SIDEBAR_TREE) == 0) {
        sidebar = nemo_tree_sidebar_new (window);
    } else {
        g_assert_not_reached ();
    }

	gtk_box_pack_start (GTK_BOX (window->details->sidebar), sidebar, TRUE, TRUE, 0);
	gtk_widget_show (sidebar);
	gtk_widget_show (GTK_WIDGET (window->details->sidebar));
}

static void
nemo_window_tear_down_sidebar (NemoWindow *window)
{
	DEBUG ("Destroying sidebar");

    g_signal_handlers_disconnect_by_func (NEMO_WINDOW (window), side_pane_id_changed, window);

	if (window->details->sidebar != NULL) {
		gtk_widget_destroy (GTK_WIDGET (window->details->sidebar));
		window->details->sidebar = NULL;
	}
}

void
nemo_window_hide_sidebar (NemoWindow *window)
{
	DEBUG ("Called hide_sidebar()");

	if (window->details->sidebar == NULL) {
		return;
	}

	nemo_window_tear_down_sidebar (window);
	nemo_window_update_show_hide_menu_items (window);

    nemo_window_set_show_sidebar (window, FALSE);
}

void
nemo_window_show_sidebar (NemoWindow *window)
{
	DEBUG ("Called show_sidebar()");

	if (window->details->sidebar != NULL) {
		return;
	}

	if (window->details->disable_chrome) {
		return;
	}

	nemo_window_set_up_sidebar (window);
	nemo_window_update_show_hide_menu_items (window);

    nemo_window_set_show_sidebar (window, TRUE);
}

static gboolean
sidebar_id_is_valid (const gchar *sidebar_id)
{
    return (g_strcmp0 (sidebar_id, NEMO_WINDOW_SIDEBAR_PLACES) == 0 ||
            g_strcmp0 (sidebar_id, NEMO_WINDOW_SIDEBAR_TREE) == 0);
}

static void
side_pane_id_changed (NemoWindow *window)
{

    if (!sidebar_id_is_valid (window->details->sidebar_id)) {
        return;
    }

    /* refresh the sidebar setting */
    nemo_window_tear_down_sidebar (window);
    nemo_window_set_up_sidebar (window);
}

gboolean
nemo_window_disable_chrome_mapping (GValue *value,
					GVariant *variant,
					gpointer user_data)
{
	NemoWindow *window = user_data;

	g_value_set_boolean (value,
			     g_variant_get_boolean (variant) &&
			     !window->details->disable_chrome);

	return TRUE;
}

static gboolean
on_button_press_callback (GtkWidget *widget, GdkEventButton *event, gpointer user_data)
{
    NemoWindow *window = NEMO_WINDOW (user_data);

    if (event->button == 3) {
        toggle_menubar (window, MENU_TOGGLE);
    }

    return GDK_EVENT_STOP;
}

static void
clear_menu_hide_delay (NemoWindow *window)
{
    if (window->details->menu_hide_delay_id > 0) {
        g_source_remove (window->details->menu_hide_delay_id);
    }

    window->details->menu_hide_delay_id = 0;
}

static gboolean
hide_menu_on_delay (NemoWindow *window)
{
    toggle_menubar (window, MENU_HIDE);

    window->details->menu_hide_delay_id = 0;
    return FALSE;
}

static gboolean
on_menu_focus_out (GtkWidget *widget,
                   GdkEvent  *event,
                   gpointer   user_data)
{
    NemoWindow *window = NEMO_WINDOW (user_data);

    /* The menu, when visible on demand, gets the keyboard grab.
     * If the user clicks on some element in the window,, we want the menu
     * to disappear, but if it's done immediately, everything shifts up the
     * height of the menu, and the user will more than likely end up clicking
     * in the wrong spot.  Delay the hide momentarily, to allow the user to
     * complete their click action. */
    clear_menu_hide_delay (window);

    window->details->menu_hide_delay_id = g_timeout_add (200, (GSourceFunc) hide_menu_on_delay, window);

    return GDK_EVENT_PROPAGATE;
}

GtkWidget *
create_imagetext_hbox (const gchar *text, const gchar *image_name)
{
	GtkWidget *hbox, *label, *image;

	image = gtk_image_new_from_icon_name (image_name, GTK_ICON_SIZE_LARGE_TOOLBAR);
	label = gtk_label_new (text);
	gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
	hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
	gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (hbox)), "name-box");
	gtk_box_set_spacing (GTK_BOX (hbox), 12);
	gtk_box_pack_start (GTK_BOX (hbox), image, FALSE, FALSE, 0);
	gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);
	gtk_widget_show_all (hbox);

	return hbox;
}

typedef GtkPaned NemoContentPaned;
typedef GtkPanedClass NemoContentPanedClass;

G_DEFINE_TYPE (NemoContentPaned, nemo_content_paned, GTK_TYPE_PANED)

static gboolean
nemo_content_paned_draw (GtkWidget *widget, cairo_t *cr)
{
	GdkWindow *window = gtk_widget_get_window (gtk_widget_get_toplevel (widget));
	GdkWindowState square = GDK_WINDOW_STATE_MAXIMIZED |
	                        GDK_WINDOW_STATE_FULLSCREEN |
	                        GDK_WINDOW_STATE_TILED;
	const double radius = 8;
	double width = gtk_widget_get_allocated_width (widget);
	double height = gtk_widget_get_allocated_height (widget);

	GtkWidgetClass *parent = GTK_WIDGET_CLASS (nemo_content_paned_parent_class);
	gboolean result;

	if (window == NULL || (gdk_window_get_state (window) & square))
		return parent->draw (widget, cr);

	/* Leave the header bar and the window shadow to GTK. */
	cairo_save (cr);
	cairo_new_sub_path (cr);
	cairo_move_to (cr, 0, 0);
	cairo_line_to (cr, width, 0);
	cairo_arc (cr, width - radius, height - radius, radius, 0, G_PI_2);
	cairo_arc (cr, radius, height - radius, radius, G_PI_2, G_PI);
	cairo_close_path (cr);
	cairo_clip (cr);

	result = parent->draw (widget, cr);
	cairo_restore (cr);
	return result;
}

static void
nemo_content_paned_class_init (NemoContentPanedClass *klass)
{
	GTK_WIDGET_CLASS (klass)->draw = nemo_content_paned_draw;
}

static void
nemo_content_paned_init (NemoContentPaned *paned)
{
}

static cairo_surface_t *vos_mica_surface = NULL;
static gchar *vos_mica_uri = NULL;
static gint vos_mica_w = 0;
static gint vos_mica_h = 0;
static GSettings *vos_bg_settings = NULL;
static gboolean vos_mica_theme_checked = FALSE;
static gboolean vos_mica_is_found = FALSE;

static void
vos_mica_update_theme_flag (GtkSettings *settings)
{
	g_autofree gchar *theme_name = NULL;

	if (settings == NULL) {
		settings = gtk_settings_get_default ();
	}
	if (settings != NULL) {
		g_object_get (settings, "gtk-theme-name", &theme_name, NULL);
	}
	vos_mica_is_found = (g_strcmp0 (theme_name, "Found") == 0);
	vos_mica_theme_checked = TRUE;
}

static void
vos_mica_theme_notify_cb (GObject    *obj,
			  GParamSpec *pspec,
			  gpointer    user_data)
{
	(void) pspec;
	vos_mica_update_theme_flag (GTK_SETTINGS (obj));
	if (GTK_IS_WIDGET (user_data)) {
		gtk_widget_queue_draw (GTK_WIDGET (user_data));
	}
}

static void
vos_mica_invalidate_cache (void)
{
	g_clear_pointer (&vos_mica_surface, cairo_surface_destroy);
	g_clear_pointer (&vos_mica_uri, g_free);
	vos_mica_w = 0;
	vos_mica_h = 0;
}

static void
vos_mica_bg_changed_cb (GSettings  *settings,
			const char *key,
			gpointer    user_data)
{
	(void) settings;
	(void) key;
	vos_mica_invalidate_cache ();
	if (GTK_IS_WIDGET (user_data)) {
		gtk_widget_queue_draw (GTK_WIDGET (user_data));
	}
}

static void
vos_mica_box_blur_rgba (guchar *src, guchar *tmp, int w, int h, int radius)
{
	int x, y;
	gsize c;
	int div = radius * 2 + 1;

	if (w <= 0 || h <= 0 || radius <= 0) {
		return;
	}

	gsize wu = (gsize) w;

	/* Horizontal pass */
	for (y = 0; y < h; y++) {
		gsize row = (gsize) y * wu * 4;
		for (c = 0; c < 4; c++) {
			int sum = 0;
			for (int k = -radius; k <= radius; k++) {
				gsize sx = (gsize) CLAMP (k, 0, w - 1);
				sum += src[row + sx * 4 + c];
			}
			for (x = 0; x < w; x++) {
				tmp[row + (gsize) x * 4 + c] = (guchar) (sum / div);
				gsize x_out = (gsize) CLAMP (x - radius, 0, w - 1);
				gsize x_in  = (gsize) CLAMP (x + radius + 1, 0, w - 1);
				sum += src[row + x_in * 4 + c] - src[row + x_out * 4 + c];
			}
		}
	}

	/* Vertical pass */
	for (x = 0; x < w; x++) {
		gsize xu = (gsize) x;
		for (c = 0; c < 4; c++) {
			int sum = 0;
			for (int k = -radius; k <= radius; k++) {
				gsize sy = (gsize) CLAMP (k, 0, h - 1);
				sum += tmp[(sy * wu + xu) * 4 + c];
			}
			for (y = 0; y < h; y++) {
				src[((gsize) y * wu + xu) * 4 + c] = (guchar) (sum / div);
				gsize y_out = (gsize) CLAMP (y - radius, 0, h - 1);
				gsize y_in  = (gsize) CLAMP (y + radius + 1, 0, h - 1);
				sum += tmp[(y_in * wu + xu) * 4 + c] - tmp[(y_out * wu + xu) * 4 + c];
			}
		}
	}
}

static cairo_surface_t *
vos_mica_ensure_surface (gint target_w, gint target_h)
{
	g_autofree gchar *uri = NULL;
	g_autofree gchar *path = NULL;
	g_autoptr (GdkPixbuf) small_pb = NULL;
	const int bw = 200;
	const int bh = MAX (64, (int) ((double) bw * target_h / MAX (1, target_w)));

	if (vos_bg_settings == NULL) {
		GSettingsSchemaSource *src = g_settings_schema_source_get_default ();
		if (src != NULL) {
			g_autoptr (GSettingsSchema) schema = g_settings_schema_source_lookup (src, "org.cdos.desktop.background", TRUE);
			if (schema != NULL) {
				vos_bg_settings = g_settings_new_full (schema, NULL, NULL);
			}
		}
	}

	if (vos_bg_settings != NULL) {
		uri = g_settings_get_string (vos_bg_settings, "picture-uri");
	}
	if (uri == NULL || *uri == '\0') {
		uri = g_strdup ("/usr/share/backgrounds/found/default.svg");
	}

	if (vos_mica_surface != NULL &&
	    vos_mica_w == target_w &&
	    vos_mica_h == target_h &&
	    g_strcmp0 (vos_mica_uri, uri) == 0) {
		return vos_mica_surface;
	}

	vos_mica_invalidate_cache ();

	if (g_str_has_prefix (uri, "file://")) {
		path = g_filename_from_uri (uri, NULL, NULL);
	} else {
		path = g_strdup (uri);
	}

	if (path == NULL || !g_file_test (path, G_FILE_TEST_IS_REGULAR)) {
		return NULL;
	}

	/* Load preserving aspect ratio so SVGs (e.g. 16:9 default.svg on 16:10 screen)
	 * never get letterboxed with transparent black top/bottom bars by librsvg,
	 * then center-crop (cover) to match the monitor aspect ratio. */
	g_autoptr (GdkPixbuf) raw_pb = gdk_pixbuf_new_from_file_at_scale (path, bw * 2, bh * 2, TRUE, NULL);
	if (raw_pb == NULL) {
		return NULL;
	}
	{
		int rw = gdk_pixbuf_get_width (raw_pb);
		int rh = gdk_pixbuf_get_height (raw_pb);
		if (rw <= 0 || rh <= 0) {
			return NULL;
		}
		double target_aspect = (double) target_w / MAX (1, target_h);
		double src_aspect = (double) rw / rh;
		int cx = 0, cy = 0, cw = rw, ch = rh;
		if (src_aspect > target_aspect) {
			cw = MAX (1, (int) (rh * target_aspect + 0.5));
			cx = (rw - cw) / 2;
		} else if (src_aspect < target_aspect) {
			ch = MAX (1, (int) (rw / target_aspect + 0.5));
			cy = (rh - ch) / 2;
		}
		g_autoptr (GdkPixbuf) cropped = gdk_pixbuf_new_subpixbuf (raw_pb, cx, cy, cw, ch);
		small_pb = gdk_pixbuf_scale_simple (cropped, bw, bh, GDK_INTERP_BILINEAR);
		if (small_pb == NULL) {
			return NULL;
		}
	}

	if (!gdk_pixbuf_get_has_alpha (small_pb)) {
		GdkPixbuf *with_alpha = gdk_pixbuf_add_alpha (small_pb, FALSE, 0, 0, 0);
		g_object_unref (small_pb);
		small_pb = with_alpha;
	}

	int w = gdk_pixbuf_get_width (small_pb);
	int h = gdk_pixbuf_get_height (small_pb);
	if (w <= 0 || h <= 0) {
		return NULL;
	}
	int stride = gdk_pixbuf_get_rowstride (small_pb);
	guchar *pixels = gdk_pixbuf_get_pixels (small_pb);
	g_autofree guchar *buf = g_malloc ((gsize) w * h * 4);
	g_autofree guchar *tmp = g_malloc ((gsize) w * h * 4);

	for (int y = 0; y < h; y++) {
		memcpy (buf + (gsize) y * w * 4, pixels + (gsize) y * stride, (gsize) w * 4);
	}

	/* 3-pass box blur approximates a smooth ~45px Gaussian blur */
	for (int pass = 0; pass < 3; pass++) {
		vos_mica_box_blur_rgba (buf, tmp, w, h, 7);
	}

	/* Pre-bake the bright frosted white veil (0.65) into an opaque RGB24
	 * surface so dark wallpaper areas stay luminous and per-frame painting
	 * is a single fast memcpy blit. */
	cairo_surface_t *small_surf = cairo_image_surface_create (CAIRO_FORMAT_RGB24, w, h);
	guchar *dst = cairo_image_surface_get_data (small_surf);
	int dst_stride = cairo_image_surface_get_stride (small_surf);
	for (int y = 0; y < h; y++) {
		guint32 *drow = (guint32 *) (dst + (gsize) y * dst_stride);
		const guchar *srow = buf + (gsize) y * w * 4;
		for (int x = 0; x < w; x++) {
			guint32 r = (guint32) (srow[x * 4 + 0] * 0.35 + 248.0 * 0.65);
			guint32 g = (guint32) (srow[x * 4 + 1] * 0.35 + 252.0 * 0.65);
			guint32 b = (guint32) (srow[x * 4 + 2] * 0.35 + 255.0 * 0.65);
			drow[x] = (r << 16) | (g << 8) | b;
		}
	}
	cairo_surface_mark_dirty (small_surf);

	cairo_surface_t *scaled = cairo_image_surface_create (CAIRO_FORMAT_RGB24, target_w, target_h);
	cairo_t *cr = cairo_create (scaled);
	cairo_scale (cr, (double) target_w / w, (double) target_h / h);
	cairo_set_source_surface (cr, small_surf, 0, 0);
	cairo_pattern_set_extend (cairo_get_source (cr), CAIRO_EXTEND_PAD);
	cairo_pattern_set_filter (cairo_get_source (cr), CAIRO_FILTER_BILINEAR);
	cairo_set_operator (cr, CAIRO_OPERATOR_SOURCE);
	cairo_paint (cr);
	cairo_destroy (cr);
	cairo_surface_destroy (small_surf);

	vos_mica_surface = scaled;
	vos_mica_uri = g_strdup (uri);
	vos_mica_w = target_w;
	vos_mica_h = target_h;
	return vos_mica_surface;
}

static void
vos_mica_clip_rounded (cairo_t *cr, double w, double h, double r_top, double r_bot)
{
	if (r_top <= 0.0 && r_bot <= 0.0) {
		return;
	}
	cairo_new_sub_path (cr);
	cairo_arc (cr, w - r_top, r_top, r_top, -G_PI_2, 0);
	cairo_arc (cr, w - r_bot, h - r_bot, r_bot, 0, G_PI_2);
	cairo_arc (cr, r_bot, h - r_bot, r_bot, G_PI_2, G_PI);
	cairo_arc (cr, r_top, r_top, r_top, G_PI, 3.0 * G_PI_2);
	cairo_close_path (cr);
	cairo_clip (cr);
}

static gboolean
vos_mica_draw_backdrop_cb (GtkWidget *widget,
			   cairo_t   *cr,
			   gpointer   user_data)
{
	GtkWindow *win = GTK_WINDOW (user_data);
	GdkWindow *gdk_win;
	GdkDisplay *display;
	GdkMonitor *monitor;
	GdkRectangle geo;
	GtkAllocation alloc;
	gint wx = 0, wy = 0, tx = 0, ty = 0;
	gboolean is_header;
	gboolean maximized;
	double r_top, r_bot;
	cairo_surface_t *surf;

	if (NEMO_IS_WINDOW (win) && NEMO_WINDOW (win)->details->disable_chrome) {
		return FALSE;
	}

	if (!vos_mica_theme_checked) {
		vos_mica_update_theme_flag (gtk_widget_get_settings (widget));
	}
	if (!vos_mica_is_found) {
		return FALSE;
	}

	gdk_win = gtk_widget_get_window (GTK_WIDGET (win));
	if (gdk_win == NULL) {
		return FALSE;
	}

	display = gdk_window_get_display (gdk_win);
	monitor = gdk_display_get_monitor_at_window (display, gdk_win);
	if (monitor == NULL) {
		return FALSE;
	}
	gdk_monitor_get_geometry (monitor, &geo);
	gdk_window_get_origin (gdk_win, &wx, &wy);
	gtk_widget_translate_coordinates (widget, GTK_WIDGET (win), 0, 0, &tx, &ty);
	gtk_widget_get_allocation (widget, &alloc);

	maximized = (gdk_window_get_state (gdk_win) & GDK_WINDOW_STATE_MAXIMIZED) != 0;
	is_header = GTK_IS_HEADER_BAR (widget);
	r_top = (!maximized && is_header) ? 10.0 : 0.0;
	r_bot = (!maximized && !is_header) ? 10.0 : 0.0;

	surf = vos_mica_ensure_surface (geo.width, geo.height);

	cairo_save (cr);
	vos_mica_clip_rounded (cr, alloc.width, alloc.height, r_top, r_bot);
	cairo_set_operator (cr, CAIRO_OPERATOR_SOURCE);
	if (surf != NULL) {
		cairo_set_source_surface (cr, surf, -(wx + tx - geo.x), -(wy + ty - geo.y));
		cairo_pattern_set_extend (cairo_get_source (cr), CAIRO_EXTEND_PAD);
		cairo_pattern_set_filter (cairo_get_source (cr), CAIRO_FILTER_FAST);
		cairo_paint (cr);
	} else {
		cairo_set_source_rgb (cr, 0.93, 0.96, 1.0);
		cairo_paint (cr);
	}
	cairo_restore (cr);

	return FALSE;
}

typedef struct {
	GtkWidget *window;
	gint last_x;
	gint last_y;
	guint redraw_source_id;
} VosMicaDragState;

static void
vos_mica_drag_state_free (gpointer data)
{
	VosMicaDragState *st = data;
	if (st->redraw_source_id != 0) {
		g_source_remove (st->redraw_source_id);
		st->redraw_source_id = 0;
	}
	g_free (st);
}

static gboolean
vos_mica_deferred_redraw_cb (gpointer user_data)
{
	VosMicaDragState *st = user_data;
	st->redraw_source_id = 0;
	if (GTK_IS_WIDGET (st->window)) {
		gtk_widget_queue_draw (st->window);
	}
	return G_SOURCE_REMOVE;
}

static gboolean
vos_mica_configure_cb (GtkWidget         *widget,
		       GdkEventConfigure *event,
		       gpointer           user_data)
{
	VosMicaDragState *st = g_object_get_data (G_OBJECT (widget), "vos-mica-drag-state");
	(void) user_data;

	if (!vos_mica_is_found) {
		return FALSE;
	}

	if (st == NULL) {
		st = g_new0 (VosMicaDragState, 1);
		st->window = widget;
		st->last_x = event->x;
		st->last_y = event->y;
		g_object_set_data_full (G_OBJECT (widget), "vos-mica-drag-state", st, vos_mica_drag_state_free);
		return FALSE;
	}

	if (event->x == st->last_x && event->y == st->last_y) {
		return FALSE;
	}

	st->last_x = event->x;
	st->last_y = event->y;

	/* Coalesce rapid drag configure events to ~20fps so moving stays smooth even on CPU */
	if (st->redraw_source_id == 0) {
		st->redraw_source_id = g_timeout_add (48, vos_mica_deferred_redraw_cb, st);
	}
	return FALSE;
}

void
nemo_window_attach_vos_mica (GtkWindow *window,
                             GtkWidget *header,
                             GtkWidget *body)
{
	GdkScreen *screen;
	GdkVisual *visual;

	g_return_if_fail (GTK_IS_WINDOW (window));

	screen = gtk_widget_get_screen (GTK_WIDGET (window));
	visual = gdk_screen_get_rgba_visual (screen);
	if (visual != NULL && gdk_screen_is_composited (screen)) {
		gtk_widget_set_visual (GTK_WIDGET (window), visual);
	}

	vos_mica_update_theme_flag (gtk_widget_get_settings (GTK_WIDGET (window)));
	if (header != NULL) {
		g_signal_connect (header, "draw",
				  G_CALLBACK (vos_mica_draw_backdrop_cb), window);
	}
	if (body != NULL) {
		g_signal_connect (body, "draw",
				  G_CALLBACK (vos_mica_draw_backdrop_cb), window);
	}
	g_signal_connect (window, "configure-event",
			  G_CALLBACK (vos_mica_configure_cb), NULL);
}

static void
vos_header_sync_left_width (NemoWindow *window)
{
	gint grid_x = 0, holder_x = 0;
	gint target_w = 0;

	if (window->details->disable_chrome ||
	    window->details->header_left_box == NULL ||
	    window->details->toolbar_holder == NULL ||
	    window->details->content_grid == NULL) {
		return;
	}

	if (gtk_widget_get_realized (window->details->content_grid) &&
	    gtk_widget_get_realized (window->details->toolbar_holder) &&
	    gtk_widget_translate_coordinates (window->details->content_grid,
	                                      GTK_WIDGET (window), 0, 0, &grid_x, NULL) &&
	    gtk_widget_translate_coordinates (window->details->toolbar_holder,
	                                      GTK_WIDGET (window), 0, 0, &holder_x, NULL) &&
	    grid_x > holder_x + 80) {
		target_w = grid_x - holder_x;
	} else if (window->details->window_paned != NULL) {
		gint pos = gtk_paned_get_position (GTK_PANED (window->details->window_paned));
		if (pos > 80) {
			target_w = pos + 1;
		}
	}

	if (target_w > 0) {
		gint cur_w = -1;
		gtk_widget_get_size_request (window->details->header_left_box, &cur_w, NULL);
		if (cur_w != target_w) {
			gtk_widget_set_size_request (window->details->header_left_box, target_w, -1);
		}
	}
}

static void
vos_window_paned_position_notify_cb (GObject    *obj,
				     GParamSpec *pspec,
				     gpointer    user_data)
{
	(void) obj;
	(void) pspec;
	vos_header_sync_left_width (NEMO_WINDOW (user_data));
}

static void
vos_content_grid_size_allocate_cb (GtkWidget     *widget,
				   GtkAllocation *allocation,
				   gpointer       user_data)
{
	(void) widget;
	(void) allocation;
	vos_header_sync_left_width (NEMO_WINDOW (user_data));
}

static gboolean
vos_tab_bar_draw_cb (GtkWidget *widget,
		     cairo_t   *cr,
		     gpointer   user_data)
{
	NemoWindow *window = NEMO_WINDOW (user_data);
	GtkWidget *active_tab = NULL;
	gint active_index = -1;
	gint idx = 0;
	GList *children, *l;

	(void) window;
	if (!vos_mica_is_found) {
		return FALSE;
	}

	children = gtk_container_get_children (GTK_CONTAINER (widget));
	for (l = children; l != NULL; l = l->next) {
		GtkWidget *child = GTK_WIDGET (l->data);
		if (gtk_style_context_has_class (gtk_widget_get_style_context (child), "vos-header-tab")) {
			if (gtk_style_context_has_class (gtk_widget_get_style_context (child), "vos-header-tab-active")) {
				active_tab = child;
				active_index = idx;
				break;
			}
			idx++;
		}
	}
	g_list_free (children);

	if (active_tab != NULL && gtk_widget_get_visible (active_tab)) {
		gint tx = 0, ty = 0;
		gint tw = gtk_widget_get_allocated_width (active_tab);
		gint bar_h = gtk_widget_get_allocated_height (widget);
		if (tw > 16 && bar_h > 16 &&
		    gtk_widget_translate_coordinates (active_tab, widget, 0, 0, &tx, &ty)) {
			double x0 = (double) tx;
			double x1 = (double) (tx + tw);
			double y0 = MAX (6.0, (double) ty);
			double y1 = (double) bar_h;
			double r_top = MIN (12.0, (y1 - y0) * 0.45);
			double r_bot = MIN (10.0, (y1 - y0) * 0.40);

			cairo_save (cr);
			cairo_new_path (cr);
			if (active_index > 0) {
				cairo_move_to (cr, x0 - r_bot, y1);
				cairo_arc_negative (cr, x0 - r_bot, y1 - r_bot, r_bot, 0.5 * M_PI, 0.0);
			} else {
				cairo_move_to (cr, x0, y1);
			}
			cairo_line_to (cr, x0, y0 + r_top);
			cairo_arc (cr, x0 + r_top, y0 + r_top, r_top, M_PI, 1.5 * M_PI);
			cairo_line_to (cr, x1 - r_top, y0);
			cairo_arc (cr, x1 - r_top, y0 + r_top, r_top, 1.5 * M_PI, 2.0 * M_PI);
			cairo_line_to (cr, x1, y1 - r_bot);
			cairo_arc_negative (cr, x1 + r_bot, y1 - r_bot, r_bot, M_PI, 0.5 * M_PI);
			cairo_close_path (cr);

			cairo_set_source_rgba (cr, 1.0, 1.0, 1.0, 0.68);
			cairo_fill (cr);
			cairo_restore (cr);
		}
	}

	return FALSE;
}

static void
vos_header_tab_clicked_cb (GtkButton *button,
			   gpointer   user_data)
{
	NemoWindow *window = NEMO_WINDOW (user_data);
	gint page_num = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "vos-page-num"));

	if (window->details->active_pane != NULL &&
	    window->details->active_pane->notebook != NULL) {
		gtk_notebook_set_current_page (GTK_NOTEBOOK (window->details->active_pane->notebook), page_num);
		nemo_window_sync_header_tabs (window);
	}
}

static void
vos_header_tab_close_cb (GtkButton *button,
			 gpointer   user_data)
{
	NemoWindow *window = NEMO_WINDOW (user_data);
	NemoWindowSlot *slot = NEMO_WINDOW_SLOT (g_object_get_data (G_OBJECT (button), "vos-slot"));

	if (slot != NULL && window->details->active_pane != NULL) {
		nemo_window_pane_close_slot (window->details->active_pane, slot);
		nemo_window_sync_header_tabs (window);
	}
}

static void
vos_header_new_tab_clicked_cb (GtkButton *button,
			       gpointer   user_data)
{
	(void) button;
	nemo_window_new_tab (NEMO_WINDOW (user_data));
}

void
nemo_window_sync_header_tabs (NemoWindow *window)
{
	GtkNotebook *nb;
	gint n_pages, current_page, i;
	GList *children, *l;
	GtkStyleContext *win_ctx;
	GtkWidget *new_tab_btn, *plus_label;

	g_return_if_fail (NEMO_IS_WINDOW (window));

	if (window->details->disable_chrome ||
	    window->details->header_tab_bar == NULL ||
	    window->details->active_pane == NULL ||
	    window->details->active_pane->notebook == NULL) {
		return;
	}

	nb = GTK_NOTEBOOK (window->details->active_pane->notebook);
	n_pages = gtk_notebook_get_n_pages (nb);
	current_page = gtk_notebook_get_current_page (nb);
	if (current_page < 0 && n_pages > 0) {
		current_page = 0;
	}

	children = gtk_container_get_children (GTK_CONTAINER (window->details->header_tab_bar));
	for (l = children; l != NULL; l = l->next) {
		gtk_widget_destroy (GTK_WIDGET (l->data));
	}
	g_list_free (children);

	for (i = 0; i < n_pages; i++) {
		GtkWidget *page = gtk_notebook_get_nth_page (nb, i);
		NemoWindowSlot *slot = NEMO_WINDOW_SLOT (page);
		const char *title = (slot != NULL && slot->title != NULL && slot->title[0] != '\0')
			? slot->title : _("Home");
		GtkWidget *tab_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 4);
		GtkWidget *tab_btn = gtk_button_new ();
		GtkWidget *lbl = gtk_label_new (title);
		GtkStyleContext *box_ctx = gtk_widget_get_style_context (tab_box);

		gtk_style_context_add_class (box_ctx, "vos-header-tab");
		if (i == current_page) {
			gtk_style_context_add_class (box_ctx, "vos-header-tab-active");
		}
		gtk_widget_set_valign (tab_box, GTK_ALIGN_FILL);

		gtk_button_set_relief (GTK_BUTTON (tab_btn), GTK_RELIEF_NONE);
		gtk_button_set_focus_on_click (GTK_BUTTON (tab_btn), FALSE);
		gtk_style_context_add_class (gtk_widget_get_style_context (tab_btn), "vos-header-tab-button");
		gtk_label_set_ellipsize (GTK_LABEL (lbl), PANGO_ELLIPSIZE_END);
		gtk_label_set_single_line_mode (GTK_LABEL (lbl), TRUE);
		gtk_label_set_xalign (GTK_LABEL (lbl), 0.0f);
		gtk_label_set_max_width_chars (GTK_LABEL (lbl), 16);
		gtk_container_add (GTK_CONTAINER (tab_btn), lbl);
		g_object_set_data (G_OBJECT (tab_btn), "vos-page-num", GINT_TO_POINTER (i));
		g_signal_connect (tab_btn, "clicked",
				  G_CALLBACK (vos_header_tab_clicked_cb), window);
		gtk_box_pack_start (GTK_BOX (tab_box), tab_btn, TRUE, TRUE, 0);

		if (n_pages > 1) {
			GtkWidget *close_btn = gtk_button_new_with_label ("\303\227");
			gtk_button_set_relief (GTK_BUTTON (close_btn), GTK_RELIEF_NONE);
			gtk_button_set_focus_on_click (GTK_BUTTON (close_btn), FALSE);
			gtk_widget_set_valign (close_btn, GTK_ALIGN_CENTER);
			gtk_widget_set_tooltip_text (close_btn, _("Close tab"));
			gtk_style_context_add_class (gtk_widget_get_style_context (close_btn), "vos-header-tab-close");
			g_object_set_data (G_OBJECT (close_btn), "vos-slot", slot);
			g_signal_connect (close_btn, "clicked",
					  G_CALLBACK (vos_header_tab_close_cb), window);
			gtk_box_pack_end (GTK_BOX (tab_box), close_btn, FALSE, FALSE, 0);
		}

		gtk_box_pack_start (GTK_BOX (window->details->header_tab_bar), tab_box, FALSE, FALSE, 0);
	}

	new_tab_btn = gtk_button_new ();
	gtk_button_set_relief (GTK_BUTTON (new_tab_btn), GTK_RELIEF_NONE);
	gtk_button_set_focus_on_click (GTK_BUTTON (new_tab_btn), FALSE);
	gtk_widget_set_valign (new_tab_btn, GTK_ALIGN_CENTER);
	gtk_widget_set_tooltip_text (new_tab_btn, _("New Tab"));
	gtk_style_context_add_class (gtk_widget_get_style_context (new_tab_btn), "vos-new-tab-button");
	plus_label = gtk_label_new ("+");
	gtk_container_add (GTK_CONTAINER (new_tab_btn), plus_label);
	g_signal_connect (new_tab_btn, "clicked",
			  G_CALLBACK (vos_header_new_tab_clicked_cb), window);
	gtk_box_pack_start (GTK_BOX (window->details->header_tab_bar), new_tab_btn, FALSE, FALSE, 0);

	gtk_widget_show_all (window->details->header_tab_bar);

	win_ctx = gtk_widget_get_style_context (GTK_WIDGET (window));
	if (current_page == 0) {
		gtk_style_context_add_class (win_ctx, "vos-first-tab-active");
	} else {
		gtk_style_context_remove_class (win_ctx, "vos-first-tab-active");
	}

	gtk_widget_queue_draw (window->details->header_tab_bar);
}

static void
nemo_window_constructed (GObject *self)
{
	NemoWindow *window;
	GtkWidget *grid;
	GtkWidget *menu;
	GtkWidget *hpaned;
	GtkWidget *hbox;
	GtkWidget *header_bar;
	GtkWidget *toolbar_holder;
    GtkWidget *nemo_statusbar;
	NemoWindowPane *pane;
	NemoWindowSlot *slot;
	NemoApplication *application;

	window = NEMO_WINDOW (self);
	application = nemo_application_get_singleton ();

	G_OBJECT_CLASS (nemo_window_parent_class)->constructed (self);
	gtk_window_set_application (GTK_WINDOW (window), GTK_APPLICATION (application));

	if (!window->details->disable_chrome) {
		static gboolean vos_css_installed;
		GdkScreen *screen = gtk_widget_get_screen (GTK_WIDGET (window));
		GdkVisual *visual = gdk_screen_get_rgba_visual (screen);
		g_autofree gchar *theme_name = NULL;

		if (visual != NULL && gdk_screen_is_composited (screen)) {
			gtk_widget_set_visual (GTK_WIDGET (window), visual);
		}

		g_object_get (gtk_widget_get_settings (GTK_WIDGET (window)), "gtk-theme-name", &theme_name, NULL);
		if (!vos_css_installed && g_strcmp0 (theme_name, "Found") == 0) {
			g_autoptr(GtkCssProvider) css = gtk_css_provider_new ();
			if (gtk_css_provider_load_from_path (css, "/usr/share/nemo/vos-window.css", NULL)) {
				gtk_style_context_add_provider_for_screen (gtk_widget_get_screen (GTK_WIDGET (window)),
					GTK_STYLE_PROVIDER (css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 3);
				vos_css_installed = TRUE;
			}
		}
	}

	/* disable automatic menubar handling, since we show our regular
	 * menubar together with the app menu.
	 */
	gtk_application_window_set_show_menubar (GTK_APPLICATION_WINDOW (self), FALSE);

	header_bar = gtk_header_bar_new ();
	gtk_header_bar_set_show_close_button (GTK_HEADER_BAR (header_bar), TRUE);
	gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (header_bar)), "nemo-window-headerbar");
	{
		static gboolean headerbar_css_installed = FALSE;
		if (!headerbar_css_installed) {
			g_autoptr(GtkCssProvider) headerbar_css = gtk_css_provider_new ();
			gtk_css_provider_load_from_data (headerbar_css,
				"headerbar.nemo-window-headerbar {"
				"  padding-right: 6px;"
				"}"
				"headerbar.nemo-window-headerbar button.titlebutton,"
				"headerbar.nemo-window-headerbar button.titlebutton:not(.appmenu),"
				"headerbar.nemo-window-headerbar button.titlebutton.minimize,"
				"headerbar.nemo-window-headerbar button.titlebutton.maximize,"
				"headerbar.nemo-window-headerbar button.titlebutton.close {"
				"  min-width: 30px;"
				"  min-height: 30px;"
				"  padding: 0px;"
				"  margin-left: 1px;"
				"  margin-right: 1px;"
				"}",
				-1, NULL);
			gtk_style_context_add_provider_for_screen (
				gdk_screen_get_default (),
				GTK_STYLE_PROVIDER (headerbar_css),
				GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 2);
			headerbar_css_installed = TRUE;
		}
	}
	gtk_window_set_titlebar (GTK_WINDOW (window), header_bar);
	gtk_widget_show (header_bar);

	if (!window->details->disable_chrome) {
		GtkSettings *gtk_settings = gtk_widget_get_settings (GTK_WIDGET (window));
		vos_mica_update_theme_flag (gtk_settings);
		if (gtk_settings != NULL) {
			g_signal_connect_object (gtk_settings, "notify::gtk-theme-name",
						 G_CALLBACK (vos_mica_theme_notify_cb), window, 0);
		}
		g_signal_connect (header_bar, "draw",
				  G_CALLBACK (vos_mica_draw_backdrop_cb), window);
		g_signal_connect (window, "configure-event",
				  G_CALLBACK (vos_mica_configure_cb), NULL);
		if (vos_bg_settings == NULL) {
			vos_mica_ensure_surface (1280, 800);
		}
		if (vos_bg_settings != NULL) {
			g_signal_connect_object (vos_bg_settings, "changed::picture-uri",
						 G_CALLBACK (vos_mica_bg_changed_cb), window, 0);
		}
	}

	/* Set up the toolbar place holder */
	toolbar_holder = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

	g_object_set (toolbar_holder, 
					"expand", TRUE,
					NULL);
	gtk_header_bar_set_custom_title (GTK_HEADER_BAR (header_bar), toolbar_holder);

	gtk_widget_show (toolbar_holder);

    g_signal_connect_object (toolbar_holder, "button-press-event",
                             G_CALLBACK (on_button_press_callback), window, 0);

	window->details->toolbar_holder = toolbar_holder;

	window->details->header_left_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
	gtk_style_context_add_class (gtk_widget_get_style_context (window->details->header_left_box), "vos-header-left-box");
	gtk_widget_set_valign (window->details->header_left_box, GTK_ALIGN_CENTER);
	hbox = create_imagetext_hbox (_("File Manager"),"system-file-manager");
	gtk_box_pack_start (GTK_BOX (window->details->header_left_box), hbox, FALSE, FALSE, 0);
	gtk_box_pack_start (GTK_BOX (window->details->toolbar_holder), window->details->header_left_box, FALSE, FALSE, 0);
	gtk_widget_show_all (window->details->header_left_box);

	if (!window->details->disable_chrome) {
		window->details->header_tab_bar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
		gtk_style_context_add_class (gtk_widget_get_style_context (window->details->header_tab_bar), "vos-header-tab-bar");
		gtk_widget_set_valign (window->details->header_tab_bar, GTK_ALIGN_FILL);
		gtk_widget_set_halign (window->details->header_tab_bar, GTK_ALIGN_START);
		g_signal_connect (window->details->header_tab_bar, "draw",
				  G_CALLBACK (vos_tab_bar_draw_cb), window);
		gtk_box_pack_start (GTK_BOX (window->details->toolbar_holder), window->details->header_tab_bar, FALSE, FALSE, 0);
		gtk_widget_show (window->details->header_tab_bar);
	}

	window->details->window_paned = window->details->disable_chrome
		? gtk_paned_new (GTK_ORIENTATION_HORIZONTAL)
		: g_object_new (nemo_content_paned_get_type (),
		                "orientation", GTK_ORIENTATION_HORIZONTAL, NULL);
	gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (window->details->window_paned)), "nemo-window-paned");
	gtk_widget_set_hexpand (window->details->window_paned, TRUE);
	gtk_widget_set_vexpand (window->details->window_paned, TRUE);
	gtk_container_add (GTK_CONTAINER (window), window->details->window_paned);
	gtk_widget_show (window->details->window_paned);

	if (!window->details->disable_chrome) {
		g_signal_connect (window->details->window_paned, "draw",
				  G_CALLBACK (vos_mica_draw_backdrop_cb), window);
		g_signal_connect (window->details->window_paned, "notify::position",
				  G_CALLBACK (vos_window_paned_position_notify_cb), window);
	}

	grid = gtk_grid_new ();
	window->details->content_grid = grid;
	gtk_orientable_set_orientation (GTK_ORIENTABLE (grid), GTK_ORIENTATION_VERTICAL);
	gtk_widget_show (grid);
	gtk_paned_pack2 (GTK_PANED (window->details->window_paned), grid,
			 TRUE, FALSE);
	if (!window->details->disable_chrome) {
		g_signal_connect (grid, "size-allocate",
				  G_CALLBACK (vos_content_grid_size_allocate_cb), window);
	}

	/* Statusbar is packed in the subclasses */

	nemo_window_initialize_menus (window);
	nemo_window_initialize_actions (window);

	menu = gtk_ui_manager_get_widget (window->details->ui_manager, "/MenuBar");
	window->details->menubar = menu;

    gtk_widget_set_can_focus (menu, TRUE);
	gtk_widget_set_hexpand (menu, TRUE);

    g_signal_connect_object (menu,
                             "focus-out-event",
                             G_CALLBACK (on_menu_focus_out),
                             window,
                             0);

	if (g_settings_get_boolean (nemo_window_state, NEMO_WINDOW_STATE_START_WITH_MENU_BAR)){
		gtk_widget_show (menu);
	} else {
		gtk_widget_hide (menu);
	}

    g_settings_bind_with_mapping (nemo_window_state,
                      NEMO_WINDOW_STATE_START_WITH_MENU_BAR,
                      window->details->menubar,
                      "visible",
                      G_SETTINGS_BIND_GET,
                      nemo_window_disable_chrome_mapping, NULL,
                      window, NULL);

	// gtk_container_add (GTK_CONTAINER (grid), menu);

	/* Register to menu provider extension signal managing menu updates */
	g_signal_connect_object (nemo_signaller_get_current (), "popup_menu_changed",
			 G_CALLBACK (nemo_window_load_extension_menus), window, G_CONNECT_SWAPPED);

	window->details->content_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add (GTK_CONTAINER (grid), window->details->content_box);
	g_object_set (window->details->content_box, 
				"expand", TRUE,
				NULL);
	gtk_widget_show (window->details->content_box);

	hpaned = gtk_paned_new (GTK_ORIENTATION_HORIZONTAL);
	gtk_box_pack_start (GTK_BOX (window->details->content_box), hpaned, TRUE, TRUE, 0);
	gtk_widget_show (hpaned);
	window->details->split_view_hpane = hpaned;
	gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (window->details->split_view_hpane)), "nemo-content-hpaned");

	pane = nemo_window_pane_new (window);
	window->details->panes = g_list_prepend (window->details->panes, pane);

	gtk_paned_pack1 (GTK_PANED (hpaned), GTK_WIDGET (pane), TRUE, FALSE);

    nemo_statusbar = nemo_status_bar_new (window);
    window->details->nemo_status_bar = nemo_statusbar;

    GtkWidget *eb;

    eb = gtk_event_box_new ();
    gtk_container_add (GTK_CONTAINER (eb), nemo_statusbar);
    gtk_container_add (GTK_CONTAINER (grid), eb);
    gtk_widget_show (eb);

    window->details->statusbar = nemo_status_bar_get_real_statusbar (NEMO_STATUS_BAR (nemo_statusbar));
    window->details->help_message_cid = gtk_statusbar_get_context_id (GTK_STATUSBAR (window->details->statusbar),
                                                                      "help_message");

    gtk_widget_add_events (GTK_WIDGET (eb), GDK_BUTTON_PRESS_MASK);

    g_signal_connect_object (GTK_WIDGET (eb), "button-press-event",
                             G_CALLBACK (on_button_press_callback), window, 0);

    g_settings_bind_with_mapping (nemo_window_state,
                      NEMO_WINDOW_STATE_START_WITH_STATUS_BAR,
                      window->details->nemo_status_bar,
                      "visible",
                      G_SETTINGS_BIND_DEFAULT,
                      nemo_window_disable_chrome_mapping, NULL,
                      window, NULL);

	/* this has to be done after the location bar has been set up,
	 * but before menu stuff is being called */
	nemo_window_set_active_pane (window, pane);

	side_pane_id_changed (window);

	nemo_window_initialize_bookmarks_menu (window);
	nemo_window_set_initial_window_geometry (window);

	slot = nemo_window_pane_open_slot (window->details->active_pane, 0);
	nemo_window_set_active_slot (window, slot);

    if (g_settings_get_boolean (nemo_preferences, NEMO_PREFERENCES_START_WITH_DUAL_PANE) &&
        !window->details->disable_chrome)
        nemo_window_split_view_on (window);

    g_signal_connect_swapped (GTK_WINDOW (window),
                              "notify::scale-factor",
                              G_CALLBACK (nemo_window_reload),
                              window);
}

static void
nemo_window_set_property (GObject *object,
			      guint arg_id,
			      const GValue *value,
			      GParamSpec *pspec)
{
	NemoWindow *window;

	window = NEMO_WINDOW (object);

	switch (arg_id) {
	case PROP_DISABLE_CHROME:
		window->details->disable_chrome = g_value_get_boolean (value);
		break;
    case PROP_SIDEBAR_VIEW_TYPE:
        window->details->sidebar_id = g_strdup (g_value_get_string (value));
        break;
    case PROP_SHOW_SIDEBAR:
        nemo_window_set_show_sidebar (window, g_value_get_boolean (value));
        break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, arg_id, pspec);
		break;
	}
}

static void
nemo_window_get_property (GObject *object,
			      guint arg_id,
			      GValue *value,
			      GParamSpec *pspec)
{
	NemoWindow *window;

	window = NEMO_WINDOW (object);

	switch (arg_id) {
        case PROP_DISABLE_CHROME:
            g_value_set_boolean (value, window->details->disable_chrome);
            break;
        case PROP_SIDEBAR_VIEW_TYPE:
            g_value_set_string (value, window->details->sidebar_id);
            break;
        case PROP_SHOW_SIDEBAR:
            g_value_set_boolean (value, window->details->show_sidebar);
            break;
        default:
        	g_assert_not_reached ();
        	break;
	}
}

static void
destroy_panes_foreach (gpointer data,
		       gpointer user_data)
{
	NemoWindowPane *pane = data;
	NemoWindow *window = user_data;

	nemo_window_close_pane (window, pane);
}

static void
nemo_window_destroy (GtkWidget *object)
{
	NemoWindow *window;
	GList *panes_copy;

	window = NEMO_WINDOW (object);

	DEBUG ("Destroying window");

	/* close the sidebar first */
	nemo_window_tear_down_sidebar (window);

	/* close all panes safely */
	panes_copy = g_list_copy (window->details->panes);
	g_list_foreach (panes_copy, (GFunc) destroy_panes_foreach, window);
	g_list_free (panes_copy);

	/* the panes list should now be empty */
	g_assert (window->details->panes == NULL);
	g_assert (window->details->active_pane == NULL);

	GTK_WIDGET_CLASS (nemo_window_parent_class)->destroy (object);
}

static void
nemo_window_finalize (GObject *object)
{
	NemoWindow *window;

	window = NEMO_WINDOW (object);

	if (window->details->sidebar_width_handler_id != 0) {
		g_source_remove (window->details->sidebar_width_handler_id);
		window->details->sidebar_width_handler_id = 0;
	}

    g_signal_handlers_disconnect_by_func (nemo_preferences,
                                          nemo_window_sync_thumbnail_action,
                                          window);

    clear_menu_hide_delay (window);

	nemo_window_finalize_menus (window);

	g_clear_object (&window->details->nav_state);

	g_clear_object (&window->details->ui_manager);

	g_free (window->details->sidebar_id);

	/* nemo_window_close() should have run */
	g_assert (window->details->panes == NULL);

	G_OBJECT_CLASS (nemo_window_parent_class)->finalize (object);
}

void
nemo_window_view_visible (NemoWindow *window,
			      NemoView *view)
{
	NemoWindowSlot *slot;
	NemoWindowPane *pane;
	GList *l, *walk;

	g_return_if_fail (NEMO_IS_WINDOW (window));

	slot = nemo_window_get_slot_for_view (window, view);

	if (slot->visible) {
		return;
	}

	slot->visible = TRUE;
	pane = slot->pane;

	if (gtk_widget_get_visible (GTK_WIDGET (pane))) {
		return;
	}

	/* Look for other non-visible slots */
	for (l = pane->slots; l != NULL; l = l->next) {
		slot = l->data;

		if (!slot->visible) {
			return;
		}
	}

	/* None, this pane is visible */
	gtk_widget_show (GTK_WIDGET (pane));

	/* Look for other non-visible panes */
	for (walk = window->details->panes; walk; walk = walk->next) {
		pane = walk->data;

		if (!gtk_widget_get_visible (GTK_WIDGET (pane))) {
			return;
		}

		for (l = pane->slots; l != NULL; l = l->next) {
			slot = l->data;

			nemo_window_slot_update_title (slot);
			nemo_window_slot_update_icon (slot);
		}
	}

	nemo_window_pane_grab_focus (window->details->active_pane);

	/* All slots and panes visible, show window */
	gtk_widget_show (GTK_WIDGET (window));
}

static gboolean
nemo_window_is_desktop (NemoWindow *window)
{
    return window->details->disable_chrome;
}

static void
nemo_window_save_geometry (NemoWindow *window)
{
	char *geometry_string;
	gboolean is_maximized;

	g_assert (NEMO_IS_WINDOW (window));

	if (gtk_widget_get_window (GTK_WIDGET (window)) && !nemo_window_is_desktop (window)) {
		geometry_string = eel_gtk_window_get_geometry_string (GTK_WINDOW (window));
		is_maximized = gdk_window_get_state (gtk_widget_get_window (GTK_WIDGET (window)))
				& GDK_WINDOW_STATE_MAXIMIZED;

		if (!is_maximized) {
			g_settings_set_string
				(nemo_window_state, NEMO_WINDOW_STATE_GEOMETRY,
				 geometry_string);
		}
		g_free (geometry_string);

		g_settings_set_boolean
			(nemo_window_state, NEMO_WINDOW_STATE_MAXIMIZED,
			 is_maximized);
	}
}

void
nemo_window_close (NemoWindow *window)
{
	NEMO_WINDOW_CLASS (G_OBJECT_GET_CLASS (window))->close (window);
}

void
nemo_window_close_pane (NemoWindow *window,
			    NemoWindowPane *pane)
{
	g_assert (NEMO_IS_WINDOW_PANE (pane));

	while (pane->slots != NULL) {
		NemoWindowSlot *slot = pane->slots->data;

		nemo_window_pane_remove_slot_unsafe (pane, slot);
	}

	/* If the pane was active, set it to NULL. The caller is responsible
	 * for setting a new active pane with nemo_window_set_active_pane()
	 * if it wants to continue using the window. */
	if (window->details->active_pane == pane) {
		window->details->active_pane = NULL;
	}

	/* Detach the toolbar from any slot before destroying the pane. */
	nemo_window_pane_attach_toolbar_to_slot (pane, NULL);

	window->details->panes = g_list_remove (window->details->panes, pane);

	gtk_widget_destroy (GTK_WIDGET (pane));
}

NemoWindowPane*
nemo_window_get_active_pane (NemoWindow *window)
{
	g_assert (NEMO_IS_WINDOW (window));
	return window->details->active_pane;
}

static void
real_set_active_pane (NemoWindow *window, NemoWindowPane *new_pane)
{
	/* make old pane inactive, and new one active.
	 * Currently active pane may be NULL (after init). */
	if (window->details->active_pane &&
	    window->details->active_pane != new_pane) {
		nemo_window_pane_set_active (window->details->active_pane, FALSE);
	}
	nemo_window_pane_set_active (new_pane, TRUE);

	window->details->active_pane = new_pane;
}

/* Make the given pane the active pane of its associated window. This
 * always implies making the containing active slot the active slot of
 * the window. */
void
nemo_window_set_active_pane (NemoWindow *window,
				 NemoWindowPane *new_pane)
{
	g_assert (NEMO_IS_WINDOW_PANE (new_pane));

	DEBUG ("Setting new pane %p as active", new_pane);

	if (new_pane->active_slot) {
		nemo_window_set_active_slot (window, new_pane->active_slot);
	} else if (new_pane != window->details->active_pane) {
		real_set_active_pane (window, new_pane);
	}
}

/* Make both, the given slot the active slot and its corresponding
 * pane the active pane of the associated window.
 * new_slot may be NULL. */
void
nemo_window_set_active_slot (NemoWindow *window, NemoWindowSlot *new_slot)
{
	NemoWindowSlot *old_slot;
	g_assert (NEMO_IS_WINDOW (window));

	DEBUG ("Setting new slot %p as active", new_slot);

	if (new_slot) {
		g_assert ((window == nemo_window_slot_get_window (new_slot)));
		g_assert (NEMO_IS_WINDOW_PANE (new_slot->pane));
		g_assert (g_list_find (new_slot->pane->slots, new_slot) != NULL);
	}

	old_slot = nemo_window_get_active_slot (window);

	if (old_slot == new_slot) {
		return;
	}

	/* make old slot inactive if it exists (may be NULL after init, for example) */
	if (old_slot != NULL) {
		/* inform window */
		if (old_slot->content_view != NULL) {
			nemo_window_disconnect_content_view (window, old_slot->content_view);
		}
		gtk_widget_hide (GTK_WIDGET (old_slot->pane->tool_bar));
		/* inform slot & view */
		g_signal_emit_by_name (old_slot, "inactive");
	}

	/* deal with panes */
	if (new_slot &&
	    new_slot->pane != window->details->active_pane) {
		real_set_active_pane (window, new_slot->pane);
	}

	window->details->active_pane->active_slot = new_slot;

	/* make new slot active, if it exists */
	if (new_slot) {
		/* inform sidebar panels */
                nemo_window_report_location_change (window);
		/* TODO decide whether "selection-changed" should be emitted */

		if (new_slot->content_view != NULL) {
                        /* inform window */
                        nemo_window_connect_content_view (window, new_slot->content_view);
                }

		// Attach and show active toolbar inside the active slot below tabs
		nemo_window_pane_attach_toolbar_to_slot (new_slot->pane, new_slot);

		gboolean show_toolbar;
		show_toolbar = g_settings_get_boolean (nemo_window_state, NEMO_WINDOW_STATE_START_WITH_TOOLBAR);

		if ( show_toolbar) {
			gtk_widget_show (GTK_WIDGET (new_slot->pane->tool_bar));
		}

		/* inform slot & view */
                g_signal_emit_by_name (new_slot, "active");
	}

	nemo_window_sync_header_tabs (window);
}

static void
nemo_window_realize (GtkWidget *widget)
{
	GTK_WIDGET_CLASS (nemo_window_parent_class)->realize (widget);
	update_cursor (NEMO_WINDOW (widget));
}

static void
toggle_menubar (NemoWindow *window, gint action)
{
    GtkWidget *menu;
    gboolean default_visible;

    default_visible = g_settings_get_boolean (nemo_window_state,
                                              NEMO_WINDOW_STATE_START_WITH_MENU_BAR);

    if (default_visible || window->details->disable_chrome) {
        return;
    }

    menu = window->details->menubar;

    if (action == MENU_TOGGLE) {
        action = gtk_widget_get_visible (menu) ? MENU_HIDE : MENU_SHOW;
    }

    if (action == MENU_HIDE) {
        gtk_widget_hide (menu);
    } else {
        gtk_widget_show (menu);

        /* When the menu is normally hidden, have an activation of it trigger a key grab.
         * For keyboard users, this is a natural progression, that they will type a mnemonic
         * next to open a menu.  Any loss of focus or click elsewhere will re-hide the menu
         * and cancel focus.
         */
        gtk_widget_grab_focus (menu);
        gtk_window_set_mnemonics_visible (GTK_WINDOW (window), TRUE);
    }

    return;
}

static gboolean
is_alt_key_event (GdkEventKey *event)
{
    GdkModifierType nominal_state;
    gboolean state_ok;

    nominal_state = event->state & gtk_accelerator_get_default_mod_mask();

    /* A key press of alt will show just the alt keyval (GDK_KEY_Alt_L/R).  A key release
     * of a single modifier is always modified by itself.  So a valid press state is 0 and
     * a valid release state is GDK_MOD1_MASK (alt modifier).
     */
    state_ok = (event->type == GDK_KEY_PRESS && nominal_state == 0) ||
               (event->type == GDK_KEY_RELEASE && nominal_state == GDK_MOD1_MASK);

    if (state_ok && (event->keyval == GDK_KEY_Alt_L || event->keyval == GDK_KEY_Alt_R)) {
        return TRUE;
    }

    return FALSE;
}

static gboolean
nemo_window_key_press_event (GtkWidget *widget,
				 GdkEventKey *event)
{
	NemoWindow *window;
	NemoWindowSlot *active_slot;
	NemoView *view;
	GtkWidget *focus_widget;
	size_t i;

	window = NEMO_WINDOW (widget);

	active_slot = nemo_window_get_active_slot (window);
	view = active_slot->content_view;

      /**
       * Disable the GTK Emoji Chooser
       */
      if ((event->keyval == GDK_KEY_semicolon || event->keyval == GDK_KEY_period) && (event->state & GDK_CONTROL_MASK)) {
          return FALSE;
      }

	if (view != NULL && nemo_view_get_is_renaming (view)) {
		/* if we're renaming, just forward the event to the
		 * focused widget and return. We don't want to process the window
		 * accelerator bindings, as they might conflict with the
		 * editable widget bindings.
		 */
		if (gtk_window_propagate_key_event (GTK_WINDOW (window), event)) {
			return TRUE;
		}

               /* Do not allow for other accelerator bindings to fire off while
                *  renaming is in progress
                */
               return FALSE;
	}

	focus_widget = gtk_window_get_focus (GTK_WINDOW (window));
	if (view != NULL && focus_widget != NULL &&
	    GTK_IS_EDITABLE (focus_widget)) {
		/* if we have input focus on a GtkEditable (e.g. a GtkEntry), forward
		 * the event to it before activating accelerator bindings too.
		 */
		if (gtk_window_propagate_key_event (GTK_WINDOW (window), event)) {
			return TRUE;
		}
	}

	for (i = 0; i < G_N_ELEMENTS (extra_window_keybindings); i++) {
		if (extra_window_keybindings[i].keyval == event->keyval) {
			const GList *action_groups;
			GtkAction *action;

			action = NULL;

			action_groups = gtk_ui_manager_get_action_groups (window->details->ui_manager);
			while (action_groups != NULL && action == NULL) {
				action = gtk_action_group_get_action (action_groups->data, extra_window_keybindings[i].action);
				action_groups = action_groups->next;
			}

			g_assert (action != NULL);
			if (gtk_action_is_sensitive (action)) {
				gtk_action_activate (action);
				return TRUE;
			}

			break;
		}
	}

    /* An alt key press by itself will always hide the menu if it's visible.  We set a flag
     * to skip the subsequent release, otherwise we'll show the menu again.
     *
     * When alt is pressed and the menu is NOT visible, we flag that on release we'll show the
     * menu.  If any other keys are pressed between alt being pressed and released, we clear that
     * flag, because it was more than likely part of some other shortcut, and otherwise, depending
     * on the order the keys are released, if the alt key is last to be released, we don't want to
     * show the menu, as that was not the original intent.
     */

    if (is_alt_key_event (event)) {
        if (gtk_widget_get_visible (window->details->menubar)) {
            toggle_menubar (window, MENU_HIDE);
            window->details->menu_skip_release = TRUE;
        } else {
            window->details->menu_show_queued = TRUE;
        }
    } else {
        window->details->menu_show_queued = FALSE;
    }

	return GTK_WIDGET_CLASS (nemo_window_parent_class)->key_press_event (widget, event);
}

static gboolean
nemo_window_key_release_event (GtkWidget *widget,
                             GdkEventKey *event)
{
    NemoWindow *window = NEMO_WINDOW (widget);

    /* Conditions to show the menu via the alt key is that it must have been pressed and
     * released without any other key events in between, and we must not have hidden the
     * menu on the alt key press event.  Show we check both flags here, for opposing states.
     */

    if (is_alt_key_event (event)) {
        if (!window->details->menu_skip_release && window->details->menu_show_queued) {
            toggle_menubar (window, MENU_SHOW);
        }
    }

    window->details->menu_skip_release = FALSE;
    window->details->menu_show_queued = FALSE;

    return GTK_WIDGET_CLASS (nemo_window_parent_class)->key_release_event (widget, event);
}

/*
 * Main API
 */

static void
sync_view_type_callback (NemoFile *file,
                         gpointer callback_data)
{
    NemoWindow *window;
    NemoWindowSlot *slot;

    slot = callback_data;
    window = nemo_window_slot_get_window (slot);

    if (slot == nemo_window_get_active_slot (window)) {
        NemoWindowPane *pane;
        const gchar *view_id;

        if (slot->content_view == NULL) {
            return;
        }

        pane = nemo_window_get_active_pane(window);
        view_id = nemo_window_slot_get_content_view_id (slot);

        if (g_strcmp0 (view_id, NEMO_INDEX_VIEW_ICON_ID) == 0){
            view_id = NEMO_ICON_VIEW_ID;
        }
        if (g_strcmp0 (view_id, NEMO_INDEX_VIEW_COMPACT_ID) == 0){
            view_id = FM_COMPACT_VIEW_ID;
        }
        if (g_strcmp0 (view_id, NEMO_INDEX_VIEW_LIST_ID) == 0){
            view_id = NEMO_LIST_VIEW_ID;
        }

        toolbar_set_view_button (action_for_view_id (view_id, window), pane);
        menu_set_view_selection (action_for_view_id (view_id, window), window);
    }
}

static void
cancel_sync_view_type_callback (NemoWindowSlot *slot)
{
	nemo_file_cancel_call_when_ready (slot->viewed_file,
					      sync_view_type_callback,
					      slot);
}

void
nemo_window_sync_view_type (NemoWindow *window)
{
    NemoWindowSlot *slot;
    NemoFileAttributes attributes;

    g_return_if_fail (NEMO_IS_WINDOW (window));

    attributes = nemo_mime_actions_get_required_file_attributes ();

    slot = nemo_window_get_active_slot (window);

    cancel_sync_view_type_callback (slot);
    nemo_file_call_when_ready (slot->viewed_file,
                               attributes,
                               sync_view_type_callback,
                               slot);
}

void
nemo_window_sync_menu_bar (NemoWindow *window)
{
    GtkWidget *menu = window->details->menubar;

    if (g_settings_get_boolean (nemo_window_state, NEMO_WINDOW_STATE_START_WITH_MENU_BAR) &&
                                !window->details->disable_chrome) {
        gtk_widget_show (menu);
    } else {
        gtk_widget_hide (menu);
    }
}

void
nemo_window_sync_up_button (NemoWindow *window)
{
	GtkAction *action;
	GtkActionGroup *action_group;
	NemoWindowSlot *slot;
	gboolean allowed;
	GFile *parent;

	slot = nemo_window_get_active_slot (window);

	allowed = FALSE;
	if (slot->location != NULL) {
		parent = g_file_get_parent (slot->location);
		allowed = parent != NULL;

		g_clear_object (&parent);
	}

	action_group = nemo_window_get_main_action_group (window);

	action = gtk_action_group_get_action (action_group,
					      NEMO_ACTION_UP);
	gtk_action_set_sensitive (action, allowed);
	action = gtk_action_group_get_action (action_group,
					      NEMO_ACTION_UP_ACCEL);
	gtk_action_set_sensitive (action, allowed);
}

void
nemo_window_sync_title (NemoWindow *window,
			    NemoWindowSlot *slot)
{
	NemoWindowPane *pane;
	NemoNotebook *notebook;
	char *full_title;
	char *window_title;

	if (NEMO_WINDOW_CLASS (G_OBJECT_GET_CLASS (window))->sync_title != NULL) {
		NEMO_WINDOW_CLASS (G_OBJECT_GET_CLASS (window))->sync_title (window, slot);

		return;
	}

	if (slot == nemo_window_get_active_slot (window)) {
		/* if spatial mode is default, we keep "File Browser" in the window title
		 * to recognize browser windows. Otherwise, we default to the directory name.
		 */
		if (!g_settings_get_boolean (nemo_preferences, NEMO_PREFERENCES_ALWAYS_USE_BROWSER)) {
			full_title = g_strdup_printf (_("%s - File Browser"), slot->title);
			window_title = eel_str_middle_truncate (full_title, MAX_TITLE_LENGTH);
			g_free (full_title);
		} else {
			window_title = eel_str_middle_truncate (slot->title, MAX_TITLE_LENGTH);
		}

		gtk_window_set_title (GTK_WINDOW (window), window_title);
		g_free (window_title);
	}

	pane = slot->pane;
	notebook = NEMO_NOTEBOOK (pane->notebook);
	nemo_notebook_sync_tab_label (notebook, slot);
}

void
nemo_window_sync_zoom_widgets (NemoWindow *window)
{
	NemoWindowSlot *slot;
	NemoView *view;
	GtkActionGroup *action_group;
	GtkAction *action;
	gboolean supports_zooming;
	gboolean can_zoom, can_zoom_in, can_zoom_out;
	NemoZoomLevel zoom_level;

	slot = nemo_window_get_active_slot (window);
	view = slot->content_view;

	if (view != NULL) {
		supports_zooming = nemo_view_supports_zooming (view);
		zoom_level = nemo_view_get_zoom_level (view);
		can_zoom = supports_zooming &&
			   zoom_level >= NEMO_ZOOM_LEVEL_SMALLEST &&
			   zoom_level <= NEMO_ZOOM_LEVEL_LARGEST;
		can_zoom_in = can_zoom && nemo_view_can_zoom_in (view);
		can_zoom_out = can_zoom && nemo_view_can_zoom_out (view);
	} else {
		supports_zooming = FALSE;
		can_zoom = FALSE;
		can_zoom_in = FALSE;
		can_zoom_out = FALSE;
	}

	action_group = nemo_window_get_main_action_group (window);

	action = gtk_action_group_get_action (action_group,
					      NEMO_ACTION_ZOOM_IN);
	gtk_action_set_visible (action, supports_zooming);
	gtk_action_set_sensitive (action, can_zoom_in);

	action = gtk_action_group_get_action (action_group,
					      NEMO_ACTION_ZOOM_OUT);
	gtk_action_set_visible (action, supports_zooming);
	gtk_action_set_sensitive (action, can_zoom_out);

	action = gtk_action_group_get_action (action_group,
					      NEMO_ACTION_ZOOM_NORMAL);
	gtk_action_set_visible (action, supports_zooming);
	gtk_action_set_sensitive (action, can_zoom);

    nemo_status_bar_sync_zoom_widgets (NEMO_STATUS_BAR (window->details->nemo_status_bar));
}

void
nemo_window_sync_bookmark_action (NemoWindow *window)
{
    NemoWindowSlot *slot;
    GFile *location;
    GtkAction *action;
    gchar *uri;
    slot = nemo_window_get_active_slot (window);
    location = nemo_window_slot_get_location (slot);

    if (!location) {
        return;
    }

    uri = g_file_get_uri (location);

    action = gtk_action_group_get_action (nemo_window_get_main_action_group (window),
                                          NEMO_ACTION_ADD_BOOKMARK);

    gtk_action_set_sensitive (action, !eel_uri_is_search (uri));

    g_free (uri);
    g_object_unref (location);
}

void
sync_thumbnail_action_callback (NemoFile *file,
                       gpointer callback_data)
{
    NemoWindow *window;
    NemoWindowSlot *slot;

    slot = callback_data;
    window = nemo_window_slot_get_window (slot);

    if (slot == nemo_window_get_active_slot (window)) {
        NemoWindowPane *pane;
        gboolean show_thumbnails;

        pane = nemo_window_get_active_pane(window);
        show_thumbnails = nemo_file_should_show_thumbnail (file);

        toolbar_set_show_thumbnails_button (show_thumbnails, pane);
        menu_set_show_thumbnails_action (show_thumbnails, window);
    }
}

static void
cancel_sync_show_thumbnail_callback (NemoWindowSlot *slot)
{
	nemo_file_cancel_call_when_ready (slot->viewed_file,
					      sync_thumbnail_action_callback,
					      slot);
}

void
nemo_window_sync_thumbnail_action (NemoWindow *window)
{
    NemoWindowSlot *slot;
    NemoFileAttributes attributes;

    g_return_if_fail (NEMO_IS_WINDOW (window));

    attributes = nemo_mime_actions_get_required_file_attributes ();

    slot = nemo_window_get_active_slot (window);

    cancel_sync_show_thumbnail_callback (slot);
    nemo_file_call_when_ready (slot->viewed_file,
                               attributes,
                               sync_thumbnail_action_callback,
                               slot);
}

static void
zoom_level_changed_callback (NemoView *view,
                             NemoWindow *window)
{
	g_assert (NEMO_IS_WINDOW (window));

	/* This is called each time the component in
	 * the active slot successfully completed
	 * a zooming operation.
	 */
	nemo_window_sync_zoom_widgets (window);
}

/* These are called
 *   A) when switching the view within the active slot
 *   B) when switching the active slot
 *   C) when closing the active slot (disconnect)
*/
void
nemo_window_connect_content_view (NemoWindow *window,
				      NemoView *view)
{
	NemoWindowSlot *slot;

	g_assert (NEMO_IS_WINDOW (window));
	g_assert (NEMO_IS_VIEW (view));

	slot = nemo_window_get_slot_for_view (window, view);

	if (slot != nemo_window_get_active_slot (window)) {
		return;
	}

	g_signal_connect (view, "zoom-level-changed",
			  G_CALLBACK (zoom_level_changed_callback),
			  window);

    /* Update displayed the selected view type in the toolbar and menu. */
    if (slot->pending_location == NULL) {
        nemo_window_sync_view_type (window);
    }

	nemo_view_grab_focus (view);
}

void
nemo_window_disconnect_content_view (NemoWindow *window,
					 NemoView *view)
{
	NemoWindowSlot *slot;

	g_assert (NEMO_IS_WINDOW (window));
	g_assert (NEMO_IS_VIEW (view));

	slot = nemo_window_get_slot_for_view (window, view);

	if (slot != nemo_window_get_active_slot (window)) {
		return;
	}

	g_signal_handlers_disconnect_by_func (view, G_CALLBACK (zoom_level_changed_callback), window);
}

/**
 * nemo_window_show:
 * @widget:	GtkWidget
 *
 * Call parent and then show/hide window items
 * base on user prefs.
 */
static void
nemo_window_show (GtkWidget *widget)
{
	NemoWindow *window;

	window = NEMO_WINDOW (widget);

    window->details->sidebar_id = g_settings_get_string (nemo_window_state,
                                                         NEMO_WINDOW_STATE_SIDE_PANE_VIEW);

	if (g_settings_get_boolean (nemo_window_state, NEMO_WINDOW_STATE_START_WITH_SIDEBAR)) {
		nemo_window_show_sidebar (window);
	} else {
		nemo_window_hide_sidebar (window);
	}

	GTK_WIDGET_CLASS (nemo_window_parent_class)->show (widget);

	gtk_ui_manager_ensure_update (window->details->ui_manager);
}

GtkUIManager *
nemo_window_get_ui_manager (NemoWindow *window)
{
	g_return_val_if_fail (NEMO_IS_WINDOW (window), NULL);

	return window->details->ui_manager;
}

GtkActionGroup *
nemo_window_get_main_action_group (NemoWindow *window)
{
	g_return_val_if_fail (NEMO_IS_WINDOW (window), NULL);

	return window->details->main_action_group;
}

NemoNavigationState *
nemo_window_get_navigation_state (NemoWindow *window)
{
	g_return_val_if_fail (NEMO_IS_WINDOW (window), NULL);

	return window->details->nav_state;
}

NemoWindowPane *
nemo_window_get_next_pane (NemoWindow *window)
{
       NemoWindowPane *next_pane;
       GList *node;

       /* return NULL if there is only one pane */
       if (!window->details->panes || !window->details->panes->next) {
	       return NULL;
       }

       /* get next pane in the (wrapped around) list */
       node = g_list_find (window->details->panes, window->details->active_pane);
       g_return_val_if_fail (node, NULL);
       if (node->next) {
	       next_pane = node->next->data;
       } else {
	       next_pane =  window->details->panes->data;
       }

       return next_pane;
}

void
nemo_window_slot_set_viewed_file (NemoWindowSlot *slot,
				      NemoFile *file)
{
	NemoFileAttributes attributes;

	if (slot->viewed_file == file) {
		return;
	}

	nemo_file_ref (file);

	cancel_sync_view_type_callback (slot);

	if (slot->viewed_file != NULL) {
		nemo_file_monitor_remove (slot->viewed_file,
					      slot);
	}

	if (file != NULL) {
		attributes =
			NEMO_FILE_ATTRIBUTE_INFO |
			NEMO_FILE_ATTRIBUTE_LINK_INFO;
		nemo_file_monitor_add (file, slot, attributes);
	}

	nemo_file_unref (slot->viewed_file);
	slot->viewed_file = file;
}

NemoWindowSlot *
nemo_window_get_slot_for_view (NemoWindow *window,
				   NemoView *view)
{
	NemoWindowSlot *slot;
	GList *l, *walk;
	NemoView *parent_view;

	for (walk = window->details->panes; walk; walk = walk->next) {
		NemoWindowPane *pane = walk->data;

		for (l = pane->slots; l != NULL; l = l->next) {
			slot = l->data;
			if (slot->content_view == view ||
			    slot->new_content_view == view) {
				return slot;
			}
			parent_view = nemo_view_get_parent_view (view);
            if (parent_view)
            {
                if (slot->content_view == parent_view ||
                    slot->new_content_view == parent_view) {
                    return slot;
                }
            }
		}
	}

	return NULL;
}

NemoWindowShowHiddenFilesMode
nemo_window_get_hidden_files_mode (NemoWindow *window)
{
	return window->details->show_hidden_files_mode;
}

void
nemo_window_set_hidden_files_mode (NemoWindow *window,
				       NemoWindowShowHiddenFilesMode  mode)
{
	window->details->show_hidden_files_mode = mode;
    g_settings_set_boolean (nemo_preferences, NEMO_PREFERENCES_SHOW_HIDDEN_FILES,
                            mode == NEMO_WINDOW_SHOW_HIDDEN_FILES_ENABLE);
	g_signal_emit_by_name (window, "hidden_files_mode_changed");
}

NemoWindowSlot *
nemo_window_get_active_slot (NemoWindow *window)
{
	g_assert (NEMO_IS_WINDOW (window));

	if (window->details->active_pane == NULL) {
		return NULL;
	}

	return window->details->active_pane->active_slot;
}

NemoWindowSlot *
nemo_window_get_extra_slot (NemoWindow *window)
{
	NemoWindowPane *extra_pane;
	GList *node;

	g_assert (NEMO_IS_WINDOW (window));

	/* return NULL if there is only one pane */
	if (window->details->panes == NULL ||
	    window->details->panes->next == NULL) {
		return NULL;
	}

	/* get next pane in the (wrapped around) list */
	node = g_list_find (window->details->panes,
			    window->details->active_pane);
	g_return_val_if_fail (node, FALSE);

	if (node->next) {
		extra_pane = node->next->data;
	}
	else {
		extra_pane =  window->details->panes->data;
	}

	return extra_pane->active_slot;
}

GList *
nemo_window_get_panes (NemoWindow *window)
{
	g_assert (NEMO_IS_WINDOW (window));

	return window->details->panes;
}

static void
window_set_search_action_text (NemoWindow *window,
			       gboolean setting)
{
	GtkAction *action;
	NemoWindowPane *pane;
	GList *l;

	for (l = window->details->panes; l != NULL; l = l->next) {
		pane = l->data;
		action = gtk_action_group_get_action (pane->action_group,
						      NEMO_ACTION_SEARCH);

		gtk_action_set_is_important (action, setting);
	}
}

static void
center_pane_divider (GtkWidget  *paned,
                     GParamSpec *pspec,
                     gpointer    user_data)
{
    /* Make the paned think it's been manually resized, otherwise
     * things like the trash bar will force unwanted resizes */

    g_object_set (G_OBJECT (paned),
                  "position", gtk_widget_get_allocated_width (paned) / 2,
                  NULL);

    g_signal_handlers_disconnect_by_func (G_OBJECT (paned), center_pane_divider, NULL);
}

static NemoWindowSlot *
create_extra_pane (NemoWindow *window)
{
	NemoWindowPane *pane;
	NemoWindowSlot *slot;
	GtkPaned *paned;

	/* New pane */
	pane = nemo_window_pane_new (window);
	window->details->panes = g_list_append (window->details->panes, pane);

	paned = GTK_PANED (window->details->split_view_hpane);

    g_signal_connect_after (paned,
                            "notify::position",
                            G_CALLBACK(center_pane_divider),
                            NULL);

	if (gtk_paned_get_child1 (paned) == NULL) {
		gtk_paned_pack1 (paned, GTK_WIDGET (pane), TRUE, FALSE);
	} else {
		gtk_paned_pack2 (paned, GTK_WIDGET (pane), TRUE, FALSE);
	}

	/* Ensure the toolbar doesn't pop itself into existence (double toolbars suck.) */
	gtk_widget_hide (pane->tool_bar);

	/* slot */
	slot = nemo_window_pane_open_slot (NEMO_WINDOW_PANE (pane),
					       NEMO_WINDOW_OPEN_SLOT_APPEND);
	pane->active_slot = slot;

	return slot;
}

static void
nemo_window_reload (NemoWindow *window)
{
	NemoWindowSlot *active_slot;
	active_slot = nemo_window_get_active_slot (window);
	nemo_window_slot_queue_reload (active_slot, TRUE);
}

static gboolean
nemo_window_state_event (GtkWidget *widget,
			     GdkEventWindowState *event)
{
	if ((event->changed_mask & GDK_WINDOW_STATE_MAXIMIZED) && !nemo_window_is_desktop (NEMO_WINDOW (widget))) {
		g_settings_set_boolean (nemo_window_state, NEMO_WINDOW_STATE_MAXIMIZED,
					event->new_window_state & GDK_WINDOW_STATE_MAXIMIZED);
	}

	if (GTK_WIDGET_CLASS (nemo_window_parent_class)->window_state_event != NULL) {
		return GTK_WIDGET_CLASS (nemo_window_parent_class)->window_state_event (widget, event);
	}

	return FALSE;
}

static gboolean
nemo_window_delete_event (GtkWidget *widget,
			      GdkEventAny *event)
{
	nemo_window_close (NEMO_WINDOW (widget));
	return FALSE;
}

static gboolean
nemo_window_button_press_event (GtkWidget *widget,
				    GdkEventButton *event)
{
	NemoWindow *window;
	gboolean handled;

	window = NEMO_WINDOW (widget);

	if (mouse_extra_buttons && (event->button == mouse_back_button)) {
		nemo_window_back_or_forward (window, TRUE, 0, 0);
		handled = TRUE;
	} else if (mouse_extra_buttons && (event->button == mouse_forward_button)) {
		nemo_window_back_or_forward (window, FALSE, 0, 0);
		handled = TRUE;
	} else if (GTK_WIDGET_CLASS (nemo_window_parent_class)->button_press_event) {
		handled = GTK_WIDGET_CLASS (nemo_window_parent_class)->button_press_event (widget, event);
	} else {
		handled = FALSE;
	}
	return handled;
}

static void
mouse_back_button_changed (gpointer callback_data)
{
	int new_back_button;

	new_back_button = g_settings_get_int (nemo_preferences, NEMO_PREFERENCES_MOUSE_BACK_BUTTON);

	/* Bounds checking */
	if (new_back_button < 6 || new_back_button > UPPER_MOUSE_LIMIT)
		return;

	mouse_back_button = new_back_button;
}

static void
mouse_forward_button_changed (gpointer callback_data)
{
	int new_forward_button;

	new_forward_button = g_settings_get_int (nemo_preferences, NEMO_PREFERENCES_MOUSE_FORWARD_BUTTON);

	/* Bounds checking */
	if (new_forward_button < 6 || new_forward_button > UPPER_MOUSE_LIMIT)
		return;

	mouse_forward_button = new_forward_button;
}

static void
use_extra_mouse_buttons_changed (gpointer callback_data)
{
	mouse_extra_buttons = g_settings_get_boolean (nemo_preferences, NEMO_PREFERENCES_MOUSE_USE_EXTRA_BUTTONS);
}

/*
 * Main API
 */

static void
nemo_window_init (NemoWindow *window)
{
    GtkWindowGroup *window_group;

	window->details = G_TYPE_INSTANCE_GET_PRIVATE (window, NEMO_TYPE_WINDOW, NemoWindowDetails);

	window->details->panes = NULL;
	window->details->active_pane = NULL;

    gboolean show_hidden = g_settings_get_boolean (nemo_preferences, NEMO_PREFERENCES_SHOW_HIDDEN_FILES);

    window->details->show_hidden_files_mode = show_hidden ? NEMO_WINDOW_SHOW_HIDDEN_FILES_ENABLE :
                                                            NEMO_WINDOW_SHOW_HIDDEN_FILES_DISABLE;

    window->details->show_sidebar = g_settings_get_boolean (nemo_window_state,
                                                            NEMO_WINDOW_STATE_START_WITH_SIDEBAR);

    window->details->menu_skip_release = FALSE;
    window->details->menu_show_queued = FALSE;

    window->details->ignore_meta_view_id = NULL;
    window->details->ignore_meta_zoom_level = -1;
    window->details->ignore_meta_visible_columns = NULL;
    window->details->ignore_meta_column_order = NULL;
    window->details->ignore_meta_sort_column = NULL;
    window->details->ignore_meta_sort_direction = SORT_NULL;

	/* This makes it possible for GTK+ themes to apply styling that is specific to Nemo
	 * without affecting other GTK+ applications.
	 */
	gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (window)), "nemo-window");

	window_group = gtk_window_group_new ();
	gtk_window_group_add_window (window_group, GTK_WINDOW (window));
	g_object_unref (window_group);

	/* Set initial window title */
	gtk_window_set_title (GTK_WINDOW (window), _("Nemo"));

    g_signal_connect_swapped (nemo_preferences,
				  "changed::" NEMO_PREFERENCES_SHOW_IMAGE_FILE_THUMBNAILS,
				  G_CALLBACK(nemo_window_sync_thumbnail_action),
				  window);
    g_signal_connect_swapped (nemo_preferences,
				  "changed::" NEMO_PREFERENCES_INHERIT_SHOW_THUMBNAILS,
				  G_CALLBACK(nemo_window_sync_thumbnail_action),
				  window);
}

static NemoIconInfo *
real_get_icon (NemoWindow *window,
               NemoWindowSlot *slot)
{
        return nemo_file_get_icon (slot->viewed_file, 48, 0,
                       gtk_widget_get_scale_factor (GTK_WIDGET (window)),
				       NEMO_FILE_ICON_FLAGS_IGNORE_VISITING |
				       NEMO_FILE_ICON_FLAGS_USE_MOUNT_ICON);
}

static void
real_window_close (NemoWindow *window)
{
	g_return_if_fail (NEMO_IS_WINDOW (window));

	nemo_window_save_geometry (window);

	gtk_widget_destroy (GTK_WIDGET (window));
}

static void
nemo_window_class_init (NemoWindowClass *class)
{
	GtkBindingSet *binding_set;
	GObjectClass *oclass = G_OBJECT_CLASS (class);
	GtkWidgetClass *wclass = GTK_WIDGET_CLASS (class);

	oclass->finalize = nemo_window_finalize;
	oclass->constructed = nemo_window_constructed;
	oclass->get_property = nemo_window_get_property;
	oclass->set_property = nemo_window_set_property;

	wclass->destroy = nemo_window_destroy;
	wclass->show = nemo_window_show;
	wclass->realize = nemo_window_realize;
	wclass->key_press_event = nemo_window_key_press_event;
    wclass->key_release_event = nemo_window_key_release_event;
	wclass->window_state_event = nemo_window_state_event;
	wclass->button_press_event = nemo_window_button_press_event;
	wclass->delete_event = nemo_window_delete_event;

	class->get_icon = real_get_icon;
	class->close = real_window_close;

	properties[PROP_DISABLE_CHROME] =
		g_param_spec_boolean ("disable-chrome",
				      "Disable chrome",
				      "Disable window chrome, for the desktop",
				      FALSE,
				      G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
				      G_PARAM_STATIC_STRINGS);

    properties[PROP_SIDEBAR_VIEW_TYPE] =
        g_param_spec_string ("sidebar-view-id",
                      "Sidebar view type",
                      "Sidebar view type",
                      NULL,
                      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

    properties[PROP_SHOW_SIDEBAR] =
        g_param_spec_boolean ("show-sidebar",
                              "Show the sidebar",
                              "Show the sidebar",
                              FALSE,
                              G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	signals[GO_UP] =
		g_signal_new ("go-up",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
			      G_STRUCT_OFFSET (NemoWindowClass, go_up),
			      NULL, NULL,
			      g_cclosure_marshal_generic,
			      G_TYPE_NONE, 0);
	signals[RELOAD] =
		g_signal_new ("reload",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
			      G_STRUCT_OFFSET (NemoWindowClass, reload),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__VOID,
			      G_TYPE_NONE, 0);
	signals[PROMPT_FOR_LOCATION] =
		g_signal_new ("prompt-for-location",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
			      G_STRUCT_OFFSET (NemoWindowClass, prompt_for_location),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__STRING,
			      G_TYPE_NONE, 1, G_TYPE_STRING);
	signals[HIDDEN_FILES_MODE_CHANGED] =
		g_signal_new ("hidden_files_mode_changed",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST,
			      0,
			      NULL, NULL,
			      g_cclosure_marshal_VOID__VOID,
			      G_TYPE_NONE, 0);
	signals[LOADING_URI] =
		g_signal_new ("loading_uri",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST,
			      0,
			      NULL, NULL,
			      g_cclosure_marshal_VOID__STRING,
			      G_TYPE_NONE, 1,
			      G_TYPE_STRING);
	signals[SLOT_ADDED] =
		g_signal_new ("slot-added",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
			      0,
			      NULL, NULL,
			      g_cclosure_marshal_VOID__OBJECT,
			      G_TYPE_NONE, 1, NEMO_TYPE_WINDOW_SLOT);
	signals[SLOT_REMOVED] =
		g_signal_new ("slot-removed",
			      G_TYPE_FROM_CLASS (class),
			      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
			      0,
			      NULL, NULL,
			      g_cclosure_marshal_VOID__OBJECT,
			      G_TYPE_NONE, 1, NEMO_TYPE_WINDOW_SLOT);

	binding_set = gtk_binding_set_by_class (class);
	gtk_binding_entry_add_signal (binding_set, GDK_KEY_BackSpace, 0,
				      "go-up", 0);
	gtk_binding_entry_add_signal (binding_set, GDK_KEY_F5, 0,
				      "reload", 0);
	gtk_binding_entry_add_signal (binding_set, GDK_KEY_slash, 0,
				      "prompt-for-location", 1,
				      G_TYPE_STRING, "/");
	gtk_binding_entry_add_signal (binding_set, GDK_KEY_KP_Divide, 0,
				      "prompt-for-location", 1,
				      G_TYPE_STRING, "/");
	gtk_binding_entry_add_signal (binding_set, GDK_KEY_asciitilde, 0,
				      "prompt-for-location", 1,
				      G_TYPE_STRING, "~");

	class->reload = nemo_window_reload;
	class->go_up = nemo_window_go_up_signal;
	class->prompt_for_location = nemo_window_prompt_for_location;

	g_signal_connect_swapped (nemo_preferences,
				  "changed::" NEMO_PREFERENCES_MOUSE_BACK_BUTTON,
				  G_CALLBACK(mouse_back_button_changed),
				  NULL);

	g_signal_connect_swapped (nemo_preferences,
				  "changed::" NEMO_PREFERENCES_MOUSE_FORWARD_BUTTON,
				  G_CALLBACK(mouse_forward_button_changed),
				  NULL);

	g_signal_connect_swapped (nemo_preferences,
				  "changed::" NEMO_PREFERENCES_MOUSE_USE_EXTRA_BUTTONS,
				  G_CALLBACK(use_extra_mouse_buttons_changed),
				  NULL);

	g_object_class_install_properties (oclass, NUM_PROPERTIES, properties);
	g_type_class_add_private (oclass, sizeof (NemoWindowDetails));
}

NemoWindow *
nemo_window_new (GtkApplication *application,
                 GdkScreen *screen)
{
	return g_object_new (NEMO_TYPE_WINDOW,
			     "application", application,
			     "screen", screen,
			     NULL);
}

void
nemo_window_split_view_on (NemoWindow *window)
{
	NemoWindowSlot *slot, *old_active_slot;
	GFile *location;

	old_active_slot = nemo_window_get_active_slot (window);
	slot = create_extra_pane (window);

	location = NULL;
	if (old_active_slot != NULL) {
		location = nemo_window_slot_get_location (old_active_slot);
		if (location != NULL) {
			if (g_file_has_uri_scheme (location, "x-nemo-search")) {
				g_object_unref (location);
				location = NULL;
			}
		}
	}
	if (location == NULL) {
		location = g_file_new_for_path (g_get_home_dir ());
	}

	nemo_window_slot_open_location (slot, location, 0);
	g_object_unref (location);

	window_set_search_action_text (window, FALSE);
}

void
nemo_window_split_view_off (NemoWindow *window)
{
	NemoWindowPane *pane, *active_pane;
	GList *l, *next;

	active_pane = nemo_window_get_active_pane (window);

	/* delete all panes except the first (main) pane */
	for (l = window->details->panes; l != NULL; l = next) {
		next = l->next;
		pane = l->data;
		if (pane != active_pane) {
			nemo_window_close_pane (window, pane);
		}
	}

    /* Reset split view pane's position so the position can be
     * caught again later */
    g_object_set (G_OBJECT (window->details->split_view_hpane),
                  "position", 0,
                  "position-set", FALSE,
                  NULL);

	nemo_window_set_active_pane (window, active_pane);
	nemo_navigation_state_set_master (window->details->nav_state,
					      active_pane->action_group);

	nemo_window_update_show_hide_menu_items (window);
}

gboolean
nemo_window_split_view_showing (NemoWindow *window)
{
	return g_list_length (NEMO_WINDOW (window)->details->panes) > 1;
}

void
nemo_window_set_sidebar_id (NemoWindow *window,
                            const gchar *id)
{
    if (g_strcmp0 (id, window->details->sidebar_id) != 0) {

        g_settings_set_string (nemo_window_state,
                               NEMO_WINDOW_STATE_SIDE_PANE_VIEW,
                               id);

        g_free (window->details->sidebar_id);

        window->details->sidebar_id = g_strdup (id);

        g_object_notify_by_pspec (G_OBJECT (window), properties[PROP_SIDEBAR_VIEW_TYPE]);
    }
}

const gchar *
nemo_window_get_sidebar_id (NemoWindow *window)
{
    return window->details->sidebar_id;
}

void
nemo_window_set_show_sidebar (NemoWindow *window,
                              gboolean show)
{
    window->details->show_sidebar = show;

    g_settings_set_boolean (nemo_window_state, NEMO_WINDOW_STATE_START_WITH_SIDEBAR, show);

    g_object_notify_by_pspec (G_OBJECT (window), properties[PROP_SHOW_SIDEBAR]);
}

gboolean
nemo_window_get_show_sidebar (NemoWindow *window)
{
    return window->details->show_sidebar;
}

const gchar *
nemo_window_get_ignore_meta_view_id (NemoWindow *window)
{
    return window->details->ignore_meta_view_id;
}

void
nemo_window_set_ignore_meta_view_id (NemoWindow *window, const gchar *id)
{
    if (id != NULL) {
        gchar *old_id = window->details->ignore_meta_view_id;
        if (g_strcmp0 (old_id, id) != 0) {
            nemo_window_set_ignore_meta_zoom_level (window, -1);
        }
        window->details->ignore_meta_view_id = g_strdup (id);
        g_free (old_id);
    }
}

gint
nemo_window_get_ignore_meta_zoom_level (NemoWindow *window)
{
    return window->details->ignore_meta_zoom_level;
}

void
nemo_window_set_ignore_meta_zoom_level (NemoWindow *window, gint level)
{
    window->details->ignore_meta_zoom_level = level;
}

/* FIXME:
 *
 * Remove this and just use g_list_copy_deep
 * when we no longer need to support GLib < 2.34
 *
 */

static GList *
list_copy_deep (GList *list, GCopyFunc func, gpointer user_data)
{
  GList *new_list = NULL;

  if (list)
    {
      GList *last;

      new_list = g_slice_new (GList);
      if (func)
        new_list->data = func (list->data, user_data);
      else
        new_list->data = list->data;
      new_list->prev = NULL;
      last = new_list;
      list = list->next;
      while (list)
    {
      last->next = g_slice_new (GList);
      last->next->prev = last;
      last = last->next;
      if (func)
        last->data = func (list->data, user_data);
      else
        last->data = list->data;
      list = list->next;
    }
      last->next = NULL;
    }

  return new_list;
}

GList *
nemo_window_get_ignore_meta_visible_columns (NemoWindow *window)
{
    return list_copy_deep (window->details->ignore_meta_visible_columns, (GCopyFunc) g_strdup, NULL);
}

void
nemo_window_set_ignore_meta_visible_columns (NemoWindow *window, GList *list)
{
    GList *old = window->details->ignore_meta_visible_columns;
    window->details->ignore_meta_visible_columns = list != NULL ? list_copy_deep (list, (GCopyFunc) g_strdup, NULL) :
                                                                  NULL;
    if (old != NULL)
        g_list_free_full (old, g_free);
}

GList *
nemo_window_get_ignore_meta_column_order (NemoWindow *window)
{
    return list_copy_deep (window->details->ignore_meta_column_order, (GCopyFunc) g_strdup, NULL);
}

void
nemo_window_set_ignore_meta_column_order (NemoWindow *window, GList *list)
{
    GList *old = window->details->ignore_meta_column_order;
    window->details->ignore_meta_column_order = list != NULL ? list_copy_deep (list, (GCopyFunc) g_strdup, NULL) :
                                                               NULL;
    if (old != NULL)
        g_list_free_full (old, g_free);
}

const gchar *
nemo_window_get_ignore_meta_sort_column (NemoWindow *window)
{
    return window->details->ignore_meta_sort_column;
}

void
nemo_window_set_ignore_meta_sort_column (NemoWindow *window, const gchar *column)
{
    if (column != NULL) {
        gchar *old_column = window->details->ignore_meta_sort_column;
        window->details->ignore_meta_sort_column = g_strdup (column);
        g_free (old_column);
    }
}

gint
nemo_window_get_ignore_meta_sort_direction (NemoWindow *window)
{
    return window->details->ignore_meta_sort_direction;
}

void
nemo_window_set_ignore_meta_sort_direction (NemoWindow *window, gint direction)
{
    window->details->ignore_meta_sort_direction = direction;
}

NemoWindowOpenFlags
nemo_event_get_window_open_flags (void)
{
	NemoWindowOpenFlags flags = 0;
	GdkEvent *event;

	event = gtk_get_current_event ();

	if (event == NULL) {
		return flags;
	}

	if ((event->type == GDK_BUTTON_PRESS || event->type == GDK_BUTTON_RELEASE) &&
	    (event->button.button == 2)) {
		flags |= NEMO_WINDOW_OPEN_FLAG_NEW_TAB;
	}

	gdk_event_free (event);

	return flags;
}
