#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <stdio.h>
#include <sys/timerfd.h>
#include <sys/random.h>

#include "game_types.h"
#include "render.h"

#define PENALTY_SEC 2

static void update_timer_interval(int timer_fd, unsigned long interval_ms) {
	struct itimerspec new_value = {0};
	new_value.it_interval.tv_sec = interval_ms / 1000U;
    new_value.it_interval.tv_nsec = (interval_ms % 1000U) * 1000000UL;
	new_value.it_value = new_value.it_interval;

	timerfd_settime(timer_fd, 0, &new_value, NULL);
}

static void one_shot_timer(int timer_fd, unsigned long value_ms) {
	struct itimerspec new_value = {0};
	new_value.it_value.tv_sec = value_ms / 1000U;
	new_value.it_value.tv_nsec = (value_ms % 1000U) * 1000000UL;
	new_value.it_interval.tv_sec = 0;
	new_value.it_interval.tv_nsec = 0;

	timerfd_settime(timer_fd, 0, &new_value, NULL);
}

static void spawn_food(struct app_state *app)
{
	bool occupied;
	unsigned int rand_value[2];
	do {
		occupied = false;
		getrandom(&rand_value, sizeof(rand_value), GRND_NONBLOCK);

		app->food.x = rand_value[0] % GRID_SIZE;
		app->food.y = GRID_OFFSET_Y + (rand_value[1] % GRID_SIZE);

		for (unsigned int i = 0; i < app->snake_len; i++) {
			if (app->snake[i].x == app->food.x && app->snake[i].y == app->food.y) {
				occupied = true;
				break;
			}
		}
	} while (occupied);
}

void reset_snake(struct app_state *app)
{
	spawn_food(app);
	app->snake[0].x = GRID_SIZE / 2; app->snake[0].y = GRID_OFFSET_Y + (GRID_SIZE / 2);
	app->snake_len = 1;
	app->session_score = (uint8_t)0;
	app->game_started = false;
	app->tick_interval = 180;
	if (app->timer_fd > 0) {
		update_timer_interval(app->timer_fd, app->tick_interval);
	}
	else {
		fprintf(stderr, "The timer fd for unexcepted reason does not exist the game will stop\n");
		app->running = false;
	}
	app->queue_len = 0;
	app->dir = DIR_UP;
	app->last_dir = DIR_UP;
}

static void trigger_game_over(struct app_state *app) {
	app->game_pause = false;
	if (app->session_score > app->high_score) {
		app->high_score = app->session_score;
	}
	app->game_over = true;
	app->refresh = true;
	
	clock_gettime(CLOCK_MONOTONIC, &app->game_over_until);
	app->game_over_until.tv_sec += PENALTY_SEC;
	one_shot_timer(app->timer_fd, 2000UL);
}

void update_game(struct app_state *app)
{	
	// Go forward
	for (unsigned int i = app->snake_len - 1; i > 0; i--) {
		app->snake[i] = app->snake[i - 1];
	}
	// Movement
	if (app->queue_len > 0) {
		app->dir = app->input_queue[0];
		app->input_queue[0] = app->input_queue[1];
		app->queue_len--;
	}
	switch (app->dir) {
		case DIR_UP:	app->snake[0].y--; break;
		case DIR_DOWN:	app->snake[0].y++; break;
		case DIR_LEFT:	app->snake[0].x--;break;
		case DIR_RIGHT: app->snake[0].x++; break;
	}
	app->last_dir = app->dir;

	// Collision with map boundaries
	if (app->game_mode == CLASSIC) {
		if (app->snake[0].x < 0 || app->snake[0].x >= GRID_SIZE ||
			app->snake[0].y < GRID_OFFSET_Y || app->snake[0].y >= GRID_SIZE + GRID_OFFSET_Y)
		{
			trigger_game_over(app);
			return;
		}
	}
	else if (app->game_mode == TOROIDAL) {
		if (app->snake[0].x < 0) app->snake[0].x = GRID_SIZE - 1;
		/*
		The drawing start from the left-up vertex;
		as a result, when the snak's head start from the GRID_SIZE that means the snake will be drawed out of boundes.
		However, the drawing function does not draw out of bounds so no Undefined Behavior will happen.
		On the other hand, the snake will take more littel longer to appear in the board
		-because it is started at one more extra block-
		so reduce 1 from the index will cancel this effect.
		*/
		else if (app->snake[0].x >= GRID_SIZE) app->snake[0].x = 0;
		else if (app->snake[0].y < GRID_OFFSET_Y) app->snake[0].y = GRID_SIZE + GRID_OFFSET_Y - 1; // the same
		else if (app->snake[0].y >= GRID_SIZE + GRID_OFFSET_Y) app->snake[0].y = GRID_OFFSET_Y;
	}
	
	// Ate itself
	for (unsigned int i = 1; i < app->snake_len; i++) {
		if (app->snake[0].x == app->snake[i].x &&
			app->snake[0].y == app->snake[i].y)
		{
			trigger_game_over(app);
			return;
		}
	}

	// Ate The food
	if (app->snake[0].x == app->food.x &&
		app->snake[0].y == app->food.y)
	{
		if (app->snake_len < MAX_SNAKE) {
			app->snake[app->snake_len] = app->snake[app->snake_len - 1];
			app->snake_len++;
			app->session_score++;
			if (app->tick_interval > 60 && (app->snake_len % 5) == 0) {
				app->tick_interval -= 10;
				update_timer_interval(app->timer_fd, app->tick_interval);
			}
		}
		spawn_food(app);
	}
}