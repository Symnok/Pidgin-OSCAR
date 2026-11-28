/*
 * Account Names - a Pidgin 2.x plugin.
 *
 * Pidgin's buddy list shows contacts only by group, so with several accounts
 * you cannot tell which account a contact belongs to. This plugin
 *   - draws the account after every contact's name ("MegafonUL - Mandarin-25751"),
 *   - adds a "By account" sort method (Buddies > Sort Buddies) that keeps the
 *     contacts of each account together inside every group, in the order of
 *     the Accounts window, then alphabetically.
 *
 * Nothing on the servers is changed: groups and contacts stay where they are.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifndef PURPLE_PLUGINS
#define PURPLE_PLUGINS
#endif

#include <string.h>
#include <glib.h>

#include "account.h"
#include "blist.h"
#include "core.h"
#include "debug.h"
#include "plugin.h"
#include "pluginpref.h"
#include "prefs.h"
#include "util.h"
#include "version.h"

#include "gtkblist.h"
#include "gtkplugin.h"

#define PLUGIN_ID      "gtk-symnok-accountnames"
#define PLUGIN_VERSION "1.2"
#define PREF_ROOT      "/plugins/gtk/symnok/accountnames"
#define PREF_LABEL     PREF_ROOT "/show_label"
#define PREF_MULTI     PREF_ROOT "/only_with_several_accounts"
#define PREF_RESTORE   PREF_ROOT "/restore_sort"
#define SORT_ID        "account"
#define PIDGIN_SORT    "/pidgin/blist/sort_type"

static PurplePlugin *this_plugin = NULL;

/*
 * The first members of Pidgin's private per-node struct (gtkblist.c,
 * struct _pidgin_blist_node). Only contact_expanded is read.
 */
typedef struct {
	GtkTreeRowReference *row;
	gboolean contact_expanded;
} AnPidginNode;

/* "KICQ", "Mandarin", "Jimm" for the ICQ presets of this OSCAR plugin. */
static const char *
icq_network_name(PurpleAccount *account)
{
	const char *net = purple_account_get_string(account, "network", "kicq");

	if (purple_strequal(net, "kicq"))
		return "KICQ";
	if (purple_strequal(net, "mandarin"))
		return "Mandarin";
	if (purple_strequal(net, "jimm"))
		return "Jimm";
	return NULL; /* custom server */
}

/* The label of an account: its alias if set, else "<network>-<login>". */
static char *
account_label(PurpleAccount *account)
{
	const char *alias = purple_account_get_alias(account);
	const char *proto = purple_account_get_protocol_id(account);
	const char *net = NULL;
	char *login, *slash, *label;

	if (alias != NULL && *alias != '\0')
		return g_strdup(alias);

	login = g_strdup(purple_account_get_username(account));
	if (purple_strequal(proto, "prpl-jabber") && (slash = strchr(login, '/')) != NULL)
		*slash = '\0'; /* drop the XMPP resource */

	if (purple_strequal(proto, "prpl-icq")) {
		net = icq_network_name(account);
		if (net == NULL) {
			const char *server = purple_account_get_string(account, "server", "");
			net = (server && *server) ? server : "ICQ";
		}
	} else if (purple_strequal(proto, "prpl-aim")) {
		net = "AIM";
	} else {
		net = purple_account_get_protocol_name(account);
	}

	label = g_strdup_printf("%s-%s", net ? net : "?", login);
	g_free(login);
	return label;
}

static int
enabled_account_count(void)
{
	GList *l;
	int n = 0;

	for (l = purple_accounts_get_all(); l != NULL; l = l->next)
		if (purple_account_get_enabled(l->data, purple_core_get_ui()))
			n++;
	return n;
}

/* drawing-buddy: return the escaped name, followed by the account label. */
static char *
drawing_buddy_cb(PurpleBuddy *buddy, gpointer data)
{
	PurpleContact *contact;
	AnPidginNode *gtkcontact = NULL;
	const char *name;
	char *label, *esc_name, *esc_label, *text;

	static int logged = 0;

	if (!purple_prefs_get_bool(PREF_LABEL)) {
		if (logged++ < 3)
			purple_debug_info("accountnames", "label off (%s is FALSE)\n", PREF_LABEL);
		return NULL;
	}
	if (purple_prefs_get_bool(PREF_MULTI) && enabled_account_count() < 2) {
		if (logged++ < 3)
			purple_debug_info("accountnames", "label off: fewer than 2 accounts enabled\n");
		return NULL;
	}

	/* Same name choice as gtkblist.c: the contact alias when collapsed. */
	contact = purple_buddy_get_contact(buddy);
	if (contact != NULL)
		gtkcontact = purple_blist_node_get_ui_data((PurpleBlistNode *)contact);
	if (gtkcontact != NULL && !gtkcontact->contact_expanded && contact->alias != NULL)
		name = contact->alias;
	else
		name = purple_buddy_get_alias(buddy);
	if (name == NULL)
		name = purple_buddy_get_name(buddy);

	label = account_label(purple_buddy_get_account(buddy));
	esc_name = g_markup_escape_text(name, -1);
	esc_label = g_markup_escape_text(label, -1);
	/*
	 * U+00B7 middle dot between name and account, in grey. No size change:
	 * Pidgin puts this inside <span font_desc=''>, which leaves the text
	 * without an explicit size, and a relative size (<small>, size='smaller')
	 * then scales the font to 0. Cairo fails with "invalid matrix" and the
	 * rest of the row, the status line included, is not drawn at all.
	 */
	text = g_strdup_printf("%s  <span color=\"#808080\">\xc2\xb7 %s</span>",
			esc_name, esc_label);
	g_free(label);
	g_free(esc_name);
	g_free(esc_label);
	return text;
}

