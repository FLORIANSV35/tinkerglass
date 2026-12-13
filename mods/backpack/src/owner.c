// SPDX-License-Identifier: AGPL-3.0-or-later
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include "owner.h"
#include "tg_backpack_contract.h"
#include "tg_contract.h"
#include "tg_status.h"

static int g_lock = -1;

int owner_take(const char *run) {
    char p[256];
    snprintf(p, sizeof p, "%s/" TG_BACKPACK_RADIO_LOCK_FILE, run);
    if (g_lock < 0) g_lock = open(p, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (g_lock >= 0 && flock(g_lock, LOCK_EX | LOCK_NB) == 0) return 0;
    owner_give();
    return -1;
}

void owner_give(void) {
    if (g_lock >= 0) close(g_lock);
    g_lock = -1;
}

/* Its state file names its holder's pid and start time, as tg_status does */
int owner_network(const char *run) {
    char p[256], text[1024];
    snprintf(p, sizeof p, "%s/../" TG_NETWORK_MOD "/" TG_BACKPACK_RADIO_NETWORK_STATE_FILE, run);
    const int fd = open(p, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    const ssize_t n = read(fd, text, sizeof text - 1);
    close(fd);
    text[n > 0 ? n : 0] = 0;
    tg_status s;
    tg_status_parse(text, &s);
    return s.pid > 1 && tg_status_writer_alive(&s);
}
