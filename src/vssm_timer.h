/*
 * SMtimer.h
 *
 *  Created on: 7 mars 2015
 *      Author: Xavier
 */

/* SM State Machine style timer
 * This timer is aimed at polled state machines (machines run at 1Hz for example)
 */

#ifndef SMTIMER_H_
#define SMTIMER_H_

#include <stdlib.h>

#ifdef ARDUINO
#include <Arduino.h>
typedef unsigned long t_vssm_timer_date ; // should be the same type as returned by the millis() function
#else
#ifdef __unix__
typedef long long unsigned t_vssm_timer_date ;
#else
#error "cannot set internal timer sizes (unsigned long on arduino, long long on unix)"
#endif
#endif

typedef struct _t_vssm_timer
{
	unsigned char started;
	t_vssm_timer_date startDate;
	t_vssm_timer_date endDate;
	t_vssm_timer_date duration;
} t_vssm_timer;

void vssm_timer_init( t_vssm_timer * p_tm);
void vssm_timer_start(t_vssm_timer * p_tm, t_vssm_timer_date duration);
void vssm_timer_stop(t_vssm_timer * p_tm);
unsigned char vssm_timer_isStarted(t_vssm_timer * p_tm);
unsigned char vssm_timer_isExpired(t_vssm_timer * p_tm);
#endif /* SMTIMER_H_ */
