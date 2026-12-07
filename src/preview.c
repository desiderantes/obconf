/* -*- indent-tabs-mode: nil; tab-width: 4; c-basic-offset: 4; -*-

   preview.c for ObConf, the configuration tool for Openbox
   Copyright (c) 2007        Javeed Shaikh
   Copyright (c) 2007        Dana Jansens

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   See the COPYING file for a copy of the GNU General Public License.
*/

#include "theme.h"
#include "main.h"
#include "tree.h"

#include <string.h>

#include <obrender/theme.h>
#include <gdk/gdkx.h>
#include <cairo-xlib.h>

#define PADDING 2 /* openbox does it :/ */

static void theme_pixmap_paint(RrAppearance *a, gint w, gint h)
{
    Pixmap out = rr_paint_pixmap(a, w, h);
    if (out)
        XFreePixmap(rr_display(a->inst), out);
}

static void paint_appearance_into_pixbuf(RrAppearance *a,
                                         gint w, gint h,
                                         GdkPixbuf *dest,
                                         gint dest_x, gint dest_y)
{
    Display *xdisplay = gdk_x11_get_default_xdisplay();
    GdkScreen *screen = gdk_screen_get_default();
    Visual *xvisual = gdk_x11_visual_get_xvisual(gdk_screen_get_system_visual(screen));

    theme_pixmap_paint(a, w, h);
    cairo_surface_t *surface = cairo_xlib_surface_create(xdisplay, a->pixmap,
                                                         xvisual, w, h);
    g_autoptr(GdkPixbuf) tmp = gdk_pixbuf_get_from_surface(surface, 0, 0, w, h);
    cairo_surface_destroy(surface);

    if (tmp)
        gdk_pixbuf_copy_area(tmp, 0, 0, w, h, dest, dest_x, dest_y);
}

static void fill_rect_in_pixbuf(GdkPixbuf *dest,
                                gint x, gint y, gint w, gint h,
                                guint32 pixel)
{
    if (w <= 0 || h <= 0)
        return;

    g_autoptr(GdkPixbuf) scratch = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, w, h);
    gdk_pixbuf_fill(scratch, pixel);
    gdk_pixbuf_copy_area(scratch, 0, 0, w, h, dest, x, y);
}

static guint32 rr_color_pixel(RrColor c)
{
    return (guint32)((rr_color_red(c) << 24) + (rr_color_green(c) << 16) +
                     (rr_color_blue(c) << 8) + 0xff);
}

