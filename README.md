I have tried to parse Gtk themes with the aim of auto-generating labwc ones,
but results have not been encouraging.

First of all, parsing Gtk themes is hard. They are CSS-like but do not appear
to be designed for external parsing. Quite a lot can be obtained from Gtk3, but
with Gtk4 (particularly from 4.22) it is getting quite inpractical.

See also:

- [labwc-gtktheme]

[labwc-gtktheme]: https://github.com/labwc/labwc-gtktheme

For labwc I was particularly interested in obtaining the titlebar icons. I
tried three approaches; each failed as outlined below:

a. Call the CSS provider and parse that manually. It's not too hard to get some
   basic colors this way, but titlebar icons are only sometimes included and
   there does not appear to be a consistent way of getting pressed/hover
   effects.
b. Instantiate a style context and query via for example
   `gtk_style_context_lookup_color()`. GTK 4 removed many related, direct
   getters, but we could get some base colors this way, for instance
   `headerbar_bg_color` and `headerbar_fg_color`. Interestingly, though with
   Gtk 4.20 quering `gtk_icon_theme_lookup_icon()` against
   `window-minimize-symbolic` (and similar) does not work.
c. Snapshot by doing a render and sample. I tried creating a `GtkHeaderBar` and
   inspecting it with a `GdkPaintable` but could not capture all states.

