#include "cglm/mat4.h"
#include "cglm/types.h"
#include "renderer/renderer.h"
#include "selection.h"
#include "utils.h"
#include "voxel/voxel.h"
#include "voxel/voxelConfig.h"
#include <cglm/cglm.h>

static Texture t = {.scale = {1, 1}, .alignment = TEX_ALIGNMENT_FIT};
static Texture t2 = {.scale = {0.5, 0.5}, .alignment = TEX_ALIGNMENT_FIT};

static char portabilityCheck(Voxel* a, Voxel* b, int dir)
{
	if (a->subVoxels || b->subVoxels)
		return 1;

	if (a->portalability[dir].rendered)
		return 1;
	if (b->faces & (1 << dir))
		return a->portalability[dir].portal != b->portalability[dir].portal;
	return 1;
}

static void scanX(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir)
{
	int maxTile = max(tile[0], tile[1]);
	ivec2 tileNorm = {0, 0};
	if (tile[0] > 0)
		tileNorm[0] = 1;
	if (tile[1] > 0)
		tileNorm[1] = 1;
	while (1)
	{
		int x2 = x + *width;
		if (x2 >= MAP_SIZE)
			return;
		for (int i = 0; i < maxTile; i++)
		{
			Voxel* v2 = getVoxel(x2, y + i * tileNorm[0], z + i * tileNorm[1]);
			if (portabilityCheck(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

static void scanY(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir)
{
	int maxTile = max(tile[0], tile[1]);
	ivec2 tileNorm = {0, 0};
	if (tile[0] > 0)
		tileNorm[0] = 1;
	if (tile[1] > 0)
		tileNorm[1] = 1;
	while (1)
	{
		int y2 = y + *width;
		if (y2 >= MAP_SIZE)
			return;
		for (int i = 0; i < maxTile; i++)
		{
			Voxel* v2 = getVoxel(x + i * tileNorm[0], y2, z + i * tileNorm[1]);
			if (portabilityCheck(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

static void scanZ(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir)
{
	int maxTile = max(tile[0], tile[1]);
	ivec2 tileNorm = {0, 0};
	if (tile[0] > 0)
		tileNorm[0] = 1;
	if (tile[1] > 0)
		tileNorm[1] = 1;
	while (1)
	{
		int z2 = z + *width;
		if (z2 >= MAP_SIZE)
			return;
		for (int i = 0; i < maxTile; i++)
		{
			Voxel* v2 = getVoxel(x + i * tileNorm[0], y + i * tileNorm[1], z2);
			if (portabilityCheck(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

static Texture* getTexture(unsigned char portal)
{
	Tile* tile = &voxelConfig->tiles[portal];
	t.tex = tile->editorTexture;
	t.scale[0] = 1 / tile->tileWidth;
	t.scale[1] = 1 / tile->tileHeight;

	return &t;
}

static Texture* getSubTexture(unsigned char portal)
{
	if (portal & voxelConfig->portalBit)
		t2.tex = voxelConfig->miniPortalTile->editorTexture;
	else
		t2.tex = voxelConfig->miniNoportalTile->editorTexture;
	return &t2;
}

static inline char isSelected(int x, int y, int z, char dir)
{
	if (selection.type != SELECTION_VOXEL)
		return 0;
	ivec3 pos = {x, y, z};
	if (dir == selection.voxelDir || selection.voxelDir == DIR_NONE)
		return pointInRange(pos, selection.voxelPos, selection.voxel2Pos);
	return 0;
}

void drawSubVoxels(int x, int y, int z, Voxel* voxel)
{
	vec2 size = {0.5, 0.5};
	vec4 tint = {1, 1, 1, 1};
	for (int i = 0; i < 8; i++)
	{
		if ((voxel->subVoxels & (1 << i)) == 0)
		{
			float xoff = (i & 1) ? 0.5f : 0.0f;
			float yoff = (i & 2) ? 0.5f : 0.0f;
			float zoff = (i & 4) ? 0.5f : 0.0f;
			vec3 start = {x + xoff, y + yoff, z + zoff};
			vec3 end = {x + 0.5f + xoff, y + 0.5f + yoff, z + 0.5f + zoff};

			float x2 = x + xoff;
			float y2 = y + yoff;
			float z2 = z + zoff;
			float x3 = x + xoff + 0.5f;
			float y3 = y + yoff + 0.5f;
			float z3 = z + zoff + 0.5f;

			if (xoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_X))
				{
					if (isSelected(x + 1, y, z, DIR_POS_X))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x + 1, y2, z2};
					genVerts(DIR_POS_X, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_POS_X].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}

			if (xoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_X))
				{
					if (isSelected(x - 1, y, z, DIR_NEG_X))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x, y2, z2};
					genVerts(DIR_NEG_X, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_NEG_X].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}
			if (yoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_Y))
				{
					if (isSelected(x, y + 1, z, DIR_POS_Y))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x2, y + 1, z2};
					genVerts(DIR_POS_Y, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_POS_Y].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}

			if (yoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_Y))
				{
					if (isSelected(x, y - 1, z, DIR_NEG_Y))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x2, y, z2};
					genVerts(DIR_NEG_Y, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_NEG_Y].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}

			if (zoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_Z))
				{
					if (isSelected(x, y, z + 1, DIR_POS_Z))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x2, y2, z + 1};
					genVerts(DIR_POS_Z, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_POS_Z].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}
			if (zoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_Z))
				{
					if (isSelected(x, y, z - 1, DIR_NEG_Z))
					{
						tint[0] = 0;
						tint[2] = 0;
					}
					vec3 verts[4];
					vec3 start = {x2, y2, z};
					genVerts(DIR_NEG_Z, start, size, verts);
					Texture* tex = getSubTexture(voxel->portalability[DIR_NEG_Z].portal);
					drawRectTint(verts, tint, tex);
					tint[0] = 1;
					tint[2] = 1;
				}
			}
		}
	}
}

void drawFace(Voxel* voxel, int x, int y, int z, int dir)
{
	if (dir == DIR_POS_X || dir == DIR_NEG_X)
	{
		int height = 1;
		ivec2 tile = {1, 0};
		scanY(voxel, x, y, z, &height, tile, dir);

		int length = 1;
		tile[0] = 0;
		tile[1] = height;
		scanZ(voxel, x, y, z, &length, tile, dir);
		for (int z2 = 0; z2 < length; z2++)
		{
			for (int y2 = 0; y2 < height; y2++)
			{
				getVoxel(x, y + y2, z + z2)->portalability[dir].rendered = 1;

				vec3 verts[4];
				vec2 size = {1, 1};
				vec3 start = {x, y + y2, z + z2};
				vec4 tint = {1, 1, 1, 1};
				ivec3* offset = &dirs[dir];
				if (isSelected(start[0] + (*offset)[0], start[1] + (*offset)[1], start[2] + (*offset)[2], dir))
				{
					tint[0] = 0;
					tint[2] = 0;
				}
				if (dir == DIR_POS_X)
					start[0]++;

				Tile* tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
				t.tex = tile->editorTexture;

				t.scale[1] = 1 / tile->tileHeight;
				t.offset[1] = y2 / tile->tileHeight;
				if (dir == DIR_NEG_X)
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = z2 / tile->tileWidth;
				}
				else
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = (tile->tileWidth - z2 - 1) / tile->tileWidth;
				}

				genVerts(dir, start, size, verts);
				drawRectTint(verts, tint, &t);
			}
		}
	}

	if (dir == DIR_POS_Z || dir == DIR_NEG_Z)
	{
		int height = 1;
		ivec2 tile = {0, 1};
		scanY(voxel, x, y, z, &height, tile, dir);

		int length = 1;
		tile[0] = height;
		tile[1] = 0;
		scanX(voxel, x, y, z, &length, tile, dir);
		for (int x2 = 0; x2 < length; x2++)
		{
			for (int y2 = 0; y2 < height; y2++)
			{
				getVoxel(x + x2, y + y2, z)->portalability[dir].rendered = 1;

				vec3 verts[4];
				vec2 size = {1, 1};
				vec3 start = {x + x2, y + y2, z};
				vec4 tint = {1, 1, 1, 1};
				ivec3* offset = &dirs[dir];
				if (isSelected(start[0] + (*offset)[0], start[1] + (*offset)[1], start[2] + (*offset)[2], dir))
				{
					tint[0] = 0;
					tint[2] = 0;
				}
				if (dir == DIR_POS_Z)
					start[2]++;

				Tile* tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
				t.tex = tile->editorTexture;
				t.scale[1] = 1 / tile->tileHeight;
				t.offset[1] = y2 / tile->tileHeight;
				if (dir == DIR_POS_Z)
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = x2 / tile->tileWidth;
				}
				else
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = (tile->tileWidth - x2 - 1) / tile->tileWidth;
				}

				genVerts(dir, start, size, verts);
				drawRectTint(verts, tint, &t);
			}
		}
	}

	if (dir == DIR_POS_Y || dir == DIR_NEG_Y)
	{
		int width = 1;
		ivec2 tile = {1, 0};
		scanX(voxel, x, y, z, &width, tile, dir);

		int length = 1;
		tile[0] = width;
		tile[1] = 0;
		scanZ(voxel, x, y, z, &length, tile, dir);
		for (int z2 = 0; z2 < length; z2++)
		{
			for (int x2 = 0; x2 < width; x2++)
			{
				getVoxel(x + x2, y, z + z2)->portalability[dir].rendered = 1;

				vec3 verts[4];
				vec2 size = {1, 1};
				vec3 start = {x + x2, y, z + z2};
				vec4 tint = {1, 1, 1, 1};
				ivec3* offset = &dirs[dir];
				if (isSelected(start[0] + (*offset)[0], start[1] + (*offset)[1], start[2] + (*offset)[2], dir))
				{
					tint[0] = 0;
					tint[2] = 0;
				}
				if (dir == DIR_POS_Y)
					start[1]++;

				Tile* tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
				t.tex = tile->editorTexture;
				t.scale[1] = 1 / tile->tileHeight;
				t.offset[1] = z2 / tile->tileHeight;
				if (dir == DIR_NEG_Y)
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = x2 / tile->tileWidth;
				}
				else
				{
					t.scale[0] = 1 / tile->tileWidth;
					t.offset[0] = (tile->tileWidth - x2 - 1) / tile->tileWidth;
				}

				genVerts(dir, start, size, verts);
				drawRectTint(verts, tint, &t);
			}
		}
	}
}

