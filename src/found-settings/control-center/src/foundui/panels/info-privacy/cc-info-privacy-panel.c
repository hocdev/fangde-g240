/* -*- mode: C; c-file-style: "gnu"; indent-tabs-mode: nil; -*-
 *
 * Copyright (C) 2019 Purism SPC
 * Copyright (C) 2017 Mohammed Sadiq <sadiq@sadiqpk.org>
 * Copyright (C) 2010 Red Hat, Inc
 * Copyright (C) 2008 William Jon McCann <jmccann@redhat.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <config.h>

#include <glib.h>
#include <glib/gi18n.h>

#include "cc-info-privacy-panel.h"
#include "cc-info-privacy-resources.h"

struct _CcInfoPrivacyPanel
{
  CcPanel          parent_instance;

  GtkTextBuffer   *textbuffer1;
};

G_DEFINE_TYPE (CcInfoPrivacyPanel, cc_info_privacy_panel, CC_TYPE_PANEL)

static void
cc_info_privacy_panel_finalize (GObject *object)
{
  G_OBJECT_CLASS (cc_info_privacy_panel_parent_class)->finalize (object);
}

static void
cc_info_privacy_panel_dispose (GObject *object)
{
  G_OBJECT_CLASS (cc_info_privacy_panel_parent_class)->dispose (object);
}

static void
cc_info_privacy_panel_class_init (CcInfoPrivacyPanelClass *klass)
{
  GObjectClass    *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass  *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = cc_info_privacy_panel_finalize;
  object_class->dispose = cc_info_privacy_panel_dispose;

  gtk_widget_class_set_template_from_resource (widget_class, "/org/gnome/control-center/info-privacy/cc-info-privacy-panel.ui");

  gtk_widget_class_bind_template_child (widget_class, CcInfoPrivacyPanel, textbuffer1);
}

static void
set_center_line (CcInfoPrivacyPanel *self, gint line_number)
{
  GtkTextIter  start_iter;
  GtkTextIter  end_iter;
  GtkTextTag  *tag;
  gint         chars_in_line;

  if (line_number < 1 || line_number > gtk_text_buffer_get_line_count (self->textbuffer1))
    return;

  gtk_text_buffer_get_iter_at_line (self->textbuffer1,
                                    &start_iter,
                                    line_number - 1);

  chars_in_line = gtk_text_iter_get_chars_in_line (&start_iter);
  if (chars_in_line <= 1)
    return;

  gtk_text_buffer_get_iter_at_line_offset (self->textbuffer1,
                                           &end_iter,
                                           line_number - 1,
                                           chars_in_line - 1);

  tag = gtk_text_buffer_create_tag (self->textbuffer1,
                                    NULL,
                                    "justification",
                                    GTK_JUSTIFY_CENTER,
                                    NULL);

  gtk_text_buffer_apply_tag (self->textbuffer1, tag, &start_iter, &end_iter);
}

static gchar *
load_localized_license_text (const gchar *prefix)
{
  const gchar * const *langs = g_get_language_names ();
  const gchar *preferred = NULL;
  const gchar *candidates[4];
  gsize n_candidates = 0;

  for (gsize i = 0; langs != NULL && langs[i] != NULL; i++)
    {
      if (g_str_has_prefix (langs[i], "vi"))
        {
          preferred = "vi_VN";
          break;
        }
      if (g_str_has_prefix (langs[i], "en"))
        {
          preferred = "en_US";
          break;
        }
      if (g_str_has_prefix (langs[i], "zh"))
        {
          preferred = "zh_CN";
          break;
        }
    }

  if (preferred != NULL)
    candidates[n_candidates++] = preferred;
  candidates[n_candidates++] = "en_US";
  candidates[n_candidates++] = "vi_VN";
  candidates[n_candidates++] = "zh_CN";

  for (gsize i = 0; i < n_candidates; i++)
    {
      g_autofree gchar *path = g_strdup_printf ("/usr/share/licenses/%s_%s.txt", prefix, candidates[i]);
      gchar *contents = NULL;

      if (g_file_get_contents (path, &contents, NULL, NULL))
        return contents;
    }

  return NULL;
}

static void
cc_info_privacy_panel_init (CcInfoPrivacyPanel *self)
{
  g_autofree gchar *license = NULL;

  g_resources_register (cc_info_privacy_get_resource ());
  gtk_widget_init_template (GTK_WIDGET (self));

  license = load_localized_license_text ("privacy-policy");
  if (license != NULL)
    {
      gtk_text_buffer_set_text (self->textbuffer1, license, -1);
      set_center_line (self, 1);
      set_center_line (self, 2);
    }
}