static GdkPixbuf *preview_menu(RrTheme *theme)
{
    RrAppearance *title = theme->a_menu_title;
    RrAppearance *title_text = theme->a_menu_text_title;
    RrAppearance *menu = theme->a_menu;
    RrAppearance *background;
    RrAppearance *normal = theme->a_menu_text_normal;
    RrAppearance *disabled = theme->a_menu_text_disabled;
    RrAppearance *selected = theme->a_menu_text_selected;
    RrAppearance *bullet = theme->a_menu_bullet_normal;

    gint width, height;
    gint x, y;
    gint title_h;
    gint tw, th;
    gint bw, bh;
    gint unused;

    title_text->surface.parent = title;
    title_text->texture[0].data.text.string = "Menu";

    normal->texture[0].data.text.string = "Normal";
    disabled->texture[0].data.text.string = "Disabled";
    selected->texture[0].data.text.string = "Selected";

    /* determine window size */
    rr_min_size(normal, &width, &th);
    width += th + PADDING; /* make space for the bullet */
    width += 2 * theme->mbwidth + 2 * PADDING;

    rr_min_size(title, &tw, &title_h);
    bw = width - 2 * theme->mbwidth;
    title_h = theme->menu_title_height;

    rr_min_size(normal, &unused, &th);
    bh = th + 2 * PADDING;

    height = title_h + 3 * bh + 3 * theme->mbwidth;

    /* set border */
    GdkPixbuf *pixbuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, width, height);
    gdk_pixbuf_fill(pixbuf, rr_color_pixel(theme->menu_border_color));

    /* menu appears inside the border */
    x = y = theme->mbwidth;

    /* fill in menu appearance, used as the parent to every menu item's bg */
    th = height - 2 * theme->mbwidth;
    theme_pixmap_paint(menu, bw, th);

    /* draw title at the top of the menu background */
    title->surface.parent = theme->a_menu;
    title->surface.parentx = 0;
    title->surface.parenty = 0;
    theme_pixmap_paint(title, bw, title_h);

    /* draw title text */
    title_text->surface.parentx = 0;
    title_text->surface.parenty = 0;
    paint_appearance_into_pixbuf(title_text, bw, title_h, pixbuf, x, y);

    y += title_h + theme->mbwidth;

    /* draw background for normal entry */
    background = theme->a_menu_normal;
    background->surface.parent = menu;
    background->surface.parentx = x - theme->mbwidth;
    background->surface.parenty = y - theme->mbwidth;
    paint_appearance_into_pixbuf(background, bw, bh, pixbuf, x, y);

    /* draw normal entry */
    normal->surface.parent = background;
    normal->surface.parentx = PADDING;
    normal->surface.parenty = PADDING;
    rr_min_size(normal, &tw, &th);
    paint_appearance_into_pixbuf(normal, tw, th, pixbuf, x + PADDING, y + PADDING);

    /* draw bullet */
    rr_min_size(normal, &tw, &th);
    bullet->surface.parent = background;
    bullet->surface.parentx = bw - th;
    bullet->surface.parenty = PADDING;
    paint_appearance_into_pixbuf(bullet, th, th, pixbuf,
                                 width - theme->mbwidth - th, y + PADDING);

    y += th + 2 * PADDING;

    /* draw background for disabled entry */
    background->surface.parent = menu;
    background->surface.parentx = x - theme->mbwidth;
    background->surface.parenty = y - theme->mbwidth;
    paint_appearance_into_pixbuf(background, bw, bh, pixbuf, x, y);

    /* draw disabled entry */
    rr_min_size(disabled, &tw, &th);
    disabled->surface.parent = background;
    disabled->surface.parentx = PADDING;
    disabled->surface.parenty = PADDING;
    paint_appearance_into_pixbuf(disabled, tw, th, pixbuf, x + PADDING, y + PADDING);

    y += th + 2 * PADDING;

    /* draw background for selected entry */
    background = theme->a_menu_selected;
    background->surface.parent = menu;
    background->surface.parentx = x - theme->mbwidth;
    background->surface.parenty = y - theme->mbwidth;
    paint_appearance_into_pixbuf(background, bw, bh, pixbuf, x, y);

    /* draw selected entry */
    rr_min_size(selected, &tw, &th);
    selected->surface.parent = background;
    selected->surface.parentx = PADDING;
    selected->surface.parenty = PADDING;
    paint_appearance_into_pixbuf(selected, tw, th, pixbuf, x + PADDING, y + PADDING);

    return pixbuf;
}

