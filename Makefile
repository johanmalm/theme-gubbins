all:
	g++ -o parse-gtk-css parse-gtk-css.cc
	gcc snapshot-gtk4-titlebar-icons.c `pkg-config --cflags --libs gtk4 gdk-pixbuf-2.0` -o snapshot-gtk4-titlebar-icons
