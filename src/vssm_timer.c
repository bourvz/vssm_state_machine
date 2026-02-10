/*
 * SMtimer.cpp
 *
 *  Created on: 7 mars 2015
 *      Author: Xavier
 */

#include "vssm_timer.h"

#ifdef ARDUINO
#include <Arduino.h>
#else
#ifdef __unix__
/* arduino's "millis()" replacement */
#include <stdlib.h>
#include <sys/time.h>
t_vssm_timer_date millis()
{
	struct timeval te;
	gettimeofday(&te, NULL); // get current time
	t_vssm_timer_date milliseconds = te.tv_sec * 1000LL + te.tv_usec / 1000; // calculate milliseconds
	// printf("milliseconds: %lld\n", milliseconds);
	return milliseconds;
}
#else
#error "cannot replace millis() function, you'll have to do it yourself"
#endif
#endif

void vssm_timer_init( t_vssm_timer * p_tm)
{
	p_tm->duration = 0;
	p_tm->started = 0;
	p_tm->startDate = 0;
	p_tm->endDate = 0;
}

void vssm_timer_start(t_vssm_timer * p_tm, t_vssm_timer_date duration)
{
	p_tm->started = 1;
	p_tm->duration = duration;
	p_tm->startDate = millis();
	p_tm->endDate = p_tm->startDate + p_tm->duration;
}

void vssm_timer_stop(t_vssm_timer * p_tm)
{
	p_tm->started = 0;
}

/* returns 1 if the timer is started, 0 otherwise */
unsigned char vssm_timer_isStarted(t_vssm_timer * p_tm)
{
	return (p_tm->started);
}

/* returns 1 if the timer expired, 0 if not, and 2 if the timer is not started */
unsigned char vssm_timer_isExpired(t_vssm_timer * p_tm)
{
	if (p_tm->started)
	{
		if (millis() > p_tm->endDate)
		{
			p_tm->started = 0;
			return (1); // Timer is expired
		}
		return (0); // Timer still running
	}
	// ERROR: timer not started.
	return (2);
}

