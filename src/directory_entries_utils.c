/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   directory_entries_utils.c                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 13:33:40 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/10 10:25:30 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Computes the next capacity: 4 on the first allocation, then doubled.
 * Returns 1 if doubling, or the byte size for realloc()
 * (new_capacity * sizeof(t_directory_entry)), would overflow size_t.
 */
int calculate_capacity(size_t capacity, size_t *new_capacity)
{
	if (capacity == 0)
		*new_capacity = 4;
	else
	{
		if (capacity > SIZE_MAX / 2)
			return (1);
		*new_capacity = capacity * 2;
	}
	if (*new_capacity > (SIZE_MAX / sizeof(t_directory_entry)))
		return (1);

	return (0);
}

/*
 * Gets the lstat() metadata of an entry found by readdir().
 * Only called when an option needs it (-l, -t, or -R with DT_UNKNOWN).
 *
 * If lstat() fails, the error is reported as non-serious (status 1),
 * stat_ok stays 0 and the directory traversal continues.
 *
 * Returns 0 (even if lstat() failed), or 1 on a fatal memory error
 * while building the path (sets FATAL_NOMEM).
 */
int	load_stat(t_ctx *ctx, const char *directory_name, t_directory_entry *directory_entry)
{
	char	*path;

	path = build_path(directory_name, directory_entry->name);
	if (!path)
	{
		ctx->fatal = FATAL_NOMEM;
		return (1);
	}
	if (lstat(path, &directory_entry->st) == 0)
		directory_entry->stat_ok = 1;
	else
		report_error(ctx, false, "cannot access", path, errno);
	free(path);
	return (0);
}

/*
 * Ensures there is room to store a new entry, growing the array
 * only when it is full.
 * items and capacity are updated only if realloc() succeeds;
 * on failure the previous memory and its entries are kept.
 * Returns 0 on success, 1 on overflow or allocation failure.
 */
int	ensure_capacity(t_directory_list *directory_list)
{
	t_directory_entry	*entries;
	size_t				new_capacity;

	if (directory_list->count < directory_list->capacity)
		return (0);

	if (calculate_capacity(directory_list->capacity, &new_capacity) == 1)
		return (1);

	entries = realloc(directory_list->items, sizeof(t_directory_entry) * new_capacity);
	if (!entries)
		return (1);

	directory_list->items = entries;
	directory_list->capacity = new_capacity;
	return (0);
}
