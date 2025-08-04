#include <string.h>
#include <gtk/gtk.h>
#include <libxfce4ui/libxfce4ui.h>
#include <libxfce4panel/libxfce4panel.h>
#include "xfce-ha-display.h"
#include "dialogs.h"

static void configureResponse(GtkWidget *dialog, gint response, haPlugin *home_assistant) {
	// help button
	if (response == GTK_RESPONSE_HELP) {
		g_spawn_command_line_async("exo-open --launch WebBrowser https://github.com/purpledalek/xfce-ha-display", NULL);
	}
	else {
		// save ip address
		GtkWidget *ipAddrEntry = g_object_get_data(G_OBJECT(dialog), "ipAddr");
	 	g_free(home_assistant->ipAddr);
		home_assistant->ipAddr = g_strdup(gtk_entry_get_text(GTK_ENTRY(ipAddrEntry)));

		// save token
		GtkWidget *tokenEntry = g_object_get_data(G_OBJECT(dialog), "token");
		g_free(home_assistant->token);
		home_assistant->token = g_strdup(gtk_entry_get_text(GTK_ENTRY(tokenEntry)));

		// save entity
		GtkWidget *entityEntry = g_object_get_data(G_OBJECT(dialog), "entity");
		g_free(home_assistant->entity);
		home_assistant->entity = g_strdup(gtk_entry_get_text(GTK_ENTRY(entityEntry)));

		// save suffix
		GtkWidget *suffixEntry = g_object_get_data(G_OBJECT(dialog), "suffix");
		g_free(home_assistant->suffix);
		home_assistant->suffix = g_strdup(gtk_entry_get_text(GTK_ENTRY(suffixEntry)));

		// save refresh time
		GtkWidget *intervalEntry = g_object_get_data(G_OBJECT(dialog), "interval");
		g_free(home_assistant->interval);
		home_assistant->interval = g_strdup(gtk_entry_get_text(GTK_ENTRY(intervalEntry)));

		// clean up
		g_object_set_data(G_OBJECT(home_assistant->plugin), "dialog", NULL);
		xfce_panel_plugin_unblock_menu(home_assistant->plugin);
		saveSettings(home_assistant->plugin, home_assistant);
		gtk_widget_destroy(dialog);
		system("xfce4-panel -r"); // THIS IS A LOAD BEARING HACK!! DO NOT REMOVE!!
	}
}

static void fontSet(GtkFontButton *button, gpointer data) {

	//save font to settings
	haPlugin *home_assistant = (haPlugin *)data;
	gchar *font = gtk_font_chooser_get_font(GTK_FONT_CHOOSER(button));
	g_free(home_assistant->font);
	home_assistant->font = g_strdup(font);
	saveSettings(home_assistant->plugin, home_assistant);

	// update font button
	gtk_button_set_label(GTK_BUTTON(button), font);
	gtk_widget_queue_draw(GTK_WIDGET(button));

	// update plugin font
	PangoFontDescription *fontDesc = pango_font_description_from_string(font);
	gtk_widget_override_font(GTK_WIDGET(home_assistant->state_label), fontDesc);
	pango_font_description_free(fontDesc);
}