/* Position of an account in the Accounts window; unknown accounts last. */
static int
account_order(PurpleAccount *account)
{
	GList *l;
	int i = 0;

	for (l = purple_accounts_get_all(); l != NULL; l = l->next, i++)
		if (l->data == account)
			return i;
	return G_MAXINT;
}

static PurpleAccount *
node_account(PurpleBlistNode *node)
{
	if (PURPLE_BLIST_NODE_IS_CONTACT(node)) {
		PurpleBuddy *b = purple_contact_get_priority_buddy((PurpleContact *)node);
		return b ? purple_buddy_get_account(b) : NULL;
	}
	if (PURPLE_BLIST_NODE_IS_CHAT(node))
		return purple_chat_get_account((PurpleChat *)node);
	return NULL;
}

static const char *
node_name(PurpleBlistNode *node)
{
	if (PURPLE_BLIST_NODE_IS_CONTACT(node))
		return purple_contact_get_alias((PurpleContact *)node);
	if (PURPLE_BLIST_NODE_IS_CHAT(node))
		return purple_chat_get_name((PurpleChat *)node);
	return NULL;
}

/* <0 when a sorts before b: account order, then name, then address. */
static int
compare_nodes(PurpleBlistNode *a, PurpleBlistNode *b)
{
	int oa = account_order(node_account(a)), ob = account_order(node_account(b));
	int cmp;

	if (oa != ob)
		return oa < ob ? -1 : 1;
	cmp = purple_utf8_strcasecmp(node_name(a), node_name(b));
	if (cmp != 0)
		return cmp;
	return (a < b) ? -1 : (a > b ? 1 : 0);
}

/* Same placement logic as Pidgin's sort_method_alphabetical, other key. */
static void
sort_by_account(PurpleBlistNode *node, PurpleBuddyList *blist, GtkTreeIter groupiter,
		GtkTreeIter *cur, GtkTreeIter *iter)
{
	PidginBuddyList *gtkblist = pidgin_blist_get_default_gtk_blist();
	GtkTreeModel *model = GTK_TREE_MODEL(gtkblist->treemodel);
	GtkTreeIter more_z;

	if (!PURPLE_BLIST_NODE_IS_CONTACT(node) && !PURPLE_BLIST_NODE_IS_CHAT(node)) {
		/* Groups keep Pidgin's own order: append after the last sibling. */
		if (cur != NULL)
			*iter = *cur;
		else
			gtk_tree_store_append(gtkblist->treemodel, iter, NULL);
		return;
	}

	if (!gtk_tree_model_iter_children(model, &more_z, &groupiter)) {
		gtk_tree_store_insert(gtkblist->treemodel, iter, &groupiter, 0);
		return;
	}

	do {
		PurpleBlistNode *n = NULL;

		gtk_tree_model_get(model, &more_z, NODE_COLUMN, &n, -1);
		if (n == NULL || n == node || node_name(n) == NULL)
			continue;
		if (compare_nodes(node, n) < 0) {
			if (cur != NULL) {
				gtk_tree_store_move_before(gtkblist->treemodel, cur, &more_z);
				*iter = *cur;
			} else {
				gtk_tree_store_insert_before(gtkblist->treemodel, iter, &groupiter, &more_z);
			}
			return;
		}
	} while (gtk_tree_model_iter_next(model, &more_z));

	if (cur != NULL) {
		gtk_tree_store_move_before(gtkblist->treemodel, cur, NULL);
		*iter = *cur;
	} else {
		gtk_tree_store_append(gtkblist->treemodel, iter, &groupiter);
	}
}

static void
refresh_blist(void)
{
	if (purple_get_blist() != NULL && pidgin_blist_get_default_gtk_blist() != NULL)
		pidgin_blist_refresh(purple_get_blist());
}

static void
pref_changed_cb(const char *name, PurplePrefType type, gconstpointer val, gpointer data)
{
	refresh_blist();
}

/* Account renamed/aliased, enabled or disabled: labels and order may change. */
static void
account_changed_cb(PurpleAccount *account, gpointer data)
{
	refresh_blist();
}

