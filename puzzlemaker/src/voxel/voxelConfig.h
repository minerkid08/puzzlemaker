#pragma once

#include "voxel/tile.h"
typedef struct
{
	const char* nodraw;
	const char* backstage;

	int noportalCount;
	int portalCount;
	int portalBit;
	Tile* tiles;
	Tile* miniPortalTile;
	Tile* miniNoportalTile;
} VoxelConfig;

extern VoxelConfig* voxelConfig;
