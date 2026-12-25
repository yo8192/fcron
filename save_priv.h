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


/* Private declarations for save.c */

#ifndef __SAVE_PRIV_H__
#define __SAVE_PRIV_H__

extern int write_buf_to_disk(int fd, char *write_buf, int *buf_used);
extern int save_type(int fd, short int type, char *write_buf, int *buf_used);
extern int save_str(int fd, short int type, char *str, char *write_buf,
                    int *buf_used);
extern int save_strn(int fd, short int type, char *str, short int size,
                     char *write_buf, int *buf_used);
extern int save_lint(int fd, short int type, long int value, char *write_buf,
                     int *buf_used);

#endif                          /* __SAVE_PRIV_H__ */
