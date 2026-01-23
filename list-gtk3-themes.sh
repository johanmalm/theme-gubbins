#!/bin/sh

for path in /usr/share/themes/*
do
	[ -d $path/gtk-3.0 ] && printf '%b\n' "$(basename $path)"
done
