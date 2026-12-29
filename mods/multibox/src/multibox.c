/*
 * Multi-box commands, in any of the player's games:
 *
 *	multibox follow [name]	follow that character, or the only other one
 *	multibox followme	the others follow this one
 *	multibox stop [all]	stop following, here or in every game
 *	multibox distance <yalms>
 *	multibox panel		show or hide the other characters
 *	multibox reset		put the panel back in its place
 *
 * "mb" is short for "multibox". The other games get these on a channel of
 * their own: a letter, then a name where one is needed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "multibox.h"

#define CHANNEL "multibox"
#define CHAT_MODE 207
#define DISTANCE_MIN 0.5f
#define DISTANCE_MAX 20.0f
#define TELL_NS 2000000000ull

enum order {
	ORDER_FOLLOW = 'f', /* follow that character */
	ORDER_STOP = 's',
	ORDER_FOLLOWING = 'w', /* the sender follows that character, or none */
	ORDER_CROSSED = 'z', /* the sender crossed a zone line */
};

struct follower {
	uint64_t from;
	char who[FOLLOW_NAME];
};

static struct {
	struct follower follower[PEERS_MAX];
	char told[FOLLOW_NAME];
	uint64_t told_ns;
	int panel;
} g_mb;

static void say(const char *text)
{
	xi_chat_write(CHAT_MODE, text);
}

static void order(enum order o, const char *name)
{
	char msg[1 + FOLLOW_NAME];
	int n = snprintf(msg, sizeof(msg), "%c%s", o, name);

	ipc_send(CHANNEL, msg, (size_t)n);
}

static void follow(const char *name)
{
	const struct peer *p = peers_find(name);
	char line[96];

	if (!p) {
		snprintf(line, sizeof(line),
			 "Multi-box: %.16s is not in another of your games.",
			 name);
		say(line);
		return;
	}
	follow_start(p->name);
	snprintf(line, sizeof(line), "Multi-box: following %s.", p->name);
	say(line);
}

static void stop(void)
{
	if (!*follow_who())
		return;
	follow_stop();
	say("Multi-box: stopped following.");
}

static void note_follower(uint64_t from, const char *who)
{
	struct follower *f = NULL;

	for (int i = 0; i < PEERS_MAX; ++i) {
		struct follower *g = &g_mb.follower[i];

		if (g->from == from) {
			f = g;
			break;
		}
		if (!f && !peers_from(g->from))
			f = g;
	}
	if (!f)
		return;
	f->from = from;
	snprintf(f->who, sizeof(f->who), "%s", who);
}

int multibox_follows_me(uint64_t from)
{
	const char *me = peers_self()->name;

	for (int i = 0; i < PEERS_MAX; ++i)
		if (g_mb.follower[i].from == from)
			return *me && !strcmp(g_mb.follower[i].who, me);
	return 0;
}

static void on_order(uint64_t from, const void *data, size_t size)
{
	char msg[1 + FOLLOW_NAME] = "";

	memcpy(msg, data, size < sizeof(msg) - 1 ? size : sizeof(msg) - 1);
	switch (msg[0]) {
	case ORDER_FOLLOW:
		follow(msg + 1);
		break;
	case ORDER_STOP:
		stop();
		break;
	case ORDER_FOLLOWING:
		note_follower(from, msg + 1);
		break;
	case ORDER_CROSSED:
		follow_crossed(from);
		break;
	default:
		break;
	}
}

void multibox_crossed(void)
{
	order(ORDER_CROSSED, "");
}

/* Again now and then, for a game that started later. */
static void tell(void)
{
	uint64_t now = life_now_ns();

	if (!ipc_peers() ||
	    (!strcmp(g_mb.told, follow_who()) && now - g_mb.told_ns < TELL_NS))
		return;
	snprintf(g_mb.told, sizeof(g_mb.told), "%s", follow_who());
	g_mb.told_ns = now;
	order(ORDER_FOLLOWING, g_mb.told);
}

static void set_distance(float v)
{
	follow_distance(v < DISTANCE_MIN ? DISTANCE_MIN :
			v > DISTANCE_MAX ? DISTANCE_MAX :
					   v);
}

static void follow_command(const char *name)
{
	const struct peer *only = NULL;
	int n = 0;

	for (int i = 0; i < peers_count(); ++i) {
		if (peers_at(i)->name[0]) {
			only = peers_at(i);
			n++;
		}
	}
	if (*name)
		follow(name);
	else if (n == 1)
		follow(only->name);
	else
		say(n ? "Multi-box: follow whom? Give a name." :
			"Multi-box: no other character is in the game.");
}

static void follow_me_command(void)
{
	const char *me = peers_self()->name;

	if (!*me || !ipc_peers()) {
		say("Multi-box: no other character is in the game.");
		return;
	}
	stop();
	order(ORDER_FOLLOW, me);
	say("Multi-box: the others follow you.");
}

static void distance_command(const char *arg)
{
	float v = (float)atof(arg);
	char line[64];

	if (!(v >= DISTANCE_MIN && v <= DISTANCE_MAX)) {
		say("Multi-box: the distance is 0.5 to 20 yalms.");
		return;
	}
	config_set_float("multibox", "distance", v);
	set_distance(v);
	snprintf(line, sizeof(line), "Multi-box: following at %.1f yalms.", v);
	say(line);
}

static void help(void)
{
	say("/multibox follow [name], followme, stop [all]");
	say("/multibox distance <yalms>, panel, reset");
}

static void set_panel(float v)
{
	g_mb.panel = v != 0;
	view_show(v);
}

static int command(const char *line, int console)
{
	char w[3][256] = { "", "", "" };

	(void)console;
	xi_cmd_words(line, w, 3);
	if (!strcmp(w[1], "follow")) {
		follow_command(w[2]);
	} else if (!strcmp(w[1], "followme")) {
		follow_me_command();
	} else if (!strcmp(w[1], "stop")) {
		if (!strcmp(w[2], "all"))
			order(ORDER_STOP, "");
		stop();
	} else if (!strcmp(w[1], "distance")) {
		distance_command(w[2]);
	} else if (!strcmp(w[1], "panel")) {
		set_panel(!g_mb.panel);
		config_set_int("multibox", "panel", g_mb.panel);
	} else if (!strcmp(w[1], "reset")) {
		view_reset();
	} else {
		help();
	}
	return 1;
}

static const struct config_row ROWS[] = {
	{ "HUD",
	  "Multi-box",
	  "Other Characters",
	  "multibox",
	  "panel",
	  2,
	  { "Off", "On" },
	  { 0, 1 },
	  1,
	  "Your characters in other games. Shift+drag moves the list.",
	  set_panel },
	{ "HUD",
	  "Multi-box",
	  "Follow Distance",
	  "multibox",
	  "distance",
	  5,
	  { "1", "2", "3", "5", "10" },
	  { 1, 2, 3, 5, 10 },
	  2,
	  "How close /multibox follow walks, in yalms.",
	  set_distance },
};

int mod_multibox(void)
{
	for (size_t i = 0; i < sizeof(ROWS) / sizeof(*ROWS); ++i) {
		const struct config_row *r = &ROWS[i];

		r->changed(config_get_float(r->section, r->key, r->dflt));
		config_row_add(r);
	}
	ipc_on(CHANNEL, on_order);
	follow_init();
	view_init();
	life_add(LIFE_FRAME, LIFE_ORDER_NORMAL, "multibox", tell);
	xi_cmd_add("mb", command);
	return xi_cmd_add("multibox", command);
}
