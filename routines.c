/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routines.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 16:05:31 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 16:05:34 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	acquire_pair(t_coder *c, t_sim *ctx)
{
	if (!acquire_dongle(c->first_dongle, ctx, c))
		return (0);
	if (ctx->num_coders == 1)
	{
		while (!sim_term(ctx))
			usleep(250);
		release_dongle(c->first_dongle, ctx);
		return (0);
	}
	if (sim_term(ctx) || !acquire_dongle(c->second_dongle, ctx, c))
	{
		release_dongle(c->first_dongle, ctx);
		return (0);
	}
	if (sim_term(ctx))
	{
		release_dongle(c->second_dongle, ctx);
		release_dongle(c->first_dongle, ctx);
		return (0);
	}
	return (1);
}

static int	compile_step(t_coder *c, t_sim *ctx)
{
	t_time	time;

	lock(&c->state_mutex);
	gettimeofday(&time, NULL);
	c->last_compile_time = time;
	unlock(&c->state_mutex);
	log_event("is compiling", c->cid, ctx);
	if (was_awaken(ctx->time_to_compile, ctx))
	{
		release_dongle(c->second_dongle, ctx);
		release_dongle(c->first_dongle, ctx);
		return (0);
	}
	lock(&c->state_mutex);
	c->compile_count += 1;
	unlock(&c->state_mutex);
	release_dongle(c->second_dongle, ctx);
	release_dongle(c->first_dongle, ctx);
	return (1);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*ctx;

	coder = (t_coder *)arg;
	ctx = coder->global;
	while (!sim_term(ctx))
	{
		if (!acquire_pair(coder, ctx))
			return (NULL);
		if (!compile_step(coder, ctx))
			return (NULL);
		log_event("is debugging", coder->cid, ctx);
		if (was_awaken(ctx->time_to_debug, ctx))
			return (NULL);
		log_event("is refactoring", coder->cid, ctx);
		if (was_awaken(ctx->time_to_refactor, ctx))
			return (NULL);
	}
	return (NULL);
}

static int	check_coder_state(t_sim *ctx, t_coder *coder, int *done)
{
	t_time	lctime;
	t_time	now;
	int		compiles;

	lock(&coder->state_mutex);
	lctime = coder->last_compile_time;
	compiles = coder->compile_count;
	unlock(&coder->state_mutex);
	gettimeofday(&now, NULL);
	if (time_sub(now, lctime) >= ctx->time_to_burnout)
	{
		log_burnout(ctx, coder->cid);
		return (1);
	}
	if (compiles >= ctx->number_of_compiles_required)
		(*done)++;
	return (0);
}

void	*monitoring_routine(void *arg)
{
	t_sim	*ctx;
	int		done;
	int		i;

	ctx = (t_sim *)arg;
	while (!sim_term(ctx))
	{
		done = 0;
		i = 0;
		while (i < ctx->num_coders)
		{
			if (check_coder_state(ctx, &ctx->coders[i], &done))
				return (NULL);
			i++;
		}
		if (done == ctx->num_coders)
		{
			set_stop(ctx);
			return (NULL);
		}
		usleep(420);
	}
	return (NULL);
}
