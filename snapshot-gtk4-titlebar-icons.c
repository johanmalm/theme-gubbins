#include <gtk/gtk.h>
#include <graphene.h>
#include <stdio.h>

static GdkTexture *render_node_to_texture(GskRenderNode *node, int width, int height)
{
	GdkDisplay *display = gdk_display_get_default();
	GdkSurface *surface = gdk_surface_new_toplevel(display);
	GskRenderer *renderer = gsk_renderer_new_for_surface(surface);
	graphene_rect_t bounds = GRAPHENE_RECT_INIT(0, 0, width, height);
	GdkTexture *texture = gsk_renderer_render_texture(renderer, node, &bounds);
	gsk_renderer_unrealize(renderer);
	g_object_unref(renderer);
	g_object_unref(surface);
	return texture;
}

static GdkTexture *snapshot_widget(GtkWidget *widget)
{
	int w = gtk_widget_get_width(widget);
	int h = gtk_widget_get_height(widget);

	if (w <= 0 || h <= 0) {
		g_warning("Widget has invalid size %dx%d", w, h);
		return NULL;
	}
	GdkPaintable *paintable = gtk_widget_paintable_new(widget);
	GtkSnapshot *snapshot = gtk_snapshot_new();
	gdk_paintable_snapshot(paintable, snapshot, w, h);
	GskRenderNode *node = gtk_snapshot_free_to_node(snapshot);
	g_object_unref(paintable);
	if (!node) {
		g_warning("No render node produced");
		return NULL;
	}
	GdkTexture *texture = render_node_to_texture(node, w, h);
	gsk_render_node_unref(node);
	return texture;
}

static void save_texture_as_png(GdkTexture *texture, const char *filename)
{
	int w = gdk_texture_get_width(texture);
	int h = gdk_texture_get_height(texture);

	gsize stride = w * 4;
	guchar *data = g_malloc(h * stride);
	gdk_texture_download(texture, data, stride);
	GdkPixbuf *pixbuf = gdk_pixbuf_new_from_data(data, GDK_COLORSPACE_RGB,
			TRUE, 8, w, h, stride, NULL, NULL);
	gdk_pixbuf_save(pixbuf, filename, "png", NULL, NULL);
	g_object_unref(pixbuf);
	g_free(data);
}

static GtkWidget *create_csd_button(const char *icon_name, const char *css_class)
{
	GtkWidget *btn = gtk_button_new();
	GtkWidget *img = gtk_image_new_from_icon_name(icon_name);
	gtk_button_set_child(GTK_BUTTON(btn), img);
	gtk_widget_add_css_class(btn, "image-button");
	gtk_widget_add_css_class(btn, css_class);
	gtk_widget_set_size_request(btn, 32, 32);
	return btn;
}

int main(void)
{
	gtk_init();

	/* Create small window to host buttons */
	GtkWidget *window = gtk_window_new();
	gtk_window_set_default_size(GTK_WINDOW(window), 1, 1);
	gtk_window_present(GTK_WINDOW(window));

	const char *icons[3] = {
		"window-close-symbolic",
		"window-minimize-symbolic",
		"window-maximize-symbolic"
	};
	const char *classes[3] = {"close", "minimize", "maximize"};

	for (int i = 0; i < 3; i++) {
		GtkWidget *btn = create_csd_button(icons[i], classes[i]);
		gtk_window_set_child(GTK_WINDOW(window), btn);

		/* Force layout/realisation */
		while (g_main_context_iteration(NULL, FALSE)) {
			; /* no-op */
		}

		gtk_widget_unset_state_flags(btn, GTK_STATE_FLAG_PRELIGHT | GTK_STATE_FLAG_ACTIVE);
		gtk_widget_set_state_flags(btn, GTK_STATE_FLAG_NORMAL, TRUE);
		GdkTexture *tex = snapshot_widget(btn);
		if (tex) {
			char filename[128];
			snprintf(filename, sizeof(filename), "%s-normal.png", classes[i]);
			save_texture_as_png(tex, filename);
			g_object_unref(tex);
		}

		/* Hover state */
		gtk_widget_unset_state_flags(btn, GTK_STATE_FLAG_NORMAL | GTK_STATE_FLAG_ACTIVE);
		gtk_widget_set_state_flags(btn, GTK_STATE_FLAG_PRELIGHT, TRUE);
		tex = snapshot_widget(btn);
		if (tex) {
			char filename[128];
			snprintf(filename, sizeof(filename), "%s-hover.png", classes[i]);
			save_texture_as_png(tex, filename);
			g_object_unref(tex);
		}

		/* Pressed state */
		gtk_widget_unset_state_flags(btn, GTK_STATE_FLAG_NORMAL | GTK_STATE_FLAG_PRELIGHT);
		gtk_widget_set_state_flags(btn, GTK_STATE_FLAG_ACTIVE, TRUE);
		tex = snapshot_widget(btn);
		if (tex) {
			char filename[128];
			snprintf(filename, sizeof(filename), "%s-pressed.png", classes[i]);
			save_texture_as_png(tex, filename);
			g_object_unref(tex);
		}

		gtk_window_set_child(GTK_WINDOW(window), NULL);
		g_object_unref(btn);
	}

	g_object_unref(window);
	return 0;
}
