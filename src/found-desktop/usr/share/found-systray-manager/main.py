#!/usr/bin/python3
import gettext
import json
import os
import os.path
import sys

import gi
gi.require_version('Gtk', '3.0')
from gi.repository import Gdk, Gio, GLib, Gtk

gettext.bindtextdomain('found-desktop', '/usr/share/locale')
gettext.textdomain('found-desktop')
_ = gettext.gettext

SCHEMA = "org.cdos"

home = os.path.expanduser("~")


class Client:
    def run(self):
        try:
            proxy = Gio.DBusProxy.new_for_bus_sync(
                Gio.BusType.SYSTEM,
                Gio.DBusProxyFlags.NONE,
                None,
                "org.freedesktop.UPower",
                "/org/freedesktop/UPower/devices/DisplayDevice",
                "org.freedesktop.DBus.Properties",
                None,
            )
            res = proxy.call_sync(
                "Get",
                GLib.Variant("(ss)", ("org.freedesktop.UPower.Device", "PowerSupply")),
                Gio.DBusCallFlags.NONE,
                1000,
                None,
            )
            return bool(res.unpack()[0])
        except Exception:
            return False


class GroupedManager:
    def __init__(self):
        self.settings = Gio.Settings.new(SCHEMA)
        self.grouped_list = list(self.settings.get_strv('grouped-applets'))
        self.settings.connect("changed", self._reload)

        window = Gtk.Window()
        window.set_size_request(480, 480)
        window.set_position(Gtk.WindowPosition.CENTER)
        window.set_title(_("Systray Settings"))
        window.set_default_icon_name("preferences-system")
        window.connect("destroy", lambda q: Gtk.main_quit())

        self.set_theme('/usr/share/found-systray-manager/style.css')
        self.body = Gtk.ScrolledWindow()
        self.body.get_style_context().add_class('traygroup-box')
        self.body.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)

        self.listBox = Gtk.ListBox()
        self.listBox.get_style_context().add_class("traygroup-listbox")
        self.listBox.set_selection_mode(Gtk.SelectionMode.NONE)

        self.body.add(self.listBox)
        window.add(self.body)

        self._load()
        window.show_all()
        Gtk.main()

    def _load(self):
        for child in self.listBox.get_children():
            self.listBox.remove(child)

        exclude = [
            'show-desktop@cdos.org',
            'systray@cdos.org',
            'menu@cdos.org',
            'scale@cdos.org',
            'window-list@cdos.org',
            'calendar@cdos.org',
            'grouped-applets@cdos.org',
            'removable-drives@cdos.org',
        ]
        enabled_applets = self.settings.get_strv('enabled-applets')
        self.grouped_list = list(self.settings.get_strv('grouped-applets'))
        enable_feedback = (
            self.settings.get_boolean('enable-feedback')
            if 'enable-feedback' in self.settings.list_keys()
            else False
        )
        has_power_supply = Client().run()

        for element in enabled_applets:
            parts = element.split(':')
            if len(parts) < 3:
                continue
            box = parts[0]
            uuid = parts[2]
            if uuid in exclude:
                continue
            if not enable_feedback and uuid == 'feedback@cdos.org':
                continue
            if uuid == 'power-menu@cdos.org':
                continue
            metadata = self.get_metadata(uuid)
            if not metadata:
                continue

            it = Gtk.ListBoxRow()
            item = Gtk.Box()
            it.add(item)
            it.get_style_context().add_class("traygroup-listbox-item")
            it.set_size_request(480, 50)

            selectText = Gtk.ComboBoxText()
            selectText.get_style_context().add_class("traygroup-listbox-item-select")
            selectText.set_name(uuid)

            name = metadata.get('name') or uuid

            itemName = Gtk.Label(label=_(name))
            itemName.get_style_context().add_class("traygroup-listbox-item-label")
            item.pack_start(itemName, False, False, 5)
            item.pack_end(selectText, False, False, 0)
            selectText.set_size_request(140, 30)

            if uuid in self.grouped_list:
                selectText.append("group", _("In Group"))
                selectText.append("panel", _("On Panel"))
            elif box == "right" and uuid not in exclude:
                selectText.append("panel", _("On Panel"))
                selectText.append("group", _("In Group"))
            selectText.set_active(0)

            if uuid == "power@cdos.org" and not has_power_supply:
                selectText.set_sensitive(False)

            selectText.set_margin_end(10)

            self.listBox.insert(it, -1)
            selectText.connect("changed", self.combo_changed)

        self.listBox.show_all()

    def _reload(self, settings, key):
        if key == "enabled-applets":
            self._load()

    def combo_changed(self, data):
        selectedId = data.get_active_id()
        uuid = data.get_name()
        if selectedId == "group":
            if uuid not in self.grouped_list:
                self.grouped_list.append(uuid)
        elif selectedId == "panel":
            if uuid in self.grouped_list:
                self.grouped_list.remove(uuid)
        self.settings.set_strv('grouped-applets', list(dict.fromkeys(self.grouped_list)))

    def set_theme(self, file_theme):
        if not os.path.exists(file_theme):
            return
        screen = Gdk.Screen.get_default()
        provider = Gtk.CssProvider()
        provider.load_from_path(file_theme)
        Gtk.StyleContext.add_provider_for_screen(
            screen, provider, Gtk.STYLE_PROVIDER_PRIORITY_USER
        )

    def get_metadata(self, uuid):
        collection_type = "applet"
        metadata = self.load_metadata_in(
            '%s/.local/share/found/%ss/%s' % (home, collection_type, uuid)
        )
        if not metadata:
            metadata = self.load_metadata_in(
                '/usr/share/found-desktop/%ss/%s' % (collection_type, uuid)
            )
        return metadata

    def load_metadata_in(self, directory):
        metadata_path = os.path.join(directory, "metadata.json")
        if os.path.isfile(metadata_path):
            with open(metadata_path, 'r', encoding='utf-8') as f:
                return json.load(f)
        return {}


if __name__ == "__main__":
    app = GroupedManager()