static GdkPixbuf *preview_window(RrTheme *theme, const gchar *titlelayout,
                                 bool focus, gint width, gint height)
{
    RrAppearance *title = focus ? theme->a_focused_title : theme->a_unfocused_title;
    gint w, label_w, h, x, y;

    /* set border */
    GdkPixbuf *pixbuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, width, height);
    gdk_pixbuf_fill(pixbuf,
                    rr_color_pixel(focus ?
                                   theme->frame_focused_border_color :
                                   theme->frame_unfocused_border_color));

    /* title */
    w = width - 2 * theme->fbwidth;
    h = theme->title_height;
    x = y = theme->fbwidth;
    paint_appearance_into_pixbuf(title, w, h, pixbuf, x, y);

    /* calculate label width */
    label_w = width - (theme->paddingx + theme->fbwidth + 1) * 2;
    for (const gchar *layout = titlelayout; *layout; layout++) {
        switch (*layout) {
        case 'N':
            label_w -= theme->button_size + 2 + theme->paddingx + 1;
            break;
        case 'D':
        case 'S':
        case 'I':
        case 'M':
        case 'C':
            label_w -= theme->button_size + theme->paddingx + 1;
            break;
        default:
            break;
        }
    }

    x = theme->paddingx + theme->fbwidth + 1;
    y += theme->paddingy;
    for (const gchar *layout = titlelayout; *layout; layout++) {
        RrAppearance *a;

        if (*layout == 'N') {
            RrImageCache *cache = rr_image_cache_new(1);
            RrImage *icon = rr_image_new_from_data(cache,
                                                   theme->def_win_icon,
                                                   theme->def_win_icon_w,
                                                   theme->def_win_icon_h);
            a = theme->a_icon;
            rr_appearance_clear_textures(a);
            a->texture[0].type = RR_TEXTURE_IMAGE;
            a->texture[0].data.image.alpha = 0xff;
            a->texture[0].data.image.image = icon;

            a->surface.parent = title;
            a->surface.parentx = x - theme->fbwidth;
            a->surface.parenty = theme->paddingy;

            w = h = theme->button_size + 2;
            paint_appearance_into_pixbuf(a, w, h, pixbuf, x, y);

            rr_appearance_clear_textures(a);
            rr_image_unref(icon);
            rr_image_cache_unref(cache);

            x += theme->button_size + 2 + theme->paddingx + 1;
        } else if (*layout == 'L') {
            a = focus ? theme->a_focused_label : theme->a_unfocused_label;
            a->texture[0].data.text.string = focus ? "Active" : "Inactive";

            a->surface.parent = title;
            a->surface.parentx = x - theme->fbwidth;
            a->surface.parenty = theme->paddingy;
            w = label_w;
            h = theme->label_height;
            paint_appearance_into_pixbuf(a, w, h, pixbuf, x, y);

            x += w + theme->paddingx + 1;
        } else {
            switch (*layout) {
            case 'D':
                a = focus ?
                    theme->btn_desk->a_focused_unpressed :
                    theme->btn_desk->a_unfocused_unpressed;
                break;
            case 'S':
                a = focus ?
                    theme->btn_shade->a_focused_unpressed :
                    theme->btn_shade->a_unfocused_unpressed;
                break;
            case 'I':
                a = focus ?
                    theme->btn_iconify->a_focused_unpressed :
                    theme->btn_iconify->a_unfocused_unpressed;
                break;
            case 'M':
                a = focus ?
                    theme->btn_max->a_focused_unpressed :
                    theme->btn_max->a_unfocused_unpressed;
                break;
            case 'C':
                a = focus ?
                    theme->btn_close->a_focused_unpressed :
                    theme->btn_close->a_unfocused_unpressed;
                break;
            default:
                continue;
            }

            a->surface.parent = title;
            a->surface.parentx = x - theme->fbwidth;
            a->surface.parenty = theme->paddingy + 1;

            w = h = theme->button_size;
            /* use y + 1 because these buttons should be centered wrt the label */
            paint_appearance_into_pixbuf(a, w, h, pixbuf, x, y + 1);

            x += theme->button_size + theme->paddingx + 1;
        }
    }

    if (theme->handle_height) {
        RrAppearance *handle = focus ? theme->a_focused_handle : theme->a_unfocused_handle;
        x = 2 * theme->fbwidth + theme->grip_width;
        y = height - theme->fbwidth - theme->handle_height;
        w = width - 4 * theme->fbwidth - 2 * theme->grip_width;
        h = theme->handle_height;

        paint_appearance_into_pixbuf(handle, w, h, pixbuf, x, y);

        /* paint full-width handle as parent for grips */
        theme_pixmap_paint(handle, width, h);

        RrAppearance *grip = focus ? theme->a_focused_grip : theme->a_unfocused_grip;
        grip->surface.parent = handle;
        w = theme->grip_width;

        /* left and right grips */
        paint_appearance_into_pixbuf(grip, w, h, pixbuf, theme->fbwidth, y);
        paint_appearance_into_pixbuf(grip, w, h, pixbuf,
                                     width - theme->fbwidth - theme->grip_width, y);
    }

    /* title separator colour */
    fill_rect_in_pixbuf(pixbuf,
                        theme->fbwidth,
                        theme->fbwidth + theme->title_height,
                        width - 2 * theme->fbwidth,
                        theme->fbwidth,
                        rr_color_pixel(focus ?
                                       theme->title_separator_focused_color :
                                       theme->title_separator_unfocused_color));

    /* client border and interior */
    x = theme->fbwidth;
    y = theme->title_height + 2 * theme->fbwidth;
    w = width - 2 * theme->fbwidth;
    h = height - theme->title_height - 3 * theme->fbwidth -
        (theme->handle_height ? (theme->fbwidth + theme->handle_height) : 0);

    fill_rect_in_pixbuf(pixbuf, x, y, w, h,
                        rr_color_pixel(focus ?
                                       theme->cb_focused_color :
                                       theme->cb_unfocused_color));

    fill_rect_in_pixbuf(pixbuf,
                        x + theme->cbwidthx,
                        y + theme->cbwidthy,
                        w - 2 * theme->cbwidthx,
                        h - 2 * theme->cbwidthy,
                        0xffffffff);

    return pixbuf;
}

