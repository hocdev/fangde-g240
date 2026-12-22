#include "cdos-background.h"
#include "cdos-global.h"
#include "cdos-layout-manager.h"
#include <gdk/gdk.h>
#include <meta/display.h>
#include <meta/meta-monitor-manager.h>

#define BACKGROUND_SCHEMA "org.cdos.desktop.background"
#define PRIMARY_COLOR "primary-color"
#define SECONDARY_COLOR "secondary-color"
#define COLOR_SHADING_TYPE "color-shading-type"
#define BACKGROUND_STYLE "picture-options"
#define PICTURE_OPACITY "picture-opacity"
#define PICTURE_URI "picture-uri"
#define BACKGROUND_DELAY "delay"

static GSettings *default_settings = NULL;

static GSettings *
get_default_settings (void)
{
    if (!default_settings)
        default_settings = g_settings_new (BACKGROUND_SCHEMA);
    return default_settings;
}

struct _CdosBackgroundManager
{
    MetaDisplay *display;
    MetaMonitorManager *monitor_manager;
    GList *backgrounds;
    gulong monitor_changed_id;
    ClutterActor *container;
    gboolean vignette;
    gboolean control_position;
    GSettings *settings;
    GDBusProxy *nemo_proxy;
};

static const gchar *current_background = NULL;

static gboolean cdos_background_update_animation (CdosBackground *self);
static void cdos_background_manager_on_monitors_changed (MetaMonitorManager *monitor_manager, CdosBackgroundManager *self);
static void
free_resources (CdosBackground *self)
{
    if (self->meta_background)
        g_debug ("%s %p %d", __func__, self, ((GObject *)self->meta_background)->ref_count);
    if (self->image1)
        g_debug ("%s image1: %d", __func__, ((GObject *)self->image1)->ref_count);
    g_clear_pointer (&self->file1, g_object_unref);
    g_clear_pointer (&self->file2, g_object_unref);
    if (self->image1)
    {
        g_signal_handlers_disconnect_by_data (self->image1, self);
        g_clear_pointer (&self->image1, g_object_unref);
    }
    if (self->image2)
    {
        g_signal_handlers_disconnect_by_data (self->image2, self);
        g_clear_pointer (&self->image2, g_object_unref);
    }

    if (self->animation_timeout_id)
    {
        g_source_remove (self->animation_timeout_id);
        self->animation_timeout_id = 0;
    }
    if (self->timeline)
    {
        if (clutter_timeline_is_playing (self->timeline))
            clutter_timeline_stop (self->timeline);
        g_object_unref (self->timeline);
        self->timeline = NULL;
    }
    if (self->dir)
    {
        g_dir_close (self->dir);
        self->dir = NULL;
    }
    g_clear_object (&self->meta_background);
}

void
cdos_background_destroy (CdosBackground *self)
{
    g_debug ("%s %p", __func__, self);
    if (self->settings_changed_id)
    {
        g_signal_handler_disconnect (self->settings, self->settings_changed_id);
        self->settings_changed_id = 0;
    }
    if (self->cancellable)
    {
        g_cancellable_cancel (self->cancellable);
        g_object_unref (self->cancellable);
        self->cancellable = NULL;
    }

    //g_clear_object (&self->settings);
    if (self->watermark)
    {
        clutter_actor_destroy (self->watermark);
        //clutter_actor_remove_child (self->container, self->watermark);
        self->watermark = NULL;
    }
    if (self->register_proxy)
    {
        g_object_unref (self->register_proxy);
        self->register_proxy = NULL;
    }

    free_resources (self);

    clutter_actor_destroy (self->actor);
    self->actor = NULL;
    g_free (self);
}

