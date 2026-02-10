/*
 * vssm.c
 *
 *  Created on: 18 mai 2016
 *      Author: xbc

Very Simple State Machine library, aimed at microcontrollers such as arduino.

This type of state machine is run when the caller wants, at a given frequency -or not-.
The 'state machine' calls the current state function "in",
then calls current state transitions until the end of the transition list, or until a transition is true.

When a transition is true,
- the current state "leaving" function is called
- the current state is changed to the one corresponding to the transition.
- the new state "entering" function is called.

When the "ending state" is reached, the state machine is considered to have ended, and should be resetted (reinitialized) to be started again.

The vssm_run() function should be called at a given frequency, or somewhere in the main loop() in the case of an arduino.

This state machine is not event driven. It polls the conditions (by running so-called transition functions), and runs the state functions

A state machine is defined by
- a sm structure
- an array of states that is added to the sm structure (see code example)

A state is made of 3 state functions, and transition functions (max is defined by VSSM_MAX_TRANS_PER_STATE):
- entering, leaving, and run functions. run function is called every time the sm is run until a state change occurs.
- a list of transition functions, and for each transition, the state to switch to in case the transition is "true"

A transition is a function <TBD>

Resetting sm is done by calling vssm_init() again.

If vssm_run returns an error code, the last state and transitions are available in sm struct members "current_state" and "transition"

Timers: vssm do not implements timers, but simple polled timers are available in the vssm_timers.h lib
See code example.

Final notes:
I made vssm trying to keep it as simple as possible, hence the lack of functions to build the state machine (it is build
by setting structures elements at compilation).
For the same reason, things like timers are left out of the state machine functions (but were tested using the vssm_timer functions)


 TODO:
 * Mandatory:
 ~ allow something like "state machine failed at state X". Could be done by having functions (both state and transitions) returning something like 0= no error, 1= trans change (transitions only) or 2 = error
 -> partially done: transition functions can return an error, and if that occurs, the sm is stopped.
 - not yet done for state functions.
 ~ add checks on state indexes
 -> partially done: done in runtime (vssm_run()), not done in vssm_init() ... but not really needed in this case

 * Optional
 - use portable fixed width integers from C99 standard
     int8_t: signed 8-bit
    uint8_t: unsigned 8-bit
    int16_t: signed 16-bit
    uint16_t: unsigned 16-bit
    int32_t: signed 32-bit
    uint32_t: unsigned 32-bit
    int64_t: signed 64-bit
    uint64_t: unsigned 64-bit

 - some sort of data structure that could allow states to share data ? Will do this if i see at least one use case.
 - a callback called during the _init(), to initialize hardware for example? In this case, a specific reset() functions (that do not call the init callback again) should be added.
 - use const everywhere applicable ?
 - log: ... well ...
 - should vssm_run() function  return something if state change occured ? Defeat the "very simple" in vssm ...
 - maybe a method to query the current state ? Defeat the "very simple" of vssm ...
 - should the states and transition functions be able to read/write the state machine structure ? It would allow state stopping the sm from the inside,
    and state querying which state the sm is in when the function is called ... But i cannot yet see a real use for this, and again, would'nt it break the KISS principle ?
    Furthermore, the state functions could stop the state machine by returning a specific code:
 - allow state functions to return a specific code aiming at stopping state machine - but not in error?
 - should the sm loop continue looping in vssm_run() until no state change is detected, or one state at a time (the later is what is actually implemented) ?
 - in the current implementation, the "running" and "leaving" methods of the last state (end state) are never called (only the "entering").
   cannot decide what is the right thing to do. In the KISS principle, i'd keep things as they are ... ?
 - c++ version, just for the sake of curiosity ? (this would allow implementing easily the lookup of the sm by states and transitions, allowing each state or transition to

NOTES AND QUESTIONMENTS:
- should we return a different error code depending on the entering, in, or leaving function in which the error occurred ?
- currently, state run function is always executed when sm runs. Not sure if it is right (well, yes it is).

NOT DONE
 - a method to restart the sm
 -> currently, calling init again is enough. If i add the init callback, then a real reset may prove to be useful
 - a method to get the last state and the last transition run (in case of an error)?
 ->As i'm using C, sm internals are freely available. That's enough for now.
 - sub state machines ? how ? global variable, state_machine_run (submachine) called in state' run, and that's all ? Fits the KISS principle


DONE:
 OK: timers: how to do that ?
            what if two transitions in the same state have two different timers ?
            what if we want timer values to be settable by user ?
            timers are very dependant on the final application, and the os/hw it's running on ... What if i want to use arduino or posix ?
	-> currently trying with the simple polled timers used in my 1st roborgne attempt. Simple timers for simple state machines, that's a good match.
	-> The simple polled timers works well and are not too ugly. They're currently left outside the sm, as it makes things even simpler (but force the states functions and transitions to make use of a global timer instance ... Well, you can't get everything for free, can't you ?
 ok tidy return codes a bit.
   ok (could be enhanced) document using the defines names and not actual values
   ok: use different codes for everything

*/

