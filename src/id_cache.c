/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   id_cache.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/02 11:41:25 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 16:55:55 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

static t_uid_cache_entry	*find_uid(t_uid_cache *cache, uid_t uid)
{
	size_t	i;

	i = 0;
	while (i < cache->count)
	{
		if (cache->items[i].uid == uid)
			return (&cache->items[i]);
		i++;
	}
	return (NULL);
}

const char	*get_user_name(t_ctx *ctx, uid_t uid)
{
	t_uid_cache_entry	*entry;
	struct passwd		*pw;

	/* 1. buscar el UID en la caché */
	entry = find_uid(&ctx->uid_cache, uid);
	if (entry)
		return (entry->name);
	/* 2. si el UID no está en la caché, consultar al sistema */
	errno = 0;
	pw = getpwuid(uid);
	if (!pw && errno != 0)
		return (NULL);
	/* 3. insertar en la caché si hay espacio */
	if (ctx->uid_cache.count < ID_CACHE_CAPACITY)
	{
		entry = &ctx->uid_cache.items[ctx->uid_cache.count];
		entry->uid = uid;
		if (pw)
		{
			entry->name = strdup(pw->pw_name);
			if (!entry->name)
				return (pw->pw_name);
		}
		else
			entry->name = NULL;
		ctx->uid_cache.count++;
		return (entry->name);
	}
	/* 4. caché llena: devolver el resultado sin almacenarlo */
	if (pw)
		return (pw->pw_name);
	return (NULL);
}

static t_gid_cache_entry	*find_gid(t_gid_cache *cache, gid_t gid)
{
	size_t	i;

	i = 0;
	while (i < cache->count)
	{
		if (cache->items[i].gid == gid)
			return (&cache->items[i]);
		i++;
	}
	return (NULL);
}

const char	*get_group_name(t_ctx *ctx, gid_t gid)
{
	t_gid_cache_entry	*entry;
	struct group		*gr;

	/* 1. buscar el GID en la caché */
	entry = find_gid(&ctx->gid_cache, gid);
	if (entry)
		return (entry->name);
	/* 2. si el GID no está en la caché, consultar al sistema */
	errno = 0;
	gr = getgrgid(gid);
	if (!gr && errno != 0)
		return (NULL);
	/* 3. insertar en la caché si hay espacio */
	if (ctx->gid_cache.count < ID_CACHE_CAPACITY)
	{
		entry = &ctx->gid_cache.items[ctx->gid_cache.count];
		entry->gid = gid;
		if (gr)
		{
			entry->name = strdup(gr->gr_name);
			if (!entry->name)
				return (gr->gr_name);
		}
		else
			entry->name = NULL;
		ctx->gid_cache.count++;
		return (entry->name);
	}
	/* 4. caché llena: devolver el resultado sin almacenarlo */
	if (gr)
		return (gr->gr_name);
	return (NULL);
}
