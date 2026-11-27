/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   display_directory_entries.c                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/16 12:09:45 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:15:18 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * In a single pass over the entries, updates the -l column widths
 * and accumulates their st_blocks.
 *
 * - directory_list already holds only the entries allowed by -a
 *   (filtered in read_directory()).
 * - Only entries with stat_ok == 1 contribute.
 * - The widths are individual maximums; the final size/major/minor
 *   alignment is done afterwards by prepare_size_widths().
 * - The raw st_blocks values (512-byte units on Linux) are summed;
 *   the conversion to ls units is done once, after the sum.
 */
static void	prepare_entries_info(t_ctx *ctx, const t_directory_list *directory_list, t_print_widths *widths, blkcnt_t *total_blocks)
{
	size_t	i;

	i = 0;
	while (i < directory_list->count)
	{
		if (directory_list->items[i].stat_ok)
		{
			/* widths */
			update_print_widths(ctx, &directory_list->items[i].st, widths);
			/* total */
			*total_blocks += directory_list->items[i].st.st_blocks;
		}
		i++;
	}
}

/*
 * Prints every stored entry, even if lstat() failed.
 * With -l:
 * - stat_ok == 1: prints using the valid st metadata.
 * - stat_ok == 0: prints the d_type (if known) and '?' for the
 *   unknown metadata. st must never be read in this case.
 */
static void	print_directory_entries(t_ctx *ctx, const t_directory_list *directory_list, const t_print_widths *widths)
{
	char	*path;
	size_t	i;

	i = 0;
	while (i < directory_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (ctx->opts.l)
		{
			if (directory_list->items[i].stat_ok)
			{
				path = build_path(directory_list->directory_name, directory_list->items[i].name);
				if (!path)
				{
					ctx->fatal = FATAL_NOMEM;
					return ;
				}
				print_long_format(ctx, directory_list->items[i].name, path, &directory_list->items[i].st, widths);
				free(path);
			}
			else
				print_unknown_long_format(directory_list->items[i].name, directory_list->items[i].d_type, widths);
		}
		else
			printf("%s\n", directory_list->items[i].name);
		i++;
	}
}

/*
 * Converts 512-byte blocks (st_blocks on Linux) into 1 KiB blocks,
 * the unit GNU ls uses by default for "total N", rounding up:
 *   8 -> 4, 7 -> 4, 0 -> 0
 */
static blkcnt_t	convert_to_kib_blocks(blkcnt_t total_blocks)
{
	blkcnt_t	total_kib_blocks;

	total_kib_blocks = total_blocks / 2;
	if (total_blocks % 2 != 0)
		total_kib_blocks++;
	return (total_kib_blocks);
}

/*
 * Prints the entries of a directory already loaded and sorted.
 *
 * With -l: computes the widths and the total blocks, adjusts the
 * column shared by size and major/minor, prints "total N"
 * (in 1 KiB blocks) and then the entries.
 * Without -l: prints only the names.
 *
 * Widths and total are reset on every call, so each directory
 * is independent of the previous ones.
 */
static void	display_directory_entries(t_ctx *ctx, t_directory_list *directory_list)
{
	t_print_widths	widths;
	blkcnt_t		total_blocks;

	init_print_widths(&widths);
	total_blocks = 0;
	if (ctx->opts.l)
	{
		prepare_entries_info(ctx, directory_list, &widths, &total_blocks);
		prepare_size_widths(&widths);
		printf("total %jd\n", (intmax_t)convert_to_kib_blocks(total_blocks));
	}
	print_directory_entries(ctx, directory_list, &widths);
}

void	handle_directory_entries(t_ctx *ctx, t_directory_list *directory_list)
{
	sort_directory_entries(ctx, directory_list);
	display_directory_entries(ctx, directory_list);
}