void drawVoxels()
{
	mat4 transform;
	glm_mat4_identity(transform);
	setTransform(transform);
	vec2 size = {1, 1};

	for (int z = mapReigonStart[2]; z < mapReigonEnd[2]; z++)
	{
		for (int y = mapReigonStart[1]; y < mapReigonEnd[1]; y++)
		{
			for (int x = mapReigonStart[0]; x < mapReigonEnd[0]; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				for (int i = 0; i < 6; i++)
					voxel->portalability[i].rendered = 0;
			}
		}
	}

	for (int y = mapReigonStart[1]; y < mapReigonEnd[1]; y++)
	{
		for (int z = mapReigonStart[2]; z < mapReigonEnd[2]; z++)
		{
			for (int x = mapReigonStart[0]; x < mapReigonEnd[0]; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				if (voxel->solid)
				{
					ivec3 pos = {x, y, z};

					if (voxel->subVoxels)
					{
						drawSubVoxels(x, y, z, voxel);
						continue;
					}

					if (voxel->faces & (1 << DIR_POS_Z) && voxel->portalability[DIR_POS_Z].rendered == 0)
						drawFace(voxel, x, y, z, DIR_POS_Z);

					if (voxel->faces & (1 << DIR_NEG_Z) && voxel->portalability[DIR_NEG_Z].rendered == 0)
						drawFace(voxel, x, y, z, DIR_NEG_Z);

					if (voxel->faces & (1 << DIR_POS_X) && voxel->portalability[DIR_POS_X].rendered == 0)
						drawFace(voxel, x, y, z, DIR_POS_X);

					if (voxel->faces & (1 << DIR_NEG_X) && voxel->portalability[DIR_NEG_X].rendered == 0)
						drawFace(voxel, x, y, z, DIR_NEG_X);

					if (voxel->faces & (1 << DIR_POS_Y) && voxel->portalability[DIR_POS_Y].rendered == 0)
						drawFace(voxel, x, y, z, DIR_POS_Y);

					if (voxel->faces & (1 << DIR_NEG_Y) && voxel->portalability[DIR_NEG_Y].rendered == 0)
						drawFace(voxel, x, y, z, DIR_NEG_Y);
				}
			}
		}
	}
}
