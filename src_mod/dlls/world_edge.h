//=============================================================================//
//
// Purpose: Keeps queries to the engine's spatial partition away from the edge of the world.
//
// With the 2006 engine, a spatial partition query takes about 40 ms whenever its box straddles one of the six planes at
// +/-MAX_COORD_FLOAT, however few entities are inside it (timed on a trigger_hurt and on a prop_dynamic on their own:
// every one of their entity lists took 39-56 ms with 1 to 4 entities in the box).  A box completely inside the world, or
// completely outside it, costs nothing.  The train cars in d1_canals_01 come and go through the edge of the world, and
// their children (prop_dynamic models, trigger_hurt) straddle it for a while: every query made for them while they do
// stalls the whole tick.
//
// Include this after cbase.h.
//
//=============================================================================//

#ifndef WORLD_EDGE_H
#define WORLD_EDGE_H
#ifdef _WIN32
#pragma once
#endif

#include "worldsize.h"

// sv_worldedge_guard (physics_main.cpp): on by default.  With it off nothing below changes anything, which shows the stall again.
extern ConVar sv_worldedge_guard;

// How close (in units) a box may come to the edge of the world before it counts as straddling it.  The engine pads the
// boxes it is given a little (a box 0.5 units outside the edge was still slow, one 7.5 units outside was not), so a
// box close to the edge but not across it can still end up across it inside the engine.
#define WORLD_EDGE_MARGIN	16.0f

// True if the box is across, or closer than WORLD_EDGE_MARGIN to, any of the six planes at +/-MAX_COORD_FLOAT.
inline bool UTIL_BoxNearWorldEdge( const Vector &vecMins, const Vector &vecMaxs )
{
	if ( !sv_worldedge_guard.GetBool() )
		return false;

	for ( int i = 0; i < 3; ++i )
	{
		if ( vecMins[i] - WORLD_EDGE_MARGIN < MIN_COORD_FLOAT && vecMaxs[i] + WORLD_EDGE_MARGIN > MIN_COORD_FLOAT )
			return true;

		if ( vecMins[i] - WORLD_EDGE_MARGIN < MAX_COORD_FLOAT && vecMaxs[i] + WORLD_EDGE_MARGIN > MAX_COORD_FLOAT )
			return true;
	}

	return false;
}

// Trims a box that is near the edge of the world (see UTIL_BoxNearWorldEdge) so that it lies WORLD_EDGE_MARGIN inside it.
// Returns false, and leaves the box alone, if nothing of the box is left inside the world.  A box that is not near the
// edge is left alone and true is returned.
inline bool UTIL_TrimBoxToWorld( Vector &vecMins, Vector &vecMaxs )
{
	if ( !sv_worldedge_guard.GetBool() )
		return true;

	Vector vecTrimMins = vecMins;
	Vector vecTrimMaxs = vecMaxs;

	for ( int i = 0; i < 3; ++i )
	{
		bool bTrimmed = false;

		if ( vecTrimMins[i] - WORLD_EDGE_MARGIN < MIN_COORD_FLOAT && vecTrimMaxs[i] + WORLD_EDGE_MARGIN > MIN_COORD_FLOAT )
		{
			vecTrimMins[i] = max( vecTrimMins[i], MIN_COORD_FLOAT + WORLD_EDGE_MARGIN );
			bTrimmed = true;
		}

		if ( vecTrimMins[i] - WORLD_EDGE_MARGIN < MAX_COORD_FLOAT && vecTrimMaxs[i] + WORLD_EDGE_MARGIN > MAX_COORD_FLOAT )
		{
			vecTrimMaxs[i] = min( vecTrimMaxs[i], MAX_COORD_FLOAT - WORLD_EDGE_MARGIN );
			bTrimmed = true;
		}

		// Nothing of the box is left inside the world
		if ( bTrimmed && vecTrimMins[i] > vecTrimMaxs[i] )
			return false;
	}

	vecMins = vecTrimMins;
	vecMaxs = vecTrimMaxs;
	return true;
}

#endif // WORLD_EDGE_H
