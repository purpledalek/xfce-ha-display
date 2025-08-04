#include <string.h>
#include <gtk/gtk.h>
#include <libxfce4util/libxfce4util.h>
#include <libxfce4panel/libxfce4panel.h>
#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <stdlib.h>
#include <limits.h>
#include <glib/gmain.h>
#include "xfce-ha-display.h"
#include "dialogs.h"

// create & register plugin
static void construct(XfcePanelPlugin *plugin);
XFCE_PANEL_PLUGIN_REGISTER(construct);

// structs
typedef struct {
	gchar *ipAddr;
	gchar *token;
	gchar *entity;
	gchar *attr;
	gchar *font;
	gchar *interval;
} home_assistant;

struct MemoryStruct {
    char *memory;
    size_t size;
};


static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *)userp;

    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if(ptr == NULL) return 0;  // out of memory

    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

int check_for_overflow(int a) {
	if (a > INT_MAX || (a * 1000) > INT_MAX) {
		return -1;
	}
}

// write settings to disk
void saveSettings(XfcePanelPlugin *plugin, haPlugin *home_assistant) {
    // get settings file
    gchar *file = xfce_panel_plugin_save_location(plugin, TRUE);
    if (G_UNLIKELY(file == NULL)) { return; }
    XfceRc *rc = xfce_rc_simple_open(file, FALSE);
    g_free(file);
    // write settings to file
    if (G_LIKELY(rc != NULL)) {
        if (home_assistant->ipAddr) {
            xfce_rc_write_entry(rc, "ipAddr", home_assistant->ipAddr);
        }
        if (home_assistant->token) {
            xfce_rc_write_entry(rc, "token", home_assistant->token);
        }
        if (home_assistant->entity) {
            xfce_rc_write_entry(rc, "entity", home_assistant->entity);
        }
        if (home_assistant->suffix) {
            xfce_rc_write_entry(rc, "suffix", home_assistant->suffix);
        }
        if (home_assistant->font) {
            xfce_rc_write_entry(rc, "font", home_assistant->font);
        }
        if (home_assistant->interval) {
            xfce_rc_write_entry(rc, "interval", home_assistant->interval);
        }
        xfce_rc_close(rc);
    }
}

// read settings from disk
static void readSettings(haPlugin *home_assistant) {
	// get settings file
	gchar *file = xfce_panel_plugin_save_location(home_assistant->plugin, TRUE);
	if (G_UNLIKELY(file == NULL)) { return;	}
	XfceRc *rc = xfce_rc_simple_open(file, TRUE);
	g_free(file);

	// read settings from file
	if (G_LIKELY(rc != NULL)) {
		const gchar *ipAddrValue = xfce_rc_read_entry(rc, "ipAddr", NULL);
		home_assistant->ipAddr = g_strdup(ipAddrValue);

		const gchar *tokenValue = xfce_rc_read_entry(rc, "token", NULL);
		home_assistant->token = g_strdup(tokenValue);
	
		const gchar *entityValue = xfce_rc_read_entry(rc, "entity", NULL);
		home_assistant->entity = g_strdup(entityValue);

		const gchar *suffixValue = xfce_rc_read_entry(rc, "suffix", NULL);
		home_assistant->suffix = g_strdup(suffixValue);

		const gchar *fontValue = xfce_rc_read_entry(rc, "font", NULL);
		home_assistant->font = g_strdup(fontValue);

		const gchar *intervalValue = xfce_rc_read_entry(rc, "interval", NULL);
		home_assistant->interval = g_strdup(intervalValue);

		// close the rc file
		xfce_rc_close(rc);
		return;
	}

	// damage control
	home_assistant->ipAddr = g_strdup("http://127.0.0.1:8123");
	home_assistant->token = g_strdup("12345");
	home_assistant->entity = g_strdup("thermostat.sensor");
	home_assistant->suffix = g_strdup("C");
	home_assistant->font = g_strdup("monospace 12");
	home_assistant->interval = g_strdup("60");
}

// perform curl and return value
char* getValue(haPlugin *home_assistant) {
        // curl setup
        CURL *http_handle;
        CURLM *multi_handle;
        curl_global_init(CURL_GLOBAL_DEFAULT);
        struct curl_slist* headers = NULL;
        char *auth = NULL;
        auth = g_strdup_printf("Authorization: Bearer %s", home_assistant->token);
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, auth);
        multi_handle = curl_multi_init();
        http_handle = curl_easy_init();
        char *url = g_strdup_printf("%s/api/states/%s", home_assistant->ipAddr, home_assistant->entity);
        struct MemoryStruct chunk;
        chunk.memory = malloc(1);
        chunk.size = 0;
        curl_easy_setopt(http_handle, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(http_handle, CURLOPT_WRITEDATA, (void *)&chunk);
        curl_easy_setopt(http_handle, CURLOPT_URL, url);
        curl_easy_setopt(http_handle, CURLOPT_HTTPHEADER, headers);
        curl_multi_add_handle(multi_handle, http_handle);
        int still_running = 1;
        do {
            CURLMcode mc = curl_multi_perform(multi_handle, &still_running);
            if(!mc)
                mc = curl_multi_poll(multi_handle, NULL, 0, 1000, NULL);
            if (mc) {
                fprintf(stderr, "curl_multi_poll() failed, code %d.\n", (int)mc);
                break;
            }
        } while(still_running);
	// parse output
        cJSON *root;
        root = cJSON_Parse(chunk.memory);
	// if output is unreadable we close out safely
        if (!root) {
   	     g_free(auth);
   	     g_free(url);
   	     return g_strdup("Config invalid, please check properties");
        }
        cJSON *state_item;
	// get the value of the state from home assistant
        state_item = cJSON_GetObjectItemCaseSensitive(root, "state");
        char *state_string = NULL;
	// wtf is this fix??
	if (state_item) {
		state_string = g_strdup(state_item->valuestring);
	} else {
		state_string = g_strdup("request error");
	}
   
        // cleaning up
        cJSON_Delete(root);
        curl_multi_remove_handle(multi_handle, http_handle);
        curl_easy_cleanup(http_handle);
        curl_multi_cleanup(multi_handle);
        curl_slist_free_all(headers);
        curl_global_cleanup();
        return state_string;
}