void configure(XfcePanelPlugin *plugin, haPlugin *home_assistant) {

	//set up dialog box
	GtkWidget *dialog = xfce_titled_dialog_new_with_mixed_buttons(_("Home Assistant Display Settings"), GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(plugin))), GTK_DIALOG_DESTROY_WITH_PARENT, "help-browser-symbolic", _("_Help"), GTK_RESPONSE_HELP, "window-close-symbolic", _("_Close"), GTK_RESPONSE_OK, NULL);
	gtk_window_set_position(GTK_WINDOW(dialog), GTK_WIN_POS_CENTER);
	gtk_window_set_icon_name(GTK_WINDOW(dialog), "xfce4-settings");
	GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
	gtk_container_set_border_width(GTK_CONTAINER(content_area), 10);
	GtkWidget *mainBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
	gtk_container_add(GTK_CONTAINER(content_area), mainBox);

	// IP Address
	GtkWidget *ipAddrBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	GtkWidget *ipAddrLabel = gtk_label_new("IP Address and port");
	GtkWidget *ipAddrEntry = gtk_entry_new();
	gtk_entry_set_text(GTK_ENTRY(ipAddrEntry), home_assistant->ipAddr);
	gtk_box_pack_start(GTK_BOX(ipAddrBox), ipAddrLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(ipAddrBox), ipAddrEntry, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), ipAddrBox, FALSE, FALSE, 0);
	g_object_set_data(G_OBJECT(dialog), "ipAddr", ipAddrEntry);

	// token
	GtkWidget *tokenBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	GtkWidget *tokenLabel = gtk_label_new("Token");
	GtkWidget *tokenEntry = gtk_entry_new();
	gtk_entry_set_text(GTK_ENTRY(tokenEntry), home_assistant->token);
	gtk_box_pack_start(GTK_BOX(tokenBox), tokenLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(tokenBox), tokenEntry, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), tokenBox, FALSE, FALSE, 0);
	g_object_set_data(G_OBJECT(dialog), "token", tokenEntry);

	// enitity
	GtkWidget *entityBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	GtkWidget *entityLabel = gtk_label_new("Entity ID");
	GtkWidget *entityEntry = gtk_entry_new();
	gtk_entry_set_text(GTK_ENTRY(entityEntry), home_assistant->entity);
	gtk_box_pack_start(GTK_BOX(entityBox), entityLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(entityBox), entityEntry, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), entityBox, FALSE, FALSE, 0);
	g_object_set_data(G_OBJECT(dialog), "entity", entityEntry);

	// suffix
	GtkWidget *suffixBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	GtkWidget *suffixLabel = gtk_label_new("Suffix");
	GtkWidget *suffixEntry = gtk_entry_new();
	gtk_entry_set_text(GTK_ENTRY(suffixEntry), home_assistant->suffix);
	gtk_box_pack_start(GTK_BOX(suffixBox), suffixLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(suffixBox), suffixEntry, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), suffixBox, FALSE, FALSE, 0);
	g_object_set_data(G_OBJECT(dialog), "suffix", suffixEntry);

	// font
	GtkWidget *fontBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5); 
	GtkWidget *fontLabel = gtk_label_new("Font:");  
	GtkWidget *fontButton = gtk_font_button_new();
	gtk_font_chooser_set_font(GTK_FONT_CHOOSER(fontButton), home_assistant->font);
	gtk_button_set_label(GTK_BUTTON(fontButton), home_assistant->font);
	gtk_font_button_set_show_size(GTK_FONT_BUTTON(fontButton), TRUE);
	gtk_font_button_set_show_style(GTK_FONT_BUTTON(fontButton), TRUE);
	g_signal_connect(fontButton, "font-set", G_CALLBACK(fontSet), home_assistant);
	gtk_box_pack_start(GTK_BOX(fontBox), fontLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(fontBox), fontButton, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), fontBox, FALSE, FALSE, 0);

	// interval
	GtkWidget *intervalBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	GtkWidget *intervalLabel = gtk_label_new("Interval (seconds)");
	GtkWidget *intervalEntry = gtk_entry_new();
	gtk_entry_set_text(GTK_ENTRY(intervalEntry), home_assistant->interval);
	gtk_box_pack_start(GTK_BOX(intervalBox), intervalLabel, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(intervalBox), intervalEntry, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(mainBox), intervalBox, FALSE, FALSE, 0);
	g_object_set_data(G_OBJECT(dialog), "interval", intervalEntry);

	// display box
	gtk_widget_show_all(dialog);
	g_signal_connect(dialog, "response", G_CALLBACK(configureResponse), home_assistant);
}
