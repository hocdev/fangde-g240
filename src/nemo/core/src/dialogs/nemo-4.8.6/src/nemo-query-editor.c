/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 4; tab-width: 4 -*- */
/*
 * Copyright (C) 2005 Red Hat, Inc.
 *
 * Nemo is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * Nemo is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program; see the file COPYING.  If not,
 * write to the Free Software Foundation, Inc., 51 Franklin Street - Suite 500,
 * Boston, MA 02110-1335, USA.
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 *
 */

#include <config.h>
#include "nemo-query-editor.h"
#include "nemo-history-menu-item.h"

#include <string.h>
#include <glib/gi18n.h>
#include <gio/gio.h>

#include <libnemo-private/nemo-global-preferences.h>
#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>

#define TYPING_TIMEOUT 250

typedef struct
{
    GtkWidget *entry;
    GtkWidget *menu;

    gboolean change_frozen;
    guint typing_timeout_id;

    char *current_uri;
    char *last_set_query_text;

    gchar **histories;
} NemoQueryEditorPrivate;

struct _NemoQueryEditor
{
    GtkBox parent_object;

    NemoQueryEditorPrivate *priv;
};

G_DEFINE_TYPE_WITH_PRIVATE (NemoQueryEditor, nemo_query_editor, GTK_TYPE_BOX)

enum
{
    CHANGED,
    CANCEL,
    LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

static void entry_activate_cb (GtkWidget *entry, NemoQueryEditor *editor);
static void entry_changed_cb  (GtkWidget *entry, NemoQueryEditor *editor);
static void nemo_query_editor_changed_force (NemoQueryEditor *editor,
                                             gboolean force);
static void nemo_query_editor_changed (NemoQueryEditor *editor);
static void on_saved_searches_setting_changed (GSettings *settings,
                                               gchar     *key,
                                               gpointer   user_data);

static gchar *
get_sanitized_query_string (NemoQueryEditor *editor)
{
    const gchar *entry_text;
    gchar *ret;

    entry_text = gtk_entry_get_text (GTK_ENTRY (editor->priv->entry));
    ret = g_strdup (entry_text);
    ret = g_strstrip (ret);

    return ret;
}

static void
nemo_query_editor_dispose (GObject *object)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (object);

    g_clear_pointer (&editor->priv->last_set_query_text, g_free);
    g_clear_pointer (&editor->priv->current_uri, g_free);

    if (editor->priv->typing_timeout_id > 0)
    {
        g_source_remove (editor->priv->typing_timeout_id);
        editor->priv->typing_timeout_id = 0;
    }

    g_clear_object (&editor->priv->menu);
    g_clear_pointer (&editor->priv->histories, g_strfreev);

    g_signal_handlers_disconnect_by_func (nemo_preferences,
                                          on_saved_searches_setting_changed,
                                          editor);

    G_OBJECT_CLASS (nemo_query_editor_parent_class)->dispose (object);
}

static void
nemo_query_editor_grab_focus (GtkWidget *widget)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (widget);

    if (gtk_widget_get_visible (widget) && editor->priv->entry != NULL)
    {
        gtk_entry_grab_focus_without_selecting (GTK_ENTRY (editor->priv->entry));
    }
}

static void
nemo_query_editor_class_init (NemoQueryEditorClass *class)
{
    GObjectClass *gobject_class;
    GtkWidgetClass *widget_class;
    GtkBindingSet *binding_set;

    gobject_class = G_OBJECT_CLASS (class);
    gobject_class->dispose = nemo_query_editor_dispose;

    widget_class = GTK_WIDGET_CLASS (class);
    widget_class->grab_focus = nemo_query_editor_grab_focus;

    signals[CHANGED] = g_signal_new ("changed",
                                     G_TYPE_FROM_CLASS (class),
                                     G_SIGNAL_RUN_LAST,
                                     0,
                                     NULL, NULL, NULL,
                                     G_TYPE_NONE, 2, NEMO_TYPE_QUERY, G_TYPE_BOOLEAN);

    signals[CANCEL] = g_signal_new ("cancel",
                                    G_TYPE_FROM_CLASS (class),
                                    G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                    0,
                                    NULL, NULL, NULL,
                                    G_TYPE_NONE, 0);

    binding_set = gtk_binding_set_by_class (class);
    gtk_binding_entry_add_signal (binding_set, GDK_KEY_Escape, 0, "cancel", 0);
}

GFile *
nemo_query_editor_get_location (NemoQueryEditor *editor)
{
    GFile *file = NULL;
    if (editor->priv->current_uri != NULL)
        file = g_file_new_for_uri (editor->priv->current_uri);
    return file;
}

