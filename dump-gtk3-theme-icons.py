#!/usr/bin/env python3
import os
import shutil
import argparse
import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk
from base64 import b64decode

def copy_file(line, filename):
    line = line.split("file://", maxsplit=1)[1]
    line = line.split(')', maxsplit=1)[0]
    try:
        filename = filename + "-" + os.path.basename(line)
        print(f"create file {filename}")
        shutil.copy2(line, filename)
    except:
        print(f"cannot copy file {line}")

def create_png(line, filename):
    line = line.split("base64,", maxsplit=1)[1]
    line = line.split('\"', maxsplit=1)[0]
    try:
        image = b64decode(line)
    except:
        print(f"could not decode image for {filename}")
        return
    print(f"creating png for {filename}")
    with open(filename, 'wb') as f:
        f.write(image)

def create_icons(lines):
    index=0
    for line in lines:
        if "image/png" in line:
            create_png(line, "icon-" + str(index) + ".png")
        elif "file://" in line:
            copy_file(line, "icon-" + str(index))
        index += 1

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--theme", help="Specify gtk theme name to parse")
    args = parser.parse_args()
    css = Gtk.CssProvider.get_named(args.theme).to_string()
    lines = css.split("\n")
    create_icons(lines)

if __name__ == '__main__':
    main()