static gint theme_label_width(RrTheme *theme, bool active)
{
    RrAppearance *label;

    if (active) {
        label = theme->a_focused_label;
        label->texture[0].data.text.string = "Active";
    } else {
        label = theme->a_unfocused_label;
        label->texture[0].data.text.string = "Inactive";
    }

    return rr_min_width(label);
}

static gint theme_window_min_width(RrTheme *theme, const gchar *titlelayout)
{
    gint numbuttons = (gint)strlen(titlelayout);
    gint w = 2 * theme->fbwidth + (numbuttons + 3) * (theme->paddingx + 1);

    if (g_strrstr(titlelayout, "L")) {
        numbuttons--;
        w += MAX(theme_label_width(theme, true),
                 theme_label_width(theme, false));
    }

    w += theme->button_size * numbuttons;

    return w;
}

GdkPixbuf *preview_theme(const gchar *name, const gchar *titlelayout,
                         RrFont *active_window_font,
                         RrFont *inactive_window_font,
                         RrFont *menu_title_font,
                         RrFont *menu_item_font,
                         RrFont *osd_active_font,
                         RrFont *osd_inactive_font)
{
    RrTheme *theme = rr_theme_new(rrinst, name, false,
                                  active_window_font, inactive_window_font,
                                  menu_title_font, menu_item_font,
                                  osd_active_font, osd_inactive_font);
    if (!theme)
        return nullptr;

    g_autoptr(GdkPixbuf) menu = preview_menu(theme);
    gint window_w = theme_window_min_width(theme, titlelayout);
    gint menu_w = gdk_pixbuf_get_width(menu);
    gint h = gdk_pixbuf_get_height(menu);
    gint w = MAX(window_w, menu_w) + 20;

    if (!window_w)
        window_w = menu_w;

    GdkPixbuf *preview = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8,
                                        w, h + 2 * (theme->title_height + 5) + 1);
    gdk_pixbuf_fill(preview, 0);

    g_autoptr(GdkPixbuf) unfocused = preview_window(theme, titlelayout, false, window_w, h);
    gdk_pixbuf_copy_area(unfocused, 0, 0, window_w, h, preview, 20, 0);

    g_autoptr(GdkPixbuf) focused = preview_window(theme, titlelayout, true, window_w, h);
    gdk_pixbuf_copy_area(focused, 0, 0, window_w, h,
                         preview, 10, theme->title_height + 5);

    gdk_pixbuf_copy_area(menu, 0, 0, menu_w, h,
                         preview, 0, 2 * (theme->title_height + 5));

    rr_theme_free(theme);

    return preview;
}
