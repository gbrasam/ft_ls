/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sort_directory.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/15 16:37:54 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/01 12:55:41 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * qsort() comparator: compares two directory entries by name (strcmp()).
 */
static int	compare_directory_name(const void *a, const void *b)
{
	const t_directory_entry	*entry_a;
	const t_directory_entry	*entry_b;

	entry_a = (const t_directory_entry *)a;
	entry_b = (const t_directory_entry *)b;
	return (strcmp(entry_a->name, entry_b->name));
}

/*
 * qsort() comparator for -t: most recent mtime first (ls -t sorts by
 * mtime, not ctime), then tv_nsec, then the name breaks the tie.
 *
 * - Fields are compared with < and >, not subtracted: a time_t
 *   difference may not fit in the returned int.
 * - Entries without valid metadata (stat_ok == 0) are not skipped:
 *   valid ones go first and invalid ones are sorted by name.
 *   st_mtim is never read when stat_ok == 0.
 */
static int compare_directory_time(const void *a, const void *b)
{
	const t_directory_entry	*entry_a;
	const t_directory_entry	*entry_b;

	entry_a = (const t_directory_entry *)a;
	entry_b = (const t_directory_entry *)b;
	if (entry_a->stat_ok == 1 && entry_b->stat_ok == 0)
		return (-1);
	if (entry_a->stat_ok == 0 && entry_b->stat_ok == 1)
		return (1);
	if (entry_a->stat_ok == 1 && entry_b->stat_ok == 1)
	{
		if (entry_a->st.st_mtim.tv_sec > entry_b->st.st_mtim.tv_sec)
			return (-1);
		if (entry_a->st.st_mtim.tv_sec < entry_b->st.st_mtim.tv_sec)
			return (1);
		if (entry_a->st.st_mtim.tv_nsec > entry_b->st.st_mtim.tv_nsec)
			return (-1);
		if (entry_a->st.st_mtim.tv_nsec < entry_b->st.st_mtim.tv_nsec)
			return (1);
	}
	return (compare_directory_name(a, b));
}

/*
 * Reverses the entries in place, swapping whole structures so that
 * each name keeps its metadata.
 */
static void	reverse_directory_entries(t_directory_list *directory_list)
{
	t_directory_entry	tmp;
	size_t				left_index;
	size_t				right_index;

	if (directory_list->count < 2)
		return ;
	left_index = 0;
	right_index = directory_list->count - 1;
	while (left_index < right_index)
	{
		tmp = directory_list->items[left_index];
		directory_list->items[left_index] = directory_list->items[right_index];
		directory_list->items[right_index] = tmp;
		left_index++;
		right_index--;
	}
}

/*
 * Sorts the entries of a directory:
 * - Default: by name. -t: by mtime, most recent first.
 * - -r: reverses the result, after qsort(), so sorting cannot undo it.
 *
 * qsort() moves whole structures, so the metadata stays with its entry.
 * qsort() is not stable, but names are unique within a directory and
 * also break the -t ties, so the comparator never returns 0 for two
 * different entries.
 */
void	sort_directory_entries(t_ctx *ctx, t_directory_list *directory_list)
{
	if (directory_list->count < 2)
		return ;

	if (ctx->opts.t)
		qsort(directory_list->items,
			directory_list->count,
			sizeof(t_directory_entry),
			compare_directory_time);
	else
		qsort(directory_list->items,
			directory_list->count,
			sizeof(t_directory_entry),
			compare_directory_name);

	if (ctx->opts.r)
		reverse_directory_entries(directory_list);
}