static gboolean
plugin_load(PurplePlugin *plugin)
{
	void *accounts = purple_accounts_get_handle();

	this_plugin = plugin;

	pidgin_blist_sort_method_reg(SORT_ID, "By account", sort_by_account);
	/* Pidgin was sorting by account when the plugin was last unloaded. */
	if (purple_prefs_get_bool(PREF_RESTORE)) {
		purple_prefs_set_bool(PREF_RESTORE, FALSE);
		purple_prefs_set_string(PIDGIN_SORT, SORT_ID);
	}

	purple_signal_connect(pidgin_blist_get_handle(), "drawing-buddy", plugin,
			PURPLE_CALLBACK(drawing_buddy_cb), NULL);
	purple_signal_connect(accounts, "account-alias-changed", plugin,
			PURPLE_CALLBACK(account_changed_cb), NULL);
	purple_signal_connect(accounts, "account-enabled", plugin,
			PURPLE_CALLBACK(account_changed_cb), NULL);
	purple_signal_connect(accounts, "account-disabled", plugin,
			PURPLE_CALLBACK(account_changed_cb), NULL);
	purple_prefs_connect_callback(plugin, PREF_LABEL, pref_changed_cb, NULL);
	purple_prefs_connect_callback(plugin, PREF_MULTI, pref_changed_cb, NULL);

	purple_debug_info("accountnames", "loaded %s: show_label=%d only_with_several=%d sort=%s accounts enabled=%d\n",
			PLUGIN_VERSION, purple_prefs_get_bool(PREF_LABEL), purple_prefs_get_bool(PREF_MULTI),
			purple_prefs_get_string(PIDGIN_SORT), enabled_account_count());
	refresh_blist();
	return TRUE;
}

static gboolean
plugin_unload(PurplePlugin *plugin)
{
	/*
	 * Pidgin frees a sort method on unregister even while it is in use, so
	 * switch away first, and remember to switch back on the next load.
	 */
	if (purple_strequal(purple_prefs_get_string(PIDGIN_SORT), SORT_ID)) {
		purple_prefs_set_bool(PREF_RESTORE, TRUE);
		purple_prefs_set_string(PIDGIN_SORT, "alphabetical");
	}
	pidgin_blist_sort_method_unreg(SORT_ID);

	purple_signals_disconnect_by_handle(plugin);
	purple_prefs_disconnect_by_handle(plugin);

	this_plugin = NULL;
	refresh_blist();
	return TRUE;
}

static PurplePluginPrefFrame *
get_plugin_pref_frame(PurplePlugin *plugin)
{
	PurplePluginPrefFrame *frame = purple_plugin_pref_frame_new();
	PurplePluginPref *pref;

	pref = purple_plugin_pref_new_with_name_and_label(PREF_LABEL,
			"Show the account after each contact's name");
	purple_plugin_pref_frame_add(frame, pref);

	pref = purple_plugin_pref_new_with_name_and_label(PREF_MULTI,
			"Only when more than one account is enabled");
	purple_plugin_pref_frame_add(frame, pref);

	pref = purple_plugin_pref_new_with_label(
			"To keep each account's contacts together, choose\n"
			"Buddies > Sort Buddies > By account.\n"
			"The label is the account alias (Accounts > Modify > Local alias)\n"
			"or <network>-<login>.");
	purple_plugin_pref_frame_add(frame, pref);

	return frame;
}

static PurplePluginUiInfo prefs_info = {
	get_plugin_pref_frame,
	0,
	NULL,
	NULL, NULL, NULL, NULL
};

static PurplePluginInfo info = {
	PURPLE_PLUGIN_MAGIC,
	PURPLE_MAJOR_VERSION,
	PURPLE_MINOR_VERSION,
	PURPLE_PLUGIN_STANDARD,
	PIDGIN_PLUGIN_TYPE,
	0,
	NULL,
	PURPLE_PRIORITY_DEFAULT,

	PLUGIN_ID,
	"Account Names",
	PLUGIN_VERSION,
	"Shows which account each contact belongs to",
	"Draws the account (its alias, or network and login) after every contact's "
	"name in the buddy list, and adds the \"By account\" sort method, which "
	"keeps each account's contacts together inside every group.",
	"Pidgin-OSCAR",
	"https://github.com/Symnok/Pidgin-OSCAR",

	plugin_load,
	plugin_unload,
	NULL,

	NULL,
	NULL,
	&prefs_info,
	NULL,

	NULL, NULL, NULL, NULL
};

static void
init_plugin(PurplePlugin *plugin)
{
	purple_prefs_add_none("/plugins/gtk");
	purple_prefs_add_none("/plugins/gtk/symnok");
	purple_prefs_add_none(PREF_ROOT);
	purple_prefs_add_bool(PREF_LABEL, TRUE);
	purple_prefs_add_bool(PREF_MULTI, FALSE);
	purple_prefs_add_bool(PREF_RESTORE, FALSE);
}

PURPLE_INIT_PLUGIN(accountnames, init_plugin, info)
