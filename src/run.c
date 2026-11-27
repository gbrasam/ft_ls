/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   run.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/14 13:21:21 by gebravo           #+#    #+#             */
/*   Updated: 2026/10/20 12:15:58 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Runs the listing:
 *
 * 1. Allocates operand_list (one slot for the implicit "." when there
 *    are no operands) and classifies every operand before processing.
 * 2. handle_operands(): reports the errors, prints the files and then
 *    lists the directories (list_directory()).
 *
 * Recoverable errors go to ctx->status and fatal ones to ctx->fatal;
 * main() reports the latter with report_fatal(). Argument parsing and
 * fatal error printing are not done here.
 */
void	run_ls(t_ctx *ctx, t_operands *ops)
{
	t_operand_list	operand_list;
	size_t			count;

	init_operand_list(&operand_list);
	count = ops->count;
	if (count == 0)
		count = 1;
	operand_list.items = malloc(sizeof(t_operand_info) * count);
	if (!operand_list.items)
	{
		ctx->fatal = FATAL_NOMEM;
		return ;
	}
	operand_list.count = count;
	classify_operands(ctx, ops, &operand_list);
	handle_operands(ctx, &operand_list);
	/* handle_operands() may set a fatal error: do not add any return between malloc() and this free() */
	free(operand_list.items);
}
