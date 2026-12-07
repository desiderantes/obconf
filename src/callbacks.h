#pragma once

#include <gtk/gtk.h>

/* about.c */
void on_about_clicked(void);
void on_about_response(GtkDialog *dialog, gint response_id);
gboolean on_about_window_delete_event(void);

/* main.c */
gboolean on_main_window_delete_event(GtkWidget *w, GdkEvent *e, gpointer d);
void on_close_clicked(void);

/* theme.c */
void on_install_theme_clicked(GtkButton *w, gpointer data);
void on_theme_archive_clicked(GtkButton *w, gpointer data);

/* appearance.c */
void on_window_border_toggled(GtkToggleButton *w, gpointer data);
void on_animate_iconify_toggled(GtkToggleButton *w, gpointer data);
void on_title_layout_changed(GtkEntry *w, gpointer data);
void on_font_active_font_set(GtkFontButton *w, gpointer data);
void on_font_inactive_font_set(GtkFontButton *w, gpointer data);
void on_font_menu_header_font_set(GtkFontButton *w, gpointer data);
void on_font_menu_item_font_set(GtkFontButton *w, gpointer data);
void on_font_active_display_font_set(GtkFontButton *w, gpointer data);
void on_font_inactive_display_font_set(GtkFontButton *w, gpointer data);

/* windows.c */
void on_focus_new_toggled(GtkToggleButton *w, gpointer data);
void on_place_mouse_toggled(GtkToggleButton *w, gpointer data);
void on_place_active_popup_changed(GtkComboBox *w, gpointer data);
void on_primary_monitor_changed(GtkComboBox *w, gpointer data);
void on_fixed_monitor_changed(GtkComboBox *w, gpointer data);

/* moveresize.c */
void on_resist_window_value_changed(GtkSpinButton *w, gpointer data);
void on_resist_edge_value_changed(GtkSpinButton *w, gpointer data);
void on_resize_contents_toggled(GtkToggleButton *w, gpointer data);
void on_resize_popup_changed(GtkComboBox *w, gpointer data);
void on_drag_threshold_value_changed(GtkSpinButton *w, gpointer data);
void on_resize_position_changed(GtkComboBox *w, gpointer data);
void on_fixed_x_position_changed(GtkComboBox *w, gpointer data);
void on_fixed_y_position_changed(GtkComboBox *w, gpointer data);
void on_fixed_x_pos_value_changed(GtkSpinButton *w, gpointer data);
void on_fixed_y_pos_value_changed(GtkSpinButton *w, gpointer data);
void on_warp_edge_toggled(GtkToggleButton *w, gpointer data);
void on_warp_edge_time_value_changed(GtkSpinButton *w, gpointer data);
void on_pointer_barriers_toggled(GtkToggleButton *w, gpointer data);
void on_pointer_barriers_size_value_changed(GtkSpinButton *w, gpointer data);

/* mouse.c */
void on_focus_mouse_toggled(GtkToggleButton *w, gpointer data);
void on_focus_delay_value_changed(GtkSpinButton *w, gpointer data);
void on_focus_raise_toggled(GtkToggleButton *w, gpointer data);
void on_focus_notlast_toggled(GtkToggleButton *w, gpointer data);
void on_focus_under_mouse_toggled(GtkToggleButton *w, gpointer data);
void on_titlebar_doubleclick_changed(GtkComboBox *w, gpointer data);
void on_doubleclick_time_value_changed(GtkSpinButton *w, gpointer data);

/* desktops.c */
void on_desktop_num_value_changed(GtkSpinButton *w, gpointer data);
void on_desktop_popup_toggled(GtkToggleButton *w, gpointer data);
void on_desktop_popup_time_value_changed(GtkSpinButton *w, gpointer data);

/* margins.c */
void on_margins_left_value_changed(GtkSpinButton *w, gpointer data);
void on_margins_right_value_changed(GtkSpinButton *w, gpointer data);
void on_margins_top_value_changed(GtkSpinButton *w, gpointer data);
void on_margins_bottom_value_changed(GtkSpinButton *w, gpointer data);

/* dock.c */
void on_dock_position_changed(GtkComboBox *w, gpointer data);
void on_dock_float_x_value_changed(GtkSpinButton *w, gpointer data);
void on_dock_float_y_value_changed(GtkSpinButton *w, gpointer data);
void on_dock_stacking_top_toggled(GtkToggleButton *w, gpointer data);
void on_dock_stacking_normal_toggled(GtkToggleButton *w, gpointer data);
void on_dock_stacking_bottom_toggled(GtkToggleButton *w, gpointer data);
void on_dock_direction_changed(GtkComboBox *w, gpointer data);
void on_dock_nostrut_toggled(GtkToggleButton *w, gpointer data);
void on_dock_hide_toggled(GtkToggleButton *w, gpointer data);
void on_dock_hide_delay_value_changed(GtkSpinButton *w, gpointer data);
void on_dock_show_delay_value_changed(GtkSpinButton *w, gpointer data);

