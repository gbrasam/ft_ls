/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/02 15:22:41 by gebravo           #+#    #+#             */
/*   Updated: 2026/10/20 10:35:35 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/**
 * Classifies an argument, without validating it or changing the
 * parser state.
 *
 * end_opts == 1 means "--" was already found: no more options.
 *
 * end_opts == 1               → ARG_OPERAND
 * does not start with '-'     → ARG_OPERAND
 * exactly "-"                 → ARG_OPERAND
 * exactly "--"                → ARG_END_OPTIONS
 * starts with "--..."         → ARG_LONG
 * any other "-..."            → ARG_SHORT
 *
 * Each if returns, so the later checks can assume arg[0] == '-'
 * and arg[1] != '\0'.
 */
static t_argkind	classify_arg(const char *arg, int end_opts)
{
	if (end_opts || arg[0] != '-' || arg[1] == '\0')
		return (ARG_OPERAND);
	if (arg[1] == '-' && arg[2] == '\0')
		return (ARG_END_OPTIONS);
	if (arg[1] == '-')
		return (ARG_LONG);
	return (ARG_SHORT);
}

/**
 * Enables in ctx->opts the flags of a short option argument:
 * l, R, a, r, t [SUBJECT].
 * Characters are processed left to right from arg[1]; on the first
 * unknown one (e.g. 'x' in "-lax"), ctx->invalid points to it and
 * -1 is returned.
 */
static int	parse_option(t_ctx *ctx, const char *arg)
{
	int	i;

	i = 1;
	while (arg[i])
	{
		switch (arg[i])
		{
			case 'l':
				ctx->opts.l = 1;
				break ;
			case 'R':
				ctx->opts.big_r = 1;
				break ;
			case 'a':
				ctx->opts.a = 1;
				break ;
			case 'r':
				ctx->opts.r = 1;
				break ;
			case 't':
				ctx->opts.t = 1;
				break ;
			default:
				ctx->invalid = &arg[i];
				return (-1);
		}
		i++;
	}
	return (0);
}	

/**
 * First pass over argv: classifies each argument, validates the
 * options and counts the operands, so that parse_args() allocates
 * only the memory needed.
 *
 * ARG_OPERAND     → count it
 * ARG_END_OPTIONS → end_opts = 1
 * ARG_SHORT       → parse the option (-a, -l, etc.)
 * ARG_LONG        → error (long options are not supported)
 *
 * operand_count is only a counter; ops->count grows later, in
 * store_operands(), as the operands are actually stored.
 */
static int	scan_args(int argc, char **argv, t_ctx *ctx, size_t *operand_count)
{
	int			i;
	int			end_opts;
	t_argkind	arg_kind;

	i = 1;
	end_opts = 0;
	while (i < argc)
	{
		arg_kind = classify_arg(argv[i], end_opts);
		if (arg_kind == ARG_OPERAND)
			(*operand_count)++;
		else if (arg_kind == ARG_SHORT)
		{
			if (parse_option(ctx, argv[i]) == -1)
			{
				ctx->invalid_kind = ARG_SHORT;
				ctx->fatal = FATAL_OPTION;
				return (-1);
			}
		}
		else if (arg_kind == ARG_LONG)
		{
			ctx->invalid = argv[i];
			ctx->invalid_kind = ARG_LONG;
			ctx->fatal = FATAL_OPTION;
			return (-1);
		}
		else if (arg_kind == ARG_END_OPTIONS)
			end_opts = 1;
		i++;
	}
	return (0);
}

static void	store_operands(int argc, char **argv, t_operands *ops)
{
	int			i;
	int			end_opts;
	t_argkind	arg_kind;

	i = 1;
	end_opts = 0;
	while (i < argc)
	{
		arg_kind = classify_arg(argv[i], end_opts);
		if (arg_kind == ARG_END_OPTIONS)
			end_opts = 1;
		else if (arg_kind == ARG_OPERAND)
		{
			ops->items[ops->count] = argv[i];
			ops->count++;
		}
		i++;
	}
	ops->items[ops->count] = NULL;
}

/**
 * Parses the command line into ctx->opts and ops.
 *
 * [SUBJECT] Mandatory options: -l, -R, -a, -r and -t.
 *
 * [DESIGN] Any other option is unsupported: the error is reported
 *          on stderr through FATAL_OPTION.
 *
 * [GNU] Behavior follows GNU ls:
 *       - Short options may be separate or grouped: -l -a -t / -lat
 *       - Options may appear before or after the operands, until "--".
 *       - "-" alone is an operand.
 *       - "--" ends the options and is not an operand: everything
 *         after it is an operand (./ft_ls -- -a).
 *       - "--..." is a long option, unsupported in ft_ls.
 *       - Repeated options keep their flag enabled: -a -a / -aa
 *       - In grouped options, the error is the first unknown character.
 *
 * [DESIGN] Operands are counted first, then stored in argv order.
 *          With no operands, the parser does NOT add ".": the implicit
 *          "." is handled later, in classify_operands().
 *
 * Returns 0 on success (also with no operands), -1 on error.
 */
int	parse_args(int argc, char **argv, t_ctx *ctx, t_operands *ops)
{
	size_t	operand_count;

	operand_count = 0;
	init_ops(ops);
	if (scan_args(argc, argv, ctx, &operand_count) == -1)
		return (-1);
	if (operand_count == 0)
		return (0);
	ops->items = malloc(sizeof(char *) * (operand_count + 1));
	if (!ops->items)
	{
		ctx->fatal = FATAL_NOMEM;
		return (-1);
	}
	store_operands(argc, argv, ops);
	return (0);
}
