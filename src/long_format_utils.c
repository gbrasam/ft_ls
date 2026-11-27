/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   long_format_utils.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 12:41:10 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:55:38 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Returns the number of decimal digits of an unsigned value
 * (0 counts as one digit), e.g. 125 -> 3.
 * Negative values and their '-' sign are not handled here.
 */
size_t	count_digits(size_t value)
{
	size_t	digits;

	digits = 1;
	while (value >= 10)
	{
		value /= 10;
		digits++;
	}
	return (digits);
}

/*
 * Updates *max_width if width is greater.
 */
void	update_max_width(size_t width, size_t *max_width)
{
	if (width > *max_width)
		*max_width = width;
}

/*
 * Converts the st_mode bits into the 10-character type and
 * permissions string of ls -l, plus '\0':
 *
 *   permissions[0]     -> file type (- d l c b p s, '?' if unknown)
 *   permissions[1..3]  -> owner permissions (USR)
 *   permissions[4..6]  -> group permissions (GRP)
 *   permissions[7..9]  -> others permissions (OTH)
 *   permissions[10]    -> '\0'
 *
 * The special bits share the execute position:
 *
 *   Position         Special bit   With x   Without x
 *   permissions[3]   S_ISUID       's'      'S'
 *   permissions[6]   S_ISGID       's'      'S'
 *   permissions[9]   S_ISVTX       't'      'T'
 *
 * Example: mode = 0100664 -> -rw-rw-r--
 *          (0100000 regular file, 664 = rw-rw-r--)
 *
 * It only represents the bits: it does not check who can actually
 * execute the file, nor change its permissions.
 */
void	format_file_mode(mode_t mode, char permissions[11])
{
	/* identify the file type */
	if (S_ISREG(mode))
		permissions[0] = '-';
	else if (S_ISDIR(mode))
		permissions[0] = 'd';
	else if (S_ISLNK(mode))
		permissions[0] = 'l';
	else if (S_ISCHR(mode))
		permissions[0] = 'c';
	else if (S_ISBLK(mode))
		permissions[0] = 'b';
	else if (S_ISFIFO(mode))
		permissions[0] = 'p';
	else if (S_ISSOCK(mode))
		permissions[0] = 's';
	else
		permissions[0] = '?';
	
	/* A.- Owner permissions USR (User) ---------------------------------------- */
	/* 1.- read permission */
	if (mode & S_IRUSR)
		permissions[1] = 'r';
	else
		permissions[1] = '-';
	/* 2.- write permission */
	if (mode & S_IWUSR)
		permissions[2] = 'w';
	else
		permissions[2] = '-';
	/* 3.- owner execute permission and setuid special bit */
	/* a.- execute and setuid set? */
	if ((mode & S_IXUSR) && (mode & S_ISUID))
		permissions[3] = 's';
	/* b.- setuid set, but no execute? */
	else if (mode & S_ISUID)
		permissions[3] = 'S';
	/* c.- execute set, but no setuid? */
	else if (mode & S_IXUSR)
		permissions[3] = 'x';
	/* d.- neither execute nor setuid */
	else
		permissions[3] = '-';

	/* B.- Group permissions GRP (Group) ---------------------------------------- */
	/* 1.- read permission */
	if (mode & S_IRGRP)
		permissions[4] = 'r';
	else
		permissions[4] = '-';
	/* 2.- write permission */
	if (mode & S_IWGRP)
		permissions[5] = 'w';
	else
		permissions[5] = '-';
	/* 3.- group execute permission and setgid special bit */
	/* a.- execute and setgid set? */
	if ((mode & S_IXGRP) && (mode & S_ISGID))
		permissions[6] = 's';
	/* b.- setgid set, but no execute? */
	else if (mode & S_ISGID)
		permissions[6] = 'S';
	/* c.- execute set, but no setgid? */
	else if (mode & S_IXGRP)
		permissions[6] = 'x';
	/* d.- neither execute nor setgid */
	else
		permissions[6] = '-';

	/* C.- Others permissions OTH (Others) -------------------------------------- */
	/* 1.- read permission */
	if (mode & S_IROTH)
		permissions[7] = 'r';
	else
		permissions[7] = '-';
	/* 2.- write permission */
	if (mode & S_IWOTH)
		permissions[8] = 'w';
	else
		permissions[8] = '-';
	/* 3.- others execute permission and sticky bit */
	/* a.- execute and sticky bit set? */
	if ((mode & S_IXOTH) && (mode & S_ISVTX))
		permissions[9] = 't';
	/* b.- sticky bit set, but no execute? */
	else if (mode & S_ISVTX)
		permissions[9] = 'T';
	/* c.- execute set, but no sticky bit? */
	else if (mode & S_IXOTH)
		permissions[9] = 'x';
	/* d.- neither execute nor sticky bit */
	else
		permissions[9] = '-';

	permissions[10] = '\0';
}

