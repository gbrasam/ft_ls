/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/02 08:43:05 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/11 11:15:10 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/**
 * Initializes the general context, before processing the operands.
 *
 * (t_ctx){0} is a C99 compound literal: every member, nested ones
 * included, gets its zero value (NULL, 0, false, enum 0). Unlike
 * memset(), it does not rely on NULL being represented by zero bytes.
 *
 * ctx->prog only copies the address of prog; no memory is allocated.
 */
void	init_ctx(t_ctx *ctx, const char *prog)
{
	*ctx = (t_ctx){0};
	ctx->prog = prog;
	ctx->fatal = FATAL_NONE;
}

void	init_ops(t_operands *ops)
{
	ops->items = NULL;
	ops->count = 0;
}

void	init_operand_list(t_operand_list *operand_list)
{
	operand_list->items = NULL;
	operand_list->count = 0;
}

/**
 * Initializes ctx->now, only when -l is enabled.
 *
 * The clock is read once, so the whole run shares the same time
 * reference; it is compared with st_mtim to decide whether the
 * time or the year is shown.
 * CLOCK_REALTIME is used because it gives calendar time, comparable
 * with st_mtim (CLOCK_MONOTONIC does not).
 * On failure, saves errno and sets FATAL_CLOCK.
 */
void	init_long_format_time(t_ctx *ctx)
{
	if (!ctx->opts.l)
		return ;
	if (clock_gettime(CLOCK_REALTIME, &ctx->now) != 0)
	{
		ctx->error_errno = errno;
		ctx->fatal = FATAL_CLOCK;
	}
}

void	init_directory_list(const char *directory_name, t_directory_list *directory_list)
{
	directory_list->directory_name = directory_name;
	directory_list->items = NULL;
	directory_list->count = 0;
	directory_list->capacity = 0;
}

void	init_print_widths(t_print_widths *print_widths)
{
	print_widths->nlink = 0;
	print_widths->owner = 0;
	print_widths->group = 0;
	print_widths->size = 0;
	print_widths->major = 0;
	print_widths->minor = 0;
}
