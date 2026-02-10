/*
 * vssm.h
 *
 *  Created on: 18 mai 2016
 *      Author: xbourvel
 */

#ifndef VSSM_H_
#define VSSM_H_

#include <stdio.h>
#include <stdlib.h>

/****************************************************/
#define VSSM_NUM(a) (sizeof(a) / sizeof(*a))

/****************************************************/
/* Basic constants */
#define VSSM_ENTRY_STATE (0)
#define VSSM_MAX_TRANS_PER_STATE 10

#define VSSM_NO_TRANSITION_EXECUTED -1

/* return codes */
#define VSSM_TRANSITION_FALSE 0 // Transition evaluation function executed successfully, but conditions not met
#define VSSM_TRANSITION_TRUE 1 // Transition evaluation function executed successfully and conditions are met. A state change should occur.
#define VSSM_TRANSITION_ERROR 2 // Transition function executed, but the function detected an error. SM will abort.
#define VSSM_STATE_OK 3 // State function (entering, in, or leaving) executed successfully.
#define VSSM_STATE_ERROR 4 // State function (entering, in, or leaving)
#define VSSM_SM_END 5 // State machine reached "end" state.
#define VSSM_SM_OK 6 // State machine executed successfully, and not reached end (this means that more calls to vssm_run() should be made)
#define VSSM_SM_ERROR 7 // an state machine error occurred (probably an index out-of-range)

/* Internal types */
typedef int t_vssm_state_index;
typedef int t_vssm_transition_index;

/* transition */
typedef int (*t_vssm_transition_function)(void); // returns VSSM_TRANSITION_TRUE if conditions are met, VSSM_TRANSITION_FALSE if not, and VSSM_TRANSITION_ERROR is a fatal error is detected while running the function.

typedef struct _t_vssm_transition
{
	t_vssm_transition_function p_transition; // Pointer to a function that is called to evaluated the transition. May be NULL.
	t_vssm_state_index next_state;
} t_vssm_transition;


/* Definition of vssm functions types */
typedef int (*t_vssm_state_function)(void);

/* Definition of a vssm state */
typedef struct _t_vssm_state
{
	/* callbacks to functions called when state change */
	t_vssm_state_function p_entering_state; // Pointer to a function that is called when entering in state. May be NULL.
	t_vssm_state_function p_leaving_state; // Pointer to a function that is called when leaving state. May be NULL.
	t_vssm_state_function p_in_state; // Pointer to a function that is called each time state machine is evaluated. May be NULL.

	/* List of transitions. If one of these transition returns true, then a state change occurs */
	t_vssm_transition transitions[VSSM_MAX_TRANS_PER_STATE]; // array of transitions
	int transitions_count; // number of transitions in array

} t_vssm_state;

/* state machine */
typedef struct _t_vssm_state_machine
{
	t_vssm_state * p_states; // pointer to an array of states
	int states_count; // number of states in array

	t_vssm_state_index entry_state;
	t_vssm_state_index end_state; // Last state: when entering this state, the sm stops.
	t_vssm_state_index current_state; // current state (...)
	t_vssm_transition_index transition; // index of the last tested transition for the current state

} t_vssm_state_machine;

/* Public methods */
/* Initialize (or re-initialize) the state machine */
int vssm_init(t_vssm_state_machine * sm); // Returns 1 on error, 0 on success
/* Run the state machine */
int vssm_run(t_vssm_state_machine * sm); // Returns VSSM_OK on success, VSSM_END on successful end of SM, or one of the error codes depending on the error reason

#endif /* VSSM_H_ */
