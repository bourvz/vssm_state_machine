/*
 ============================================================================
 Name        : test_sm01.c
 Author      : 
 Version     :
 Copyright   : 
 Description : Hello World in C, Ansi-style
 ============================================================================

 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "vssm_timer.h"
#include "vssm.h"

/*******************************************************/
/* Example of vssm state machine */
/*******************************************************/

/* state machine' timer */
t_vssm_timer g_tm;

/* state machines states functions and transitions implementation:  */

/* State 0 */
int state0_trans0(void)
{
	static int mycount = 0;
	printf("%s called, counter = %d\n", __func__, mycount);

	if (mycount++ < 4)
	{
		return (VSSM_TRANSITION_FALSE);
	}
	else
	{
		return (VSSM_TRANSITION_TRUE);
	}
}

int state0_trans1(void)
{
	printf("%s called\n", __func__);
	return (VSSM_TRANSITION_FALSE);
}

int state0_in(void)
{
	printf("%s called\n", __func__);
	return (VSSM_STATE_OK);
}

/* State 1 */
int state1_trans0(void)
{
	printf("%s called\n", __func__);
	if (vssm_timer_isExpired(&g_tm))
	{
		return (VSSM_TRANSITION_TRUE);
	}
	else
	{
		return (VSSM_TRANSITION_FALSE);
	}
}

int state1_entering(void)
{
	printf("%s called: starting timer ...\n", __func__);
	vssm_timer_start(&g_tm, 6000);
	return (VSSM_STATE_OK);
}

int state1_leaving(void)
{
	printf("%s called\n", __func__);
	return (VSSM_STATE_OK);
}

int state1_in(void)
{
	printf("%s called\n", __func__);
	return (VSSM_STATE_OK);
}

/* State 2 */
int state2_entering(void)
{
	printf("%s : BYE !!!!! \n", __func__);
	return (VSSM_STATE_OK);
}

#define STATE_BEGIN VSSM_ENTRY_STATE
#define STATE_END 2

/* Definition of states, corresponding functions, transitions, and the state they lead to*/
t_vssm_state g_states[] = {
		// State 0: a state with two transitions
		{ NULL, NULL, state0_in, { { state0_trans0, 1 }, { state0_trans1, 2 }, { NULL, 0 } }, },

		// State 1
		{ state1_entering, state1_leaving, state1_in, { { state1_trans0, 2 }, { NULL, 0 } }, },

		// State 2 (STATE_END)
		{ state2_entering, NULL, NULL, { } } // Only the 'entering' function is called for this last state. TODO: May change later...
};

/* Definition of the state machine itself */
t_vssm_state_machine g_sm = { g_states, VSSM_NUM(g_states), STATE_BEGIN, STATE_END };

/* graphical representation using graphviz : copy/paste the following line in a file named dot.dot

# command line : dot dot.dot -Tpng > dot.png

digraph graphname{
				state0 [label="{state 0|-|-|state0_in}" shape=Mrecord];
				state1 [label="{state 1|state1_entering|state1_leaving|state1_in}" shape=Mrecord];
				state2 [label="{state 2|state2_entering|-|-}" shape=Mrecord];
                state0 -> state1 [label="transition0"]
                state0 -> state2  [label="transition1"]
                state1 -> state2 [label="transition2"];
}

*/


/*******************************************************/
/* Main                                                */
/*******************************************************/
int main(void)
{
	int ret_run = 0;
	vssm_timer_init(&g_tm);

	if (vssm_init(&g_sm) == VSSM_SM_OK)
	{
		// Run state machine until it ends

		do
		{
			sleep(1); // avoid flooding :)
			ret_run = vssm_run(&g_sm);
		}
		while (ret_run == VSSM_SM_OK);

		printf("** state machine ended with code %d at state %d trans %d\n", ret_run, g_sm.current_state,
				g_sm.transition);

		// Test: run it again without reset
		ret_run = vssm_run(&g_sm);
	}
	else
	{
		printf("ERROR during sm initialization");
	}

	return (0);
}
