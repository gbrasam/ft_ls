/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   operands_handle.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/15 16:09:05 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:15:15 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/* ----------------------------------------------------------- handle_error ----------------------------------------------------------- */

/*
 * Reports every OPS_ERROR operand (status = 2) without stopping.
 *
 * Runs before sort_operands(), so the errors keep the original argv
 * order regardless of -r and -t. The OPS_ERROR operands stay in the
 * array; handle_files() and handle_directories() skip them.
 */
static void handle_error(t_ctx *ctx, t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].kind == OPS_ERROR)
			report_error(ctx, true, "cannot access", operand_list->items[i].name, operand_list->items[i].err);
		i++;
	}
}

/* ----------------------------------------------------------- operand widths ----------------------------------------------------------- */

/*
 * Computes the -l widths of the operand file block.
 * Every valid operand is included (OPS_FILE and OPS_DIRECTORY):
 * directories are not printed in this block, but their metadata
 * affects its column widths. OPS_ERROR is skipped (stat_ok == 0).
 */
static void	prepare_operand_widths(t_ctx *ctx, const t_operand_list *operand_list, t_print_widths *widths)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].stat_ok)
			update_print_widths(ctx, &operand_list->items[i].st, widths);
		i++;
	}
}

/* ------------------------------------------------------------ handle_files ------------------------------------------------------------ */

/*
 * Prints only the OPS_FILE operands, using their original argv
 * path as the displayed name.
 */
static void	print_files(t_ctx *ctx, const t_operand_list *operand_list, const t_print_widths *widths)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (operand_list->items[i].kind == OPS_FILE)
		{
			if (ctx->opts.l)
				print_long_format(ctx, operand_list->items[i].name, operand_list->items[i].name, &operand_list->items[i].st, widths);
			else
				fprintf(stdout, "%s\n", operand_list->items[i].name);
			if (ctx->fatal != FATAL_NONE)
				return ;
			ctx->printed = true;
		}
		i++;
	}
}

static bool	has_directory_operand(const t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].kind == OPS_DIRECTORY)
			return (true);
		i++;
	}
	return (false);
}

static void	handle_files(t_ctx *ctx, t_operand_list *operand_list)
{
	t_print_widths	widths;

	init_print_widths(&widths);
	if (ctx->opts.l)
	{
		prepare_operand_widths(ctx, operand_list, &widths);
		prepare_size_widths(&widths);
	}
	print_files(ctx, operand_list, &widths);
	if (ctx->fatal != FATAL_NONE || !ctx->printed)
		return ;
	if (has_directory_operand(operand_list))
	{
		putchar('\n');
		ctx->printed = false;
	}
}

/* -------------------------------------------------------- handle_directories -------------------------------------------------------- */

/*
 * Lists every OPS_DIRECTORY operand with list_directory().
 *
 * is_operand is always true here: the directory comes from argv,
 * so its opendir(), readdir() and closedir() errors set status = 2.
 * Subdirectories found with -R are listed from handle_subdirectories()
 * with is_operand = false (status = 1, never lowering a previous 2).
 */
static void	handle_directories(t_ctx *ctx, t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (operand_list->items[i].kind == OPS_DIRECTORY)
			list_directory(ctx, operand_list->items[i].name, true);
		i++;
	}
}

/* --------------------------------------------------------- handle_operands --------------------------------------------------------- */

/*
 * [GNU ls] reports all errors first, then the non-directory operands
 * and finally the directories, whatever the argument order.
 *
 * Calling handle_error() before sort_operands() avoids the qsort()
 * instability issue: the errors are already printed in argv order
 * when the array is sorted.
 */
void	handle_operands(t_ctx *ctx, t_operand_list *operand_list)
{
	if (ctx->fatal != FATAL_NONE)
		return ;
	/*
	 * Headers are shown with several operands (errors included) or -R.
	 * ctx->printed controls the separators between blocks.
	 */
	ctx->headers = (operand_list->count > 1 || ctx->opts.big_r);
	handle_error(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	init_long_format_time(ctx);

	if (ctx->fatal != FATAL_NONE)
		return ;
	sort_operands(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	handle_files(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	handle_directories(ctx, operand_list);
}