static void
cdos_background_set_color_bg (CdosBackground *self)
{
    gchar *primary_color = g_settings_get_string (self->settings, PRIMARY_COLOR);
    GDesktopBackgroundShading shading_type = g_settings_get_enum (self->settings, COLOR_SHADING_TYPE);

    ClutterColor bg_color;
    clutter_color_from_string (&bg_color, primary_color);

    if (shading_type == G_DESKTOP_BACKGROUND_SHADING_SOLID)
        meta_background_set_color (self->meta_background, &bg_color);
    else
    {
        gchar *secondary_color = g_settings_get_string (self->settings, SECONDARY_COLOR);
        ClutterColor secondary_bg_color;
        clutter_color_from_string (&secondary_bg_color, secondary_color);

        meta_background_set_gradient (self->meta_background, shading_type, &bg_color, &secondary_bg_color);
        g_free (secondary_color);
    }
    g_free (primary_color);
}

static void
cdos_background_new_frame (ClutterTimeline *timeline,
                           gint msecs,
                           CdosBackground *self)
{
    gdouble progress = clutter_timeline_get_progress (self->timeline);

    meta_background_set_blend (self->meta_background,
                               self->file1,
                               self->file2,
                               self->file2 ? progress : 1 - progress, self->style);
}

static void
cdos_background_stop (ClutterTimeline *timeline, CdosBackground *self)
{
}

static void
cdos_background_image_loaded (MetaBackgroundImage *image, CdosBackground *self)
{
    if (!self->file2)
    {
        meta_background_set_blend (self->meta_background, self->file1, NULL, 0, self->style);
    }
    else
    {
        meta_background_set_blend (self->meta_background, self->file1, self->file2, 1.0, self->style);
        clutter_timeline_rewind (self->timeline);
        clutter_timeline_start (self->timeline);
    }
    if (!self->animation_timeout_id && self->use_animation)
    {
        self->animation_timeout_id =
            g_timeout_add_seconds (self->duration, (GSourceFunc)cdos_background_update_animation, self);
    }
    g_debug ("loaded %p ref_count: %d", image, ((GObject *)image)->ref_count);
    g_signal_handlers_disconnect_by_data (image, self);
    //g_object_unref (image);
}

static gboolean
cdos_background_update_animation (CdosBackground *self)
{
    if (self->animation_timeout_id && !clutter_actor_is_mapped (self->container))
        return TRUE;

    self->use_animation = TRUE;

    const char *filename;
    if (self->is_default && current_background && !self->timeline)
        filename = current_background;
    else
        filename = g_dir_read_name (self->dir);
    char *file_path = NULL;
    while (filename)
    {
        file_path = g_strconcat (self->picture_uri, "/", filename, NULL);
        if (g_file_test (file_path, G_FILE_TEST_IS_REGULAR))
        {
            if (self->is_default)
                current_background = filename;
            break;
        }
        else
        {
            filename = g_dir_read_name (self->dir);
            g_free (file_path);
            file_path = NULL;
        }
    }
    if (!file_path)
    {
        if (!self->file1 && !self->file2)
        {
            self->use_animation = FALSE;
            self->animation_timeout_id = 0;
            return FALSE;
        }
        else
        {
            g_dir_rewind (self->dir);
            return TRUE;
        }
    }
    self->animation_timeout_id = 0;
    /*
    if (g_file_test (file_path, G_FILE_TEST_IS_SYMLINK))
    {
        gchar *real_path = realpath (file_path, NULL);
        g_free (file_path);
        file_path = real_path;
    }
    */

    g_debug ("path: %s %d %s", __func__, __LINE__, file_path);

    GFile *file = g_file_new_for_commandline_arg (file_path);
    g_free (file_path);

    if (!self->timeline)
    {
        self->file1 = file;
        cdos_background_set_color_bg (self);

        self->timeline = clutter_timeline_new (5000); // duration = 5 seconds
        clutter_timeline_set_progress_mode (self->timeline, CLUTTER_EASE_IN_QUAD);
        g_signal_connect (self->timeline, "new-frame", G_CALLBACK (cdos_background_new_frame), self);
        g_signal_connect (self->timeline, "stopped", G_CALLBACK (cdos_background_stop), self);

        self->cache = meta_background_image_cache_get_default ();
        MetaBackgroundImage *image = meta_background_image_cache_load (self->cache, file);
        self->image1 = image;
        if (meta_background_image_is_loaded (image))
            cdos_background_image_loaded (image, self);
        else
            g_signal_connect (image, "loaded", G_CALLBACK (cdos_background_image_loaded), self);
        /*
        meta_background_set_blend (self->meta_background,
                                   self->file1,
                                   NULL,
                                   0,
                                   self->style);
        self->animation_timeout_id = g_timeout_add_seconds (30,
                                     (GSourceFunc)cdos_background_update_animation,
                                     self);
        */
        return FALSE;
    }
    if (g_file_equal (file, self->file1) && !self->file2)
    {
        g_object_unref (file);
        self->use_animation = FALSE;
        return FALSE;
    }
    g_signal_handlers_disconnect_by_data (self->image1, self);

    if (self->image2)
    {
        g_object_unref (self->image1);
        self->image1 = self->image2;
    }

    if (self->file2)
    {
        g_object_unref (self->file1);
        self->file1 = self->file2;
    }
    self->file2 = file;

    MetaBackgroundImage *image = meta_background_image_cache_load (self->cache, file);
    self->image2 = image;
    if (meta_background_image_is_loaded (image))
    {
        cdos_background_image_loaded (image, self);
    }
    else
        g_signal_connect (image, "loaded", G_CALLBACK (cdos_background_image_loaded), self);

    return FALSE;
}

