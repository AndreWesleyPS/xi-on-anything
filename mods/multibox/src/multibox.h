/*
 * Multi-box: the characters in the player's other games. multibox.c has
 * the commands and settings, follow.c walks behind one of them, and view.c
 * draws them all. What they know of each other comes from peers.h.
 */
#ifndef MULTIBOX_H
#define MULTIBOX_H

#include "xi_mod.h"

/* follow.c */
#define FOLLOW_NAME 17
void follow_start(const char *name);
void follow_stop(void);
/* Who this character follows, or "". */
const char *follow_who(void);
void follow_distance(float yalms);
/* The character of that game crossed a zone line. */
void follow_crossed(uint64_t from);
void follow_init(void);

/* multibox.c: whether the character of that game follows this one */
int multibox_follows_me(uint64_t from);
/* Tells the other games that this character crossed a zone line. */
void multibox_crossed(void);

/* view.c */
void view_show(float on);
void view_reset(void);
void view_init(void);

#endif
