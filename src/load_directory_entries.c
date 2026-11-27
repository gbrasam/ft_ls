/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   load_directory_entries.c                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/16 12:09:45 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/10 10:25:28 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

static DIR	*open_directory(t_ctx *ctx, const char *name, bool is_operand)
{
	DIR	*dir;

	dir = opendir(name);
	if (!dir)
	{
		report_error(ctx, is_operand, "cannot open directory", name, errno);
		return (NULL);
	}
	return (dir);
}

/*
 * Stores one directory entry in the dynamic array.
 *
 * - The name is copied with strdup(), because readdir() may reuse
 *   its memory.
 * - d_type is kept so the type is known even if lstat() fails.
 * - stat_ok starts at 0: the metadata is not valid until lstat()
 *   succeeds.
 * - lstat() is called only with -l, -t, or -R when d_type == DT_UNKNOWN
 *   (to know whether it is a directory). If it fails in that -R case,
 *   the entry is not recursed into.
 * - count is incremented only if the entry was stored.
 *
 * Returns 0 on success, 1 on a fatal memory error.
 */
static int	store_entry(t_ctx *ctx, const char *directory_name, const char *entry_name, unsigned char entry_type, t_directory_list *directory_list) 
{
	t_directory_entry	*directory_entry;

	if (ensure_capacity(directory_list) == 1)
	{
		ctx->fatal = FATAL_NOMEM;
		return (1);
	}

	directory_entry = &directory_list->items[directory_list->count];

	directory_entry->name = strdup(entry_name);
	if (!directory_entry->name)
	{
		ctx->fatal = FATAL_NOMEM;
		return (1);
	}

	directory_entry->stat_ok = 0;
	directory_entry->d_type = entry_type;
	if (ctx->opts.l || ctx->opts.t || (ctx->opts.big_r && directory_entry->d_type == DT_UNKNOWN))
	{
		if (load_stat(ctx, directory_name, directory_entry) == 1)
		{
			free(directory_entry->name);
			return (1);
		}
	}

	directory_list->count++;
	return (0);
}

/*
 * Reads the entries of an open directory with readdir(), applies
 * the -a filter and stores them with store_entry().
 *
 * errno is reset before each readdir(), because NULL means either
 * end of directory (errno == 0) or a read error (errno != 0).
 *
 * A readdir() error is reported (severity given by is_operand), but 0
 * is still returned so the entries already stored can be printed.
 *
 * Returns 0 for a complete or usable partial read, 1 on a fatal error.
 */
static int	read_directory(t_ctx *ctx, const char *directory_name, DIR *dir, t_directory_list *directory_list, bool is_operand)
{
	struct dirent	*entry;

	errno = 0;
	entry = readdir(dir);
	while (entry)
	{
		if (ctx->opts.a || entry->d_name[0] != '.')
		{
			if (store_entry(ctx, directory_name, entry->d_name, entry->d_type, directory_list) == 1)
				return (1);
		}
		errno = 0;
		entry = readdir(dir);
	}
	if (errno != 0)
		report_error(ctx, is_operand, "reading directory", directory_name, errno);
	return (0);
}

/*
 * Opens, reads and closes a directory.
 *
 * 1. opendir(): on failure, reports the error and returns 1
 *    (status 2 for an argv operand, 1 for a -R subdirectory).
 * 2. Only if opendir() succeeded, prints the block separator
 *    (ctx->printed) and the header (ctx->headers) BEFORE reading,
 *    so the entries' lstat() errors appear after their header.
 * 3. read_directory(): reads and stores the visible entries.
 * 4. closedir(): always runs after a successful opendir(), even after
 *    a fatal read error. A close error is reported, but the entries
 *    already read are kept.
 *
 * Returns 0 for a complete or usable partial read,
 * 1 on an open error or a fatal error while reading.
 */
int	load_directory_entries(t_ctx *ctx, const char *directory_name, t_directory_list *directory_list, bool is_operand)
{
	DIR	*dir;
	int	flag_read;

	dir = open_directory(ctx, directory_name, is_operand);
	if (!dir)
		return (1);

	if (ctx->printed)
		printf("\n");
	if (ctx->headers)
		printf("%s:\n", directory_name);

	flag_read = read_directory(ctx, directory_name, dir, directory_list, is_operand);
	
	if (closedir(dir) == -1)
		report_error(ctx, is_operand, "closing directory", directory_name, errno);
	return (flag_read);
}