static inline void register_builder_callbacks(GtkBuilder *b)
{
    gtk_builder_add_callback_symbols(
        b,
        "on_about_clicked", G_CALLBACK(on_about_clicked),
        "on_about_response", G_CALLBACK(on_about_response),
        "on_about_window_delete_event", G_CALLBACK(on_about_window_delete_event),
        "on_main_window_delete_event", G_CALLBACK(on_main_window_delete_event),
        "on_close_clicked", G_CALLBACK(on_close_clicked),
        "on_install_theme_clicked", G_CALLBACK(on_install_theme_clicked),
        "on_theme_archive_clicked", G_CALLBACK(on_theme_archive_clicked),
        "on_window_border_toggled", G_CALLBACK(on_window_border_toggled),
        "on_animate_iconify_toggled", G_CALLBACK(on_animate_iconify_toggled),
        "on_title_layout_changed", G_CALLBACK(on_title_layout_changed),
        "on_font_active_font_set", G_CALLBACK(on_font_active_font_set),
        "on_font_inactive_font_set", G_CALLBACK(on_font_inactive_font_set),
        "on_font_menu_header_font_set", G_CALLBACK(on_font_menu_header_font_set),
        "on_font_menu_item_font_set", G_CALLBACK(on_font_menu_item_font_set),
        "on_font_active_display_font_set", G_CALLBACK(on_font_active_display_font_set),
        "on_font_inactive_display_font_set", G_CALLBACK(on_font_inactive_display_font_set),
        "on_focus_new_toggled", G_CALLBACK(on_focus_new_toggled),
        "on_place_mouse_toggled", G_CALLBACK(on_place_mouse_toggled),
        "on_place_active_popup_changed", G_CALLBACK(on_place_active_popup_changed),
        "on_primary_monitor_changed", G_CALLBACK(on_primary_monitor_changed),
        "on_fixed_monitor_changed", G_CALLBACK(on_fixed_monitor_changed),
        "on_resist_window_value_changed", G_CALLBACK(on_resist_window_value_changed),
        "on_resist_edge_value_changed", G_CALLBACK(on_resist_edge_value_changed),
        "on_resize_contents_toggled", G_CALLBACK(on_resize_contents_toggled),
        "on_resize_popup_changed", G_CALLBACK(on_resize_popup_changed),
        "on_drag_threshold_value_changed", G_CALLBACK(on_drag_threshold_value_changed),
        "on_resize_position_changed", G_CALLBACK(on_resize_position_changed),
        "on_fixed_x_position_changed", G_CALLBACK(on_fixed_x_position_changed),
        "on_fixed_y_position_changed", G_CALLBACK(on_fixed_y_position_changed),
        "on_fixed_x_pos_value_changed", G_CALLBACK(on_fixed_x_pos_value_changed),
        "on_fixed_y_pos_value_changed", G_CALLBACK(on_fixed_y_pos_value_changed),
        "on_warp_edge_toggled", G_CALLBACK(on_warp_edge_toggled),
        "on_warp_edge_time_value_changed", G_CALLBACK(on_warp_edge_time_value_changed),
        "on_pointer_barriers_toggled", G_CALLBACK(on_pointer_barriers_toggled),
        "on_pointer_barriers_size_value_changed", G_CALLBACK(on_pointer_barriers_size_value_changed),
        "on_focus_mouse_toggled", G_CALLBACK(on_focus_mouse_toggled),
        "on_focus_delay_value_changed", G_CALLBACK(on_focus_delay_value_changed),
        "on_focus_raise_toggled", G_CALLBACK(on_focus_raise_toggled),
        "on_focus_notlast_toggled", G_CALLBACK(on_focus_notlast_toggled),
        "on_focus_under_mouse_toggled", G_CALLBACK(on_focus_under_mouse_toggled),
        "on_titlebar_doubleclick_changed", G_CALLBACK(on_titlebar_doubleclick_changed),
        "on_doubleclick_time_value_changed", G_CALLBACK(on_doubleclick_time_value_changed),
        "on_desktop_num_value_changed", G_CALLBACK(on_desktop_num_value_changed),
        "on_desktop_popup_toggled", G_CALLBACK(on_desktop_popup_toggled),
        "on_desktop_popup_time_value_changed", G_CALLBACK(on_desktop_popup_time_value_changed),
        "on_margins_left_value_changed", G_CALLBACK(on_margins_left_value_changed),
        "on_margins_right_value_changed", G_CALLBACK(on_margins_right_value_changed),
        "on_margins_top_value_changed", G_CALLBACK(on_margins_top_value_changed),
        "on_margins_bottom_value_changed", G_CALLBACK(on_margins_bottom_value_changed),
        "on_dock_position_changed", G_CALLBACK(on_dock_position_changed),
        "on_dock_float_x_value_changed", G_CALLBACK(on_dock_float_x_value_changed),
        "on_dock_float_y_value_changed", G_CALLBACK(on_dock_float_y_value_changed),
        "on_dock_stacking_top_toggled", G_CALLBACK(on_dock_stacking_top_toggled),
        "on_dock_stacking_normal_toggled", G_CALLBACK(on_dock_stacking_normal_toggled),
        "on_dock_stacking_bottom_toggled", G_CALLBACK(on_dock_stacking_bottom_toggled),
        "on_dock_direction_changed", G_CALLBACK(on_dock_direction_changed),
        "on_dock_nostrut_toggled", G_CALLBACK(on_dock_nostrut_toggled),
        "on_dock_hide_toggled", G_CALLBACK(on_dock_hide_toggled),
        "on_dock_hide_delay_value_changed", G_CALLBACK(on_dock_hide_delay_value_changed),
        "on_dock_show_delay_value_changed", G_CALLBACK(on_dock_show_delay_value_changed),
        nullptr);
}