static void
on_settings_changed (GSettings *settings, gchar *settings_key, CdosBackground *self)
{
    free_resources (self);

    GDesktopBackgroundStyle style = g_settings_get_enum (self->settings, BACKGROUND_STYLE);
    self->style = style;
    gint delay = g_settings_get_int (self->settings, BACKGROUND_DELAY);
    self->duration = delay > 0 ? delay : -1;

    CdosGlobal *global = cdos_global_get ();
    MetaDisplay *display = cdos_global_get_display (global);
    gboolean use_color = FALSE;

    self->meta_background = meta_background_new (display);
    if (!self->actor)
    {
        ClutterActor *background_actor = meta_background_actor_new (display, self->monitor_index);
        if (self->vignette)
            meta_background_actor_set_vignette ((MetaBackgroundActor *)background_actor, 1, 1.0, 0.0);
        self->actor = background_actor;
        clutter_actor_add_child (self->container, self->actor);
    }

    G_GNUC_UNUSED gint primary_monitor = meta_display_get_primary_monitor (display);
    meta_background_actor_set_background ((MetaBackgroundActor *)self->actor, self->meta_background);

    if (style != G_DESKTOP_BACKGROUND_STYLE_NONE)
    {
        gchar *uri = g_settings_get_string (self->settings, PICTURE_URI);
        if (self->picture_uri)
            g_free (self->picture_uri);
        self->picture_uri = uri;

        gchar *ptr = uri;
        gchar *unescaped = NULL;
        if (g_str_has_prefix (uri, "file:///"))
        {
            unescaped = g_uri_unescape_string (uri, NULL);
            ptr = unescaped + 7;
        }

        if (g_file_test (ptr, G_FILE_TEST_IS_REGULAR))
        {
            self->file1 = g_file_new_for_commandline_arg (uri);
            meta_background_set_file (self->meta_background, self->file1, style);
        }
        else if (g_file_test (ptr, G_FILE_TEST_IS_DIR))
        {
            GDir *dir = g_dir_open (uri, 0, NULL);
            if (dir)
            {
                self->dir = dir;
                const char *basename = g_dir_read_name (dir);
		g_dir_rewind (dir);
                if (!basename)
                {
                    use_color = TRUE;
                    g_dir_close (self->dir);
                    self->dir = NULL;
                }
                else
                {
                    if (self->is_default && current_background)
                    {
                        while (g_strcmp0 (basename, current_background))
                        {
                            basename = g_dir_read_name (dir);
                            if (!basename)
                            {
                                g_dir_rewind (dir);
                                break;
                            }
                        }
                    }
                    cdos_background_update_animation (self);
                }
            }
            else
                use_color = TRUE;
        }
        else
            use_color = TRUE;
        g_free (unescaped);
    }
    else if (style == G_DESKTOP_BACKGROUND_STYLE_NONE || use_color)
        cdos_background_set_color_bg (self);
}

