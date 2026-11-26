/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clean.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/07 13:37:12 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 11:15:25 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

static void clean_id_cache(t_ctx *ctx)
{
	size_t	i;

	i = 0;
	while (i < ctx->uid_cache.count)
	{
		free(ctx->uid_cache.items[i].name);
		ctx->uid_cache.items[i].name = NULL;
		i++;
	}

	i = 0;
	while (i < ctx->gid_cache.count)
	{
		free(ctx->gid_cache.items[i].name);
		ctx->gid_cache.items[i].name = NULL;
		i++;
	}

	ctx->uid_cache.count = 0;
	ctx->gid_cache.count = 0;
}

/**
 * No libero individualmente ops->items[i], porque esos punteros apuntan a
 * cadenas de argv, que no he reservado yo.
 */
void	clean_all(t_ctx *ctx, t_operands *ops)
{
	clean_id_cache(ctx);
	free(ops->items);
	ops->items = NULL;
	ops->count = 0;
}

void	clean_directory_list(t_directory_list *list)
{
	size_t	i;

	i = 0;
	while (i < list->count)
	{
		free(list->items[i].name);
		i++;
	}
	free(list->items);
	list->items = NULL;
	list->count = 0;
	list->capacity = 0;
}