static void
on_saved_searches_setting_changed (GSettings *settings,
                                   gchar     *key,
                                   gpointer   user_data)
{
    NemoQueryEditor *editor;

    g_return_if_fail (NEMO_IS_QUERY_EDITOR (user_data));

    editor = NEMO_QUERY_EDITOR (user_data);

    g_clear_pointer (&editor->priv->histories, g_strfreev);
    editor->priv->histories = g_settings_get_strv (settings, key);
}

static void
add_key_to_histories (NemoQueryEditor *editor,
                      const gchar     *entry)
{
    guint i;
    GPtrArray *array;

    array = g_ptr_array_new ();
    g_ptr_array_add (array, g_strdup (entry));

    if (editor->priv->histories != NULL)
    {
        for (i = 0; i < g_strv_length (editor->priv->histories); i++)
        {
            if (g_strcmp0 (entry, editor->priv->histories[i]) != 0)
                g_ptr_array_add (array, g_strdup (editor->priv->histories[i]));
        }
    }

    g_ptr_array_add (array, NULL);

    g_signal_handlers_block_by_func (nemo_preferences,
                                     on_saved_searches_setting_changed,
                                     editor);

    g_settings_set_strv (nemo_preferences,
                         NEMO_PREFERENCES_SAVED_SEARCHES,
                         (const gchar * const *) array->pdata);

    g_signal_handlers_unblock_by_func (nemo_preferences,
                                       on_saved_searches_setting_changed,
                                       editor);

    g_clear_pointer (&editor->priv->histories, g_strfreev);
    editor->priv->histories = (gchar **) g_ptr_array_free (array, FALSE);
}

static void
remove_key_from_histories (NemoQueryEditor *editor,
                           const gchar     *entry)
{
    guint i;
    GPtrArray *array;

    array = g_ptr_array_new ();

    if (editor->priv->histories != NULL)
    {
        for (i = 0; i < g_strv_length (editor->priv->histories); i++)
        {
            if (g_strcmp0 (entry, editor->priv->histories[i]) != 0)
            {
                g_ptr_array_add (array, g_strdup (editor->priv->histories[i]));
            }
        }
    }

    g_ptr_array_add (array, NULL);

    g_signal_handlers_block_by_func (nemo_preferences,
                                     on_saved_searches_setting_changed,
                                     editor);

    g_settings_set_strv (nemo_preferences,
                         NEMO_PREFERENCES_SAVED_SEARCHES,
                         (const gchar * const *) array->pdata);

    g_signal_handlers_unblock_by_func (nemo_preferences,
                                       on_saved_searches_setting_changed,
                                       editor);

    g_clear_pointer (&editor->priv->histories, g_strfreev);
    editor->priv->histories = (gchar **) g_ptr_array_free (array, FALSE);
}

static void
entry_activate_cb (GtkWidget *entry, NemoQueryEditor *editor)
{
    g_autofree gchar *text = NULL;

    (void) entry;

    if (editor->priv->typing_timeout_id > 0)
    {
        g_source_remove (editor->priv->typing_timeout_id);
        editor->priv->typing_timeout_id = 0;
    }

    text = get_sanitized_query_string (editor);

    if (g_strcmp0 (text, "") == 0)
    {
        return;
    }

    add_key_to_histories (editor, text);
    nemo_query_editor_changed_force (editor, TRUE);
}

static gboolean
typing_timeout_cb (gpointer user_data)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (user_data);

    editor->priv->typing_timeout_id = 0;
    nemo_query_editor_changed (editor);

    return G_SOURCE_REMOVE;
}

static void
entry_changed_cb (GtkWidget *entry, NemoQueryEditor *editor)
{
    (void) entry;

    if (editor->priv->change_frozen)
    {
        return;
    }

    if (editor->priv->typing_timeout_id > 0)
    {
        g_source_remove (editor->priv->typing_timeout_id);
        editor->priv->typing_timeout_id = 0;
    }

    editor->priv->typing_timeout_id = g_timeout_add (TYPING_TIMEOUT,
                                                     typing_timeout_cb,
                                                     editor);
}

static void
nemo_query_editor_init (NemoQueryEditor *editor)
{
    NemoQueryEditorPrivate *priv;

    editor->priv = nemo_query_editor_get_instance_private (editor);
    priv = editor->priv;

    priv->menu = NULL;
    priv->histories = g_settings_get_strv (nemo_preferences,
                                           NEMO_PREFERENCES_SAVED_SEARCHES);

    gtk_orientable_set_orientation (GTK_ORIENTABLE (editor), GTK_ORIENTATION_VERTICAL);

    g_signal_connect (nemo_preferences,
                      "changed::" NEMO_PREFERENCES_SAVED_SEARCHES,
                      G_CALLBACK (on_saved_searches_setting_changed),
                      editor);
}