CdosBackground *
cdos_background_new (ClutterActor *container,
                     guint monitor_index,
                     gboolean vignette,
                     gboolean control_position,
                     GSettings *settings)
{
    CdosBackground *self;
    self = g_new0 (CdosBackground, 1);
    if (!self)
        return NULL;

    self->container = container;

    self->is_default = !settings;

    if (settings)
        self->settings = settings;
    else
        self->settings = get_default_settings ();
    self->vignette = vignette;
    self->monitor_index = monitor_index;
    self->control_position = control_position;
    self->register_status = 1;

    CdosGlobal *global = cdos_global_get ();
    MetaDisplay *display = cdos_global_get_display (global);
    self->display = display;
    MetaRectangle geometry;
    meta_display_get_monitor_geometry (display, monitor_index, &geometry);
    // self->monitor_changed_id = g_signal_connect (screen,"monitors-changed",
    // G_CALLBACK(cdos_background_screen_on_monitors_changed), self);
    self->settings_changed_id = g_signal_connect (self->settings, "changed", G_CALLBACK (on_settings_changed), self);
    on_settings_changed (NULL, NULL, self);

    clutter_actor_set_size (self->actor, geometry.width, geometry.height);
    clutter_actor_set_position (self->actor, geometry.x, geometry.y);

    return self;
}

/*
 * CdosBackgroundManager:
 */

void
cdos_background_manager_hide_register_watermark (CdosBackgroundManager *self)
{
    g_return_if_fail (self != NULL);

    for (GList *iter = self->backgrounds; iter; iter = iter->next)
    {
        CdosBackground *background = iter->data;
        if (background != NULL && background->watermark != NULL)
        {
            clutter_actor_hide (CLUTTER_ACTOR (background->watermark));
        }
    }
}

static void
cdos_background_manager_on_monitors_changed (MetaMonitorManager *monitor_manager, CdosBackgroundManager *self)
{
    CdosBackground *background;
    g_list_free_full (self->backgrounds, (GDestroyNotify) cdos_background_destroy);
    self->backgrounds = NULL;

    int n = meta_display_get_n_monitors (self->display);
    
    for (int i = 0; i < n; i++)
    {
        background = cdos_background_new (self->container, i, self->vignette, self->control_position, self->settings);
        self->backgrounds = g_list_prepend (self->backgrounds, background);
    }
}

CdosBackgroundManager *
cdos_background_manager_new (ClutterActor *container,
                             gboolean vignette,
                             gboolean control_position,
                             const gchar *settings_schema)
{
    CdosBackgroundManager *self = g_new0 (CdosBackgroundManager, 1);
    self->container = container;
    self->vignette = vignette;
    self->control_position = control_position;

    if (settings_schema && g_strcmp0 (settings_schema, BACKGROUND_SCHEMA))
    {
        self->settings = g_settings_new (settings_schema);
    }

    CdosGlobal *global = cdos_global_get ();
    MetaDisplay *display = cdos_global_get_display (global);
    self->display = display;
    self->monitor_manager = meta_monitor_manager_get ();
    self->monitor_changed_id = 
        g_signal_connect_after (self->monitor_manager, "monitors-changed", G_CALLBACK (cdos_background_manager_on_monitors_changed), self);
    cdos_background_manager_on_monitors_changed (self->monitor_manager, self);
    return self;
}

void
cdos_background_manager_destroy (CdosBackgroundManager *self)
{
    g_signal_handler_disconnect (self->monitor_manager, self->monitor_changed_id);

    g_list_free_full (self->backgrounds, (GDestroyNotify) cdos_background_destroy);
    self->backgrounds = NULL;

    if (self->nemo_proxy)
    {
        g_object_unref (self->nemo_proxy);
        self->nemo_proxy = NULL;
    }
    g_clear_object (&self->settings);
    g_free (self);
}