// get new number every {interval} seconds
static gboolean update_state_label(gpointer user_data) {
    haPlugin *home_assistant = (haPlugin *)user_data;
    gchar *new_value = getValue(home_assistant);
    if (new_value != NULL) {
	    if (home_assistant->suffix == NULL) {
		home_assistant->suffix = "";
            }
	// markup font shit
	char *markup_string = g_strdup_printf("<span font_desc='%s'>%s%s</span>", home_assistant->font, new_value, home_assistant->suffix);
   	gtk_label_set_markup(GTK_LABEL(home_assistant->state_label), markup_string);
        g_free(new_value);
        g_free(markup_string);
    }
    return G_SOURCE_CONTINUE;
}

static haPlugin *new (XfcePanelPlugin *plugin) {
  // setting up plugin
  haPlugin   *home_assistant;
  GtkOrientation  orientation;
  GtkWidget      *label;
  home_assistant = g_slice_new(haPlugin);
  home_assistant->plugin = plugin;
  readSettings(home_assistant);
  orientation = xfce_panel_plugin_get_orientation(plugin);
  home_assistant->ebox = gtk_event_box_new();
  gtk_widget_show(home_assistant->ebox);
  home_assistant->hvbox = gtk_box_new(orientation, 2);
  gtk_widget_show(home_assistant->hvbox);
  gtk_container_add(GTK_CONTAINER (home_assistant->ebox), home_assistant->hvbox);
  // call getValue function here
  char *initial_value = getValue(home_assistant);

  // creating label for output
  label = gtk_label_new (_(initial_value));
  home_assistant->state_label = label;
  gtk_widget_show (label);
  gtk_box_pack_start (GTK_BOX (home_assistant->hvbox), label, FALSE, FALSE, 0);
  if (home_assistant->suffix == NULL) {
    home_assistant->suffix = "";
  }
  char *markup_string = g_strdup_printf("<span font_desc='%s'>%s%s</span>", home_assistant->font, initial_value, home_assistant->suffix);
  gtk_label_set_markup(GTK_LABEL(home_assistant->state_label), markup_string);
  // check for overflow
  int intervalInt = 60;
  if (home_assistant->interval != NULL && *home_assistant->interval != '\0') {
	  intervalInt = atoi(home_assistant->interval);
  }
  int seconds_to_ms;
  // only start the loop if interval isn't causing an overflow
  if (check_for_overflow(intervalInt) != -1 && intervalInt > 5) {
	  seconds_to_ms = intervalInt * 1000; 
  }
  g_timeout_add(seconds_to_ms, update_state_label, home_assistant);

  return home_assistant;
}

// free memory
static void freePlugin(XfcePanelPlugin *plugin, haPlugin *home_assistant) {
	GtkWidget *dialog = g_object_get_data(G_OBJECT(plugin), "dialog");
	if (G_UNLIKELY(dialog != NULL)) {
		gtk_widget_destroy(dialog);
	}
	gtk_widget_destroy(home_assistant->hvbox);
	if (G_LIKELY(home_assistant->ipAddr != NULL)) {
		g_free(home_assistant->ipAddr);
	}
	if (G_LIKELY(home_assistant->token != NULL)) {
		g_free(home_assistant->token);
	}
	if (G_LIKELY(home_assistant->entity != NULL)) {
		g_free(home_assistant->entity);
	}
	if (G_LIKELY(home_assistant->suffix != NULL)) {
		g_free(home_assistant->suffix);
	}
	if (G_LIKELY(home_assistant->font != NULL)) {
		g_free(home_assistant->font);
	}
	if (G_LIKELY(home_assistant->interval != NULL)) {
		g_free(home_assistant->interval);
	}

	g_slice_free(haPlugin, home_assistant);
}

// full send it!
static void construct(XfcePanelPlugin *plugin) {
	haPlugin *home_assistant = new(plugin);
	gtk_container_add(GTK_CONTAINER(plugin), home_assistant->ebox);
	xfce_panel_plugin_add_action_widget(plugin, home_assistant->ebox);
	g_signal_connect(G_OBJECT(plugin), "free-data", G_CALLBACK(freePlugin), home_assistant);
	g_signal_connect(G_OBJECT(plugin), "save", G_CALLBACK(saveSettings), home_assistant);
	xfce_panel_plugin_menu_show_configure(plugin);
	g_signal_connect(G_OBJECT(plugin), "configure-plugin", G_CALLBACK(configure), home_assistant);
}
