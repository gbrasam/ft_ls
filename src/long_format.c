/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   long_format.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 12:41:10 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:15:25 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Updates the maximum widths of the variable-length -l columns
 * (links, size or major/minor, owner and group) with one entry
 * whose metadata (st) is valid.
 *
 * A width is the number of printed characters, not the value:
 *   st_nlink = 125  -> 3 characters
 *   st_size  = -125 -> 4 characters (including the '-' sign)
 *
 * - Negative st_size: (size_t)(-(st_size + 1)) + 1 avoids an overflow
 *   when negating the minimum value of off_t.
 * - Owner and group: width of the name from getpwuid()/getgrgid(),
 *   or of the numeric UID/GID when the name cannot be resolved.
 *   It must match what is printed later.
 */
void	update_print_widths(t_ctx *ctx, const struct stat *st, t_print_widths *widths)
{
	size_t		digits;
	const char	*user_info;
	const char	*group_info;

	/* st->st_nlink */
	digits = count_digits(st->st_nlink);
	update_max_width(digits, &widths->nlink);


	/* st_size, or major/minor of st_rdev for character and block devices */
	if (S_ISCHR(st->st_mode) || S_ISBLK(st->st_mode))
	{
		digits = count_digits((size_t)major(st->st_rdev));
		update_max_width(digits, &widths->major);
		digits = count_digits((size_t)minor(st->st_rdev));
		update_max_width(digits, &widths->minor);
	}
	else
	{
		if (st->st_size < 0)
		{
			digits = count_digits((size_t)(-(st->st_size + 1)) + 1);
			digits++;
		}
		else
			digits = count_digits((size_t)st->st_size);
		update_max_width(digits, &widths->size);
	}
	
	/* st->st_uid */
	user_info = get_user_name(ctx, st->st_uid);
	if (!user_info)
		digits = count_digits((size_t)st->st_uid);
	else
		digits = strlen(user_info);
	update_max_width(digits, &widths->owner);

	/* st->st_gid */
	group_info = get_group_name(ctx, st->st_gid);
	if (!group_info)
		digits = count_digits((size_t)st->st_gid);
	else
		digits = strlen(group_info);
	update_max_width(digits, &widths->group);
}

/*
 * Adjusts the final widths of the column shared by st_size and
 * "major, minor" (character and block devices).
 * Must run once, after every update_print_widths() call and before
 * printing.
 *
 * - widths->size becomes the total width of the shared column.
 * - widths->major becomes the room reserved for major, including its
 *   left padding; widths->minor is unchanged.
 * - The 2 stands for ", ". Applied only if there are devices.
 *
 * Example: size = 8, major = 2, minor = 3
 *   column_width = max(8, 2 + 2 + 3) = 8 -> major = 8 - 2 - 3 = 3
 *   Size:   "12345678"
 *   Device: " 11, 235"
 */
void	prepare_size_widths(t_print_widths *widths)
{
	size_t	column_width;

	column_width = widths->size;
	if (widths->major > 0 || widths->minor > 0)
	{
		if (widths->major + 2 + widths->minor > column_width)
			column_width = widths->major + 2 + widths->minor;
		widths->major = column_width - 2 - widths->minor;
	}
	widths->size = column_width;
}

/*
 * Prints one entry in long format (-l) using its valid lstat()
 * metadata (st):
 *
 *   -rw-r--r-- 1 root root 125 Nov  2 17:30 file.txt
 *
 * Type and permissions, hard links, owner, group, size (or
 * "major, minor" for devices), mtime and name; symbolic links
 * also show "-> target".
 *
 * Columns are aligned with the widths in t_print_widths:
 *   links, size   -> right-aligned (%*ju, %*jd)
 *   owner, group  -> left-aligned (%-*s)
 *   date, name    -> no padding
 */
void	print_long_format(t_ctx *ctx, const char *entry_name, const char *path, const struct stat *st, const t_print_widths *widths)
{
	char	permissions[11];
	char	date[DATE_BUFFER_SIZE];
	char	*target;
	

	/*
	 * Read the link target before printing, to avoid incomplete lines.
	 * If readlink() fails, the entry is still printed without its
	 * target; printing stops only on a fatal error.
	 */
	target = NULL;
	if (S_ISLNK(st->st_mode))
	{
		target = read_link_target(ctx, path, st);
		if (!target && ctx->fatal != FATAL_NONE)
			return ;
	}
	
	/* 0.- print type and permissions */
	format_file_mode(st->st_mode, permissions);
	printf("%s ", permissions);

	/* 1.- print number of hard links */
	printf("%*ju ", (int)widths->nlink, (uintmax_t)st->st_nlink);

	/* 2.- print owner */
	print_file_owner(ctx, st->st_uid, widths->owner);

	/* 3.- print group */
	print_file_group(ctx, st->st_gid, widths->group);

	/* 4.- print file size or device identifier */
	if (S_ISCHR(st->st_mode) || S_ISBLK(st->st_mode))
		printf("%*ju, %*ju ",
			(int)widths->major, (uintmax_t)major(st->st_rdev),
			(int)widths->minor, (uintmax_t)minor(st->st_rdev));
	else
		printf("%*jd ", (int)widths->size, (intmax_t)st->st_size);

	/* 5.- print modification date */
	format_file_time(st, &ctx->now, date);
	printf("%s ", date);
	
	/* 6.- print name */
	printf("%s", entry_name);

	/* 7.- print symbolic link target */
	if (target)
	{
		printf(" -> %s", target);
		free(target);
	}
	printf("\n");
}

/*
 * Returns the -l type character of a d_type value (used when
 * lstat() failed). DT_UNKNOWN or any unrecognized value gives '?'.
 */
static char	get_dirent_type_char(unsigned char d_type)
{
	if (d_type == DT_REG)
		return ('-');
	if (d_type == DT_DIR)
		return ('d');
	if (d_type == DT_LNK)
		return ('l');
	if (d_type == DT_CHR)
		return ('c');
	if (d_type == DT_BLK)
		return ('b');
	if (d_type == DT_FIFO)
		return ('p');
	if (d_type == DT_SOCK)
		return ('s');
	return ('?');
}

/*
 * Prints one entry in long format (-l) when lstat() gave no valid
 * metadata (stat_ok == 0):
 *
 *   l????????? ? ? ? ?            ? link
 *
 * - The type comes from d_type ('?' if unknown); every other field
 *   is printed as '?'. st is never read.
 * - No "-> target" is printed.
 * - Each '?' is aligned with the widths of the entries that do have
 *   valid metadata; with width 0, printf("%*c", 0, '?') still prints
 *   one character.
 * - The date uses a fixed 12-character width (LC_ALL=C format).
 */
void	print_unknown_long_format(const char *entry_name, unsigned char d_type, const t_print_widths *widths)
{
	char	dirent_type;

	/* 0.- print type and permissions */
	dirent_type = get_dirent_type_char(d_type);
	printf("%c????????? ", dirent_type);

	/* 1.- print number of hard links */
	printf("%*c ", (int)widths->nlink, '?');

	/* 2.- print owner (left-aligned) */
	printf("%-*c ", (int)widths->owner, '?');

	/* 3.- print group (left-aligned) */
	printf("%-*c ", (int)widths->group, '?');

	/* 4.- print file size or device identifier */
	/* a single '?' in the shared size column, even for DT_CHR or DT_BLK */
	printf("%*c ", (int)widths->size, '?');

	/* 5.- print modification date */
	printf("%12c ", '?');

	/* 6.- print name */
	printf("%s", entry_name);
	
	/* 7.- print symbolic link target */
	/* skipped: no target was read */

	printf("\n");
}
