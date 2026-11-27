/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   directory_entries.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/16 12:09:45 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/10 09:30:51 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

static void	handle_subdirectories(t_ctx *ctx, t_directory_list *directory_list)
{
	char	*path;
	size_t	i;

	i = 0;
	while (i < directory_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (((directory_list->items[i].stat_ok && S_ISDIR(directory_list->items[i].st.st_mode))
			|| (!directory_list->items[i].stat_ok && directory_list->items[i].d_type == DT_DIR))
			&& strcmp(directory_list->items[i].name, ".") != 0
			&& strcmp(directory_list->items[i].name, "..") != 0)
		{
			path = build_path(directory_list->directory_name, directory_list->items[i].name);
			if (!path)
			{
				ctx->fatal = FATAL_NOMEM;
				return ;
			}
			list_directory(ctx, path, false);
			free(path);
		}
		i++;
	}
}

/*
 * Processes one directory and coordinates its printing
 * and the -R recursion.
 *
 * 1. init_directory_list(): initializes the entry storage.
 * 2. load_directory_entries(): opens the directory, prints the
 *    separator and header (only if opendir() succeeds), reads
 *    and stores the entries and closes it.
 * 3. If loading returns 0:
 *    - handle_directory_entries(): sorts and prints the entries.
 *    - Sets ctx->printed = true.
 *    - With -R and no fatal error, recurses into the subdirectories:
 *      the current entries are printed first, then each subdirectory.
 *      "." and ".." are always skipped (even with -a) and symbolic
 *      links to directories are not followed.
 * 4. clean_directory_list(): always frees the entries,
 *    even if loading failed.
 *
 * IMPORTANT: the separator and header are printed BEFORE readdir(),
 * so the entries' lstat() errors appear after their header.
 */
void	list_directory(t_ctx *ctx, const char *directory_name, bool is_operand)
{
	t_directory_list	directory_list;

	init_directory_list(directory_name, &directory_list);
	if (load_directory_entries(ctx, directory_name, &directory_list, is_operand) == 0)
	{
		handle_directory_entries(ctx, &directory_list);
		ctx->printed = true;
		if (ctx->opts.big_r && ctx->fatal == FATAL_NONE)
			handle_subdirectories(ctx, &directory_list);
	}
	clean_directory_list(&directory_list);
}