static void
on_menu_item_activated (GtkMenuItem *item,
                        gpointer     user_data)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (user_data);
    NemoQuery *query;
    const gchar *history_entry;

    gtk_menu_popdown (GTK_MENU (editor->priv->menu));

    if (!nemo_history_menu_item_is_clear_all (NEMO_HISTORY_MENU_ITEM (item)))
    {
        history_entry = g_object_get_data (G_OBJECT (item), "history-entry");

        add_key_to_histories (editor, history_entry);

        query = nemo_query_new ();
        nemo_query_set_location (query, editor->priv->current_uri);
        nemo_query_set_text (query, history_entry);

        nemo_query_editor_set_query (editor, query);
        gtk_editable_set_position (GTK_EDITABLE (editor->priv->entry), -1);
        nemo_query_editor_changed (editor);

        g_object_unref (query);
    }
    else
    {
        g_settings_set_strv (nemo_preferences, NEMO_PREFERENCES_SAVED_SEARCHES, NULL);
    }
}

static void
on_menu_item_closed (NemoHistoryMenuItem *item,
                     gpointer             user_data)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (user_data);
    const gchar *history_entry;
    guint i;
    GList *children;
    guint child_num;
    guint real_item_num;
    GtkWidget *new_item;
    guint length;

    history_entry = g_object_get_data (G_OBJECT (item), "history-entry");

    g_signal_handlers_disconnect_by_func (item,
                                          on_menu_item_activated,
                                          editor);
    g_signal_handlers_disconnect_by_func (item,
                                          on_menu_item_closed,
                                          editor);
    gtk_widget_destroy (GTK_WIDGET (item));

    remove_key_from_histories (editor, history_entry);

    length = editor->priv->histories != NULL ? g_strv_length (editor->priv->histories) : 0;
    if (length == 0)
    {
        gtk_menu_popdown (GTK_MENU (editor->priv->menu));
    }

    children = gtk_container_get_children (GTK_CONTAINER (editor->priv->menu));
    child_num = g_list_length (children);
    g_list_free (children);
    real_item_num = child_num >= 2 ? child_num - 2 : 0;

    if (real_item_num < 10 && length >= 10)
    {
        for (i = 0; i < 10 - real_item_num; i++)
        {
            new_item = nemo_history_menu_item_new (editor->priv->histories[real_item_num + i], FALSE);

            g_object_set_data_full (G_OBJECT (new_item),
                                    "history-entry",
                                    g_strdup (editor->priv->histories[real_item_num + i]),
                                    (GDestroyNotify) g_free);

            gtk_menu_shell_insert (GTK_MENU_SHELL (editor->priv->menu),
                                   new_item, real_item_num + i);

            g_signal_connect (new_item,
                              "activate",
                              G_CALLBACK (on_menu_item_activated),
                              editor);

            g_signal_connect (new_item,
                              "close",
                              G_CALLBACK (on_menu_item_closed),
                              editor);
        }
    }
}

static void
popup_histories_menu (NemoQueryEditor *editor,
                      GdkEvent        *event)
{
    GtkWidget *menu, *item, *separator;
    gchar **histories;
    guint i;
    gint width;
    gint count = 0;

    gtk_widget_grab_focus (editor->priv->entry);

    if (editor->priv->histories == NULL || g_strv_length (editor->priv->histories) == 0)
    {
        return;
    }

    g_clear_object (&editor->priv->menu);
    editor->priv->menu = menu = g_object_ref_sink (gtk_menu_new ());
    width = gtk_widget_get_allocated_width (editor->priv->entry);
    gtk_widget_set_size_request (menu, width, -1);

    histories = editor->priv->histories;

    for (i = 0; i < g_strv_length (histories); i++)
    {
        ++count;
        if (count > 10)
            break;

        item = nemo_history_menu_item_new (histories[i], FALSE);

        g_object_set_data_full (G_OBJECT (item),
                                "history-entry",
                                g_strdup (histories[i]),
                                (GDestroyNotify) g_free);

        gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);

        g_signal_connect (item,
                          "activate",
                          G_CALLBACK (on_menu_item_activated),
                          editor);

        g_signal_connect (item,
                          "close",
                          G_CALLBACK (on_menu_item_closed),
                          editor);
    }

    separator = gtk_separator_menu_item_new ();
    gtk_widget_show (separator);
    gtk_menu_shell_append (GTK_MENU_SHELL (menu), separator);

    item = nemo_history_menu_item_new (_("Delete all search histories"), TRUE);
    gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);

    g_signal_connect (item,
                      "activate",
                      G_CALLBACK (on_menu_item_activated),
                      editor);

    gtk_menu_popup_at_widget (GTK_MENU (menu),
                              editor->priv->entry,
                              GDK_GRAVITY_SOUTH_WEST,
                              GDK_GRAVITY_NORTH_WEST,
                              event);
}

