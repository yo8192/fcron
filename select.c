/*
 * FCRON - periodic command scheduler 
 *
 *  Copyright 2000-2026 Thibault Godouet <fcron@free.fr>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 * 
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 * 
 *  The GNU General Public License can also be found in the file
 *  `LICENSE' that comes with the fcron source distribution.
 */

/* This file contains helper functions around an instance of select() */

#include "select.h"
#include "unistd.h"
#include "errno.h"
#include "global.h"

void
select_init(struct select_instance *si)
    /* Initialize a select_instance structure to an empty read set.
     * Arguments:
     *   si - non-NULL pointer to the select_instance to initialize.
     * Preconditions: si != NULL.
     * Postconditions / Invariants:
     *   readfds and __readfds_master are cleared, retcode == 0, and __fd_max == -1.
     * Return value: none. */
{
    FD_ZERO(&si->readfds);
    FD_ZERO(&si->__readfds_master);
    si->retcode = 0;
    si->__fd_max = -1;
}

void
select_add_read(select_instance *si, int fd)
    /* Add file descriptor fd to the master read set of si.
     * Arguments:
     *   si - non-NULL initialized select_instance.
     *   fd - file descriptor to monitor (valid range: 0 <= fd < FD_SETSIZE).
     * Preconditions: si != NULL.
     * Postconditions / Invariants:
     *   Out-of-range fds (< 0 or >= FD_SETSIZE) are ignored without modifying si;
     *   for valid fds, FD_ISSET(fd, &si->__readfds_master) is true and
     *   si->__fd_max equals the highest fd currently set in __readfds_master.
     * Return value: none. */
{
    FD_SET(fd, &si->__readfds_master);
    if (fd > si->__fd_max) {
        si->__fd_max = fd;
    }
    debug("select: added fd %d (fd_max=%d)", fd, si->__fd_max);

}

void
select_rm_read(select_instance *si, int fd)
    /* Remove file descriptor fd from the master read set of si.
     * Arguments:
     *   si - non-NULL initialized select_instance.
     *   fd - file descriptor to remove (valid range: 0 <= fd < FD_SETSIZE).
     * Preconditions: si != NULL.
     * Postconditions / Invariants:
     *   Out-of-range fds (< 0 or >= FD_SETSIZE) are ignored without modifying si;
     *   for valid fds, FD_ISSET(fd, &si->__readfds_master) is false and
     *   si->__fd_max is recomputed to the highest remaining fd (or -1 if empty).
     * Return value: none. */
{
    FD_CLR(fd, &si->__readfds_master);
    if (fd >= si->__fd_max) {
        /* fds in the fd_set may not be continuous, so we need
         * to check them all to find the new max */
        int i;
        for (i = fd; i >= 0; i--) {
            if (FD_ISSET(i, &si->__readfds_master))
                si->__fd_max = i;
        }
    }
    debug("select: removed fd %d (fd_max=%d)", fd, si->__fd_max);
}

void
select_call(struct select_instance *si, struct timeval *timeout)
    /* call select for instance 'si' */
{
    /* re-initialize readfds -- select() will change it */
    si->readfds = si->__readfds_master;

    si->retcode = select(si->__fd_max + 1, &si->readfds, NULL, NULL, timeout);
    if (si->retcode < 0 && errno != EINTR) {
        die_e("select returned %d", errno);
    }
}