#define vssm_dbg_printf(format, args...) fprintf (stderr, format , ##args)
#define vssm_err_printf(format, args...) fprintf (stderr, format , ##args)


#include "vssm.h"


//#define vssm_dbg_print


/* methods implementation */
int vssm_init(t_vssm_state_machine * sm)
{
	sm->current_state = VSSM_ENTRY_STATE;

	if (sm->end_state > sm->states_count)
	{
		vssm_err_printf("ERROR: end state index out of range");
		return (VSSM_SM_ERROR);
	}

	vssm_dbg_printf("DBG: starting at state %d\n", sm->current_state);
	vssm_dbg_printf("DBG: stopping at state %d\n", sm->end_state);

	return (VSSM_SM_OK);
	// TODO: count the number of states and transitions in array and set these counts where applicable ?
}

int vssm_reset (t_vssm_state_machine * sm)
{
	return vssm_init(sm);
}

int vssm_run(t_vssm_state_machine * sm)
{
	/* Run transitions evaluation */
	int next_state = -1;
	int ret_transition = VSSM_TRANSITION_FALSE;
	int ret_state = VSSM_STATE_ERROR;
	sm->transition = VSSM_NO_TRANSITION_EXECUTED;

	vssm_dbg_printf ("DBG: SM: state %d/%d\n", sm->current_state, sm->states_count-1);

	/* check if state index is in bounds, bailout otherwise */
	if ( (sm->current_state) > (sm->states_count))
	{
		vssm_err_printf("ERROR: current state index out of range");
		return (VSSM_SM_ERROR);
	}

	/* Invoke state's run method, if any */
	if (sm->p_states[sm->current_state].p_in_state != NULL)
	{
		ret_state = sm->p_states[sm->current_state].p_in_state();
		// TODO: return here if an error occurred in the function
	}

	sm->transition = 0; // Start at 1st transition

	/* Loop in the transitions of the current state until a null transition is found, or until a transition return true */
	while (sm->p_states[sm->current_state].transitions[sm->transition].p_transition != NULL)
	{
		//vssm_dbg_printf("DBG: invoking transition %d for state %d\n", transition_idx, sm->current_state);

		/* invoke transition */
		ret_transition = sm->p_states[sm->current_state].transitions[sm->transition].p_transition();

		if ( ret_transition == VSSM_TRANSITION_TRUE)
		{
			vssm_dbg_printf ("DBG: ## STATE CHANGE ##\n");
			/* a transition returned true, do the state change */

			/* invoke 'leaving' method of the current state */
			if (sm->p_states[sm->current_state].p_leaving_state != NULL)
			{
				ret_state = sm->p_states[sm->current_state].p_leaving_state();
				// TODO: return here if an error occurred in the function
			}

			/* change state */
			next_state = sm->p_states[sm->current_state].transitions[sm->transition].next_state;

			/* check if state is in bounds, bailout otherwise */
			if (sm->current_state >= sm->states_count)
			{
				vssm_err_printf("ERROR: state %d trans %d: next state index (%d) out of range\n", sm->current_state, sm->transition, next_state);
				return (VSSM_SM_ERROR); // Not convinced that this error code is right, as it is the same as the one used when a transition returns an error. May be later...
			}

			/* state index seems ok, go on */
			sm->current_state = next_state;

			/* invoke 'entering state' method of the new state */
			if (sm->p_states[sm->current_state].p_entering_state != NULL)
			{
				ret_state = sm->p_states[sm->current_state].p_entering_state();
				// TODO: return here if an error occurred in the function
			}

			/* now return, as we changed state */
			return (VSSM_SM_OK); // TODO?: should we return a different code when current state changed ?
		}
		else
		{
			if ( ret_transition == VSSM_TRANSITION_ERROR)
			{
				return (VSSM_TRANSITION_ERROR); // error
			}
			else
			{
				/* Go to next transition ...*/
				sm->transition++;
			}
		}
	}

	/* Check if the ending state is reached */
	if (sm->current_state == sm->end_state)
	{
		vssm_dbg_printf("DBG: sm reached end\n");
		return (VSSM_SM_END); // State machine ended without error
	}

	return (VSSM_SM_OK); // Nothing happened ....
}

/****************************************************************************************/
/* Examples */
// TODO: copy example here
#ifdef _VSSM_EXAMPLE_1

#endif // _VSSM_EXAMPLE_1