void
nemo_query_editor_show_history (NemoQueryEditor *editor)
{
    GdkEvent *event = gtk_get_current_event ();

    popup_histories_menu (editor, event);
    g_clear_pointer (&event, gdk_event_free);
}

static gboolean
on_button_press_event (GtkWidget *widget,
                       GdkEvent  *event,
                       gpointer   user_data)
{
    NemoQueryEditor *editor = NEMO_QUERY_EDITOR (user_data);
    g_autofree gchar *text = NULL;

    (void) widget;

    text = get_sanitized_query_string (editor);
    if (strlen (text) == 0)
    {
        if ((event->button.state & gtk_accelerator_get_default_mod_mask ()) == 0 &&
            event->button.button == 1)
        {
            popup_histories_menu (editor, event);
        }
        return GDK_EVENT_STOP;
    }

    return GDK_EVENT_PROPAGATE;
}

static void
setup_widgets (NemoQueryEditor *editor,
               GtkWidget       *entry)
{
    editor->priv->entry = entry;

    g_signal_connect_object (editor->priv->entry, "activate",
                             G_CALLBACK (entry_activate_cb), editor, 0);

    g_signal_connect_object (editor->priv->entry, "changed",
                             G_CALLBACK (entry_changed_cb), editor, 0);

    g_signal_connect_object (editor->priv->entry, "button-press-event",
                             G_CALLBACK (on_button_press_event), editor, 0);
}

static void
nemo_query_editor_changed_force (NemoQueryEditor *editor, gboolean force_reload)
{
    NemoQuery *query;

    if (editor->priv->change_frozen)
    {
        return;
    }

    query = nemo_query_editor_get_query (editor);
    g_signal_emit (editor, signals[CHANGED], 0,
                   query, force_reload);
    g_clear_object (&query);
}

static void
nemo_query_editor_changed (NemoQueryEditor *editor)
{
    nemo_query_editor_changed_force (editor, TRUE);
}

NemoQuery *
nemo_query_editor_get_query (NemoQueryEditor *editor)
{
    NemoQuery *query;
    g_autofree gchar *query_text = NULL;

    if (editor == NULL || editor->priv == NULL || editor->priv->entry == NULL)
    {
        return NULL;
    }

    query_text = get_sanitized_query_string (editor);

    query = nemo_query_new ();
    nemo_query_set_text (query, query_text);
    nemo_query_set_location (query, editor->priv->current_uri);

    return query;
}

GtkWidget *
nemo_query_editor_new (GtkWidget *searchbar_box, GtkWidget *entry)
{
    GtkWidget *editor;

    g_return_val_if_fail (GTK_IS_BOX (searchbar_box) && GTK_IS_ENTRY (entry), NULL);

    editor = g_object_new (NEMO_TYPE_QUERY_EDITOR, NULL);
    setup_widgets (NEMO_QUERY_EDITOR (editor), entry);

    return editor;
}

void
nemo_query_editor_set_location (NemoQueryEditor *editor,
                                GFile           *location)
{
    g_free (editor->priv->current_uri);
    editor->priv->current_uri = location != NULL ? g_file_get_uri (location) : NULL;
}

void
nemo_query_editor_set_query (NemoQueryEditor *editor,
                             NemoQuery       *query)
{
    char *text = NULL;

    if (query != NULL)
    {
        text = nemo_query_get_text (query);
    }

    if (!text)
    {
        text = g_strdup ("");
    }

    editor->priv->change_frozen = TRUE;
    if (g_strcmp0 (gtk_entry_get_text (GTK_ENTRY (editor->priv->entry)), text) != 0)
    {
        gtk_entry_set_text (GTK_ENTRY (editor->priv->entry), text);
    }
    if (query != NULL && gtk_widget_get_visible (editor->priv->entry))
    {
        gtk_entry_grab_focus_without_selecting (GTK_ENTRY (editor->priv->entry));
    }

    g_free (editor->priv->current_uri);
    editor->priv->current_uri = NULL;

    if (query != NULL)
    {
        editor->priv->current_uri = nemo_query_get_location (query);
    }

    g_free (editor->priv->last_set_query_text);
    editor->priv->last_set_query_text = text;

    editor->priv->change_frozen = FALSE;
}