void	print_file_owner(t_ctx *ctx, uid_t uid, size_t width)
{
	const char	*name;

	name = get_user_name(ctx, uid);
	if (name)
		printf("%-*s ", (int)width, name);
	else
		printf("%*ju ", (int)width, (uintmax_t)uid);
}

void	print_file_group(t_ctx *ctx, gid_t gid, size_t width)
{
	const char	*name;

	name = get_group_name(ctx, gid);
	if (name)
		printf("%-*s ", (int)width, name);
	else
		printf("%*ju ", (int)width, (uintmax_t)gid);
}

/*
 * Returns 1 if mtime is recent, 0 if it is old or in the future.
 *
 * GNU ls rule: a date is recent if it is strictly after
 * (now - HALF_YEAR_SECONDS) and not after now. Seconds and
 * nanoseconds are compared; the limit keeps the nanoseconds of now.
 */
static int	is_recent_file_time(const struct timespec *mtime, const struct timespec *now)
{
	time_t	limit;

	/* exclude dates equal to or after the current instant */
	if ((mtime->tv_sec > now->tv_sec) || ((mtime->tv_sec == now->tv_sec) && (mtime->tv_nsec >= now->tv_nsec)))
		return (0);

	/* dates strictly after the six-month limit are recent */
	limit = now->tv_sec - HALF_YEAR_SECONDS;
	if ((mtime->tv_sec > limit) || ((mtime->tv_sec == limit) && (mtime->tv_nsec > now->tv_nsec)))
		return (1);

	/* dates equal to or before the limit */
	return (0);
}

/*
 * Writes the ls -l date of st_mtim into date:
 *
 *   Recent          "%b %e %H:%M"   Nov  4 14:40
 *   Old or future   "%b %e  %Y"     Nov  4  2025
 *
 * localtime_r() splits the seconds into a local struct tm (it honors
 * TZ) and strftime() turns it into text. If either fails, the raw
 * number of seconds since the Unix Epoch is written, as GNU ls does.
 */
void	format_file_time(const struct stat *st, const struct timespec *now, char date[DATE_BUFFER_SIZE])
{
	struct tm	tm_info;
	const char	*format;

	if (!localtime_r(&st->st_mtim.tv_sec, &tm_info))
	{
		snprintf(date, DATE_BUFFER_SIZE, "%jd", (intmax_t)st->st_mtim.tv_sec);
        return ;
	}
	if (is_recent_file_time(&st->st_mtim, now))
		format = "%b %e %H:%M";
	else
		format = "%b %e  %Y";
	
	if (!strftime(date, DATE_BUFFER_SIZE, format , &tm_info))
		snprintf(date, DATE_BUFFER_SIZE, "%jd", (intmax_t)st->st_mtim.tv_sec);
}

/*
 * Returns the target of a symbolic link as an allocated string,
 * or NULL on error (FATAL_NOMEM for memory errors; readlink()
 * errors are reported as non-serious).
 *
 * - Initial size: st_size + 1 (st_size is usually the target length,
 *   but this is not guaranteed), or LINK_BUFFER_INITIAL_SIZE if
 *   st_size <= 0 (e.g. links in /proc).
 * - readlink() does not add '\0' and truncates silently: while
 *   n == size the buffer is doubled and the read repeated, so in
 *   the end n < size leaves room for the terminator.
 */
char	*read_link_target(t_ctx *ctx, const char *path, const struct stat *st)
{
	ssize_t	n;
	size_t	size;
	char	*target;
	char	*tmp;

	if (st->st_size > 0)
	{
		/* avoid truncation in the conversion and overflow in the sum */
		if ((uintmax_t)st->st_size > SIZE_MAX - 1)
		{
			ctx->fatal = FATAL_NOMEM;
			return (NULL);
		}
		size = (size_t)st->st_size + 1;
	}
	else
		size = LINK_BUFFER_INITIAL_SIZE;

	target = malloc(sizeof(char) * size);
	if (!target)
	{
		ctx->fatal = FATAL_NOMEM;
		return (NULL);
	}
	n = readlink(path, target, size);
	if (n == -1)
	{
		report_error(ctx, false, "cannot read symbolic link", path, errno);
		free(target);
		return (NULL);
	}
	while ((size_t)n == size)
	{
		if (size > SIZE_MAX / 2)
		{
			free(target);
			ctx->fatal = FATAL_NOMEM;
			return (NULL);
		}
		size *= 2;
		tmp = realloc(target, size);
		if (!tmp)
		{
			free(target);
			ctx->fatal = FATAL_NOMEM;
			return (NULL);
		}
		target = tmp;
		n = readlink(path, target, size);
		if (n == -1)
		{
			report_error(ctx, false, "cannot read symbolic link", path, errno);
			free(target);
			return (NULL);
		}
	}
	target[n] = '\0';
	return (target);
}
