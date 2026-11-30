#ifdef __VMS
#pragma module PT_COND_REWAIT "X-1"
#endif
/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright 2026 iamcamiel
 * Copyright 2026 VMS Software, Inc.
 * X-1 CV Camiel Vanderhoeven 30-Nov-2026: Exercise repeated CV signals after unlock.
 */
#include "PTS_CHECK.H"

struct rewait_pair {
	pthread_mutex_t mutex;
	pthread_cond_t work_cv, progress_cv;
	pthread_t waiter, signaler;
	unsigned long registered, published, acknowledged;
	unsigned long seed;
};

static void *wait_for_work(void *arg)
{
	struct rewait_pair *pair = arg;
	unsigned long i;

	CHECK(pthread_mutex_lock(&pair->mutex));
	for (i = 0; i < pts_control.iterations; i++) {
		/* The signaler can observe registration only after cond_wait
		 * releases this mutex. The waiter uses the same CV every round. */
		pair->registered = i + 1;
		CHECK(pthread_cond_signal(&pair->progress_cv));
		while (pair->published == i)
			CHECK(pthread_cond_wait(&pair->work_cv, &pair->mutex));
		REQUIRE(pair->published == i + 1);
		pair->acknowledged = i + 1;
	}
	/* Earlier acknowledgments accompany registration for the next round. */
	CHECK(pthread_cond_signal(&pair->progress_cv));
	CHECK(pthread_mutex_unlock(&pair->mutex));
	return NULL;
}

static void *signal_work(void *arg)
{
	struct rewait_pair *pair = arg;
	unsigned long i, random = pair->seed;

	for (i = 0; i < pts_control.iterations; i++) {
		CHECK(pthread_mutex_lock(&pair->mutex));
		while (pair->registered != i + 1 || pair->acknowledged != i)
			CHECK(pthread_cond_wait(&pair->progress_cv, &pair->mutex));
		pair->published = i + 1;
		CHECK(pthread_mutex_unlock(&pair->mutex));
		CHECK(pthread_cond_signal(&pair->work_cv));
		pts_yield(&random);
	}
	CHECK(pthread_mutex_lock(&pair->mutex));
	while (pair->acknowledged != pts_control.iterations)
		CHECK(pthread_cond_wait(&pair->progress_cv, &pair->mutex));
	CHECK(pthread_mutex_unlock(&pair->mutex));
	return NULL;
}

int test_main(int argc, char **argv)
{
	unsigned long signalers = pts_control.threads / 2;
	unsigned long pair_count = (pts_control.threads + 1) / 2;
	unsigned long i;
	struct rewait_pair *pairs = calloc(pair_count, sizeof(*pairs));

	(void)argc; (void)argv;
	if (pairs == NULL) {
		perror("allocating CV pairs");
		return PTS_UNRESOLVED;
	}
	for (i = 0; i < pair_count; i++) {
		struct rewait_pair *pair = &pairs[i];
		pair->seed = pts_control.seed + i;
		CHECK(pthread_mutex_init(&pair->mutex, NULL));
		CHECK(pthread_cond_init(&pair->work_cv, NULL));
		CHECK(pthread_cond_init(&pair->progress_cv, NULL));
		CHECK(pthread_create(&pair->waiter, NULL, wait_for_work, pair));
		if (i < signalers)
			CHECK(pthread_create(&pair->signaler, NULL, signal_work, pair));
	}
	/* With an odd worker budget, main is the last pair's signaler. */
	if (signalers < pair_count)
		signal_work(&pairs[signalers]);
	for (i = 0; i < pair_count; i++) {
		struct rewait_pair *pair = &pairs[i];
		CHECK(pthread_join(pair->waiter, NULL));
		if (i < signalers)
			CHECK(pthread_join(pair->signaler, NULL));
		REQUIRE(pair->acknowledged == pts_control.iterations);
		CHECK(pthread_cond_destroy(&pair->progress_cv));
		CHECK(pthread_cond_destroy(&pair->work_cv));
		CHECK(pthread_mutex_destroy(&pair->mutex));
	}
	free(pairs);
	return PTS_PASS;
}
