#ifndef home_assistantH
#define home_assistantH

G_BEGIN_DECLS

typedef struct {
	XfcePanelPlugin *plugin;
	GtkWidget *ebox;
	GtkWidget *hvbox;
	GtkWidget *label;
	GtkWidget *button;

	gchar *ipAddr;
	gchar *token;
	gchar *entity;
	gchar *suffix;
	gchar *font;
	gchar *interval;
	GtkWidget *state_label;
} haPlugin;

void saveSettings(XfcePanelPlugin *plugin, haPlugin *home_assistant);

G_END_DECLS

#endif
