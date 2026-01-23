#!/usr/bin/env python3
import argparse
import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk

parser = argparse.ArgumentParser(prog="provide-gtk3-css")
parser.add_argument("--theme", help="Specify gtk theme name to parse")
args = parser.parse_args()
css = Gtk.CssProvider.get_named(args.theme).to_string()
print (css)

