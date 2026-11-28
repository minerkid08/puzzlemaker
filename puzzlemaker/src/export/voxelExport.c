#include "dynList.h"
#include "export/brush.h"
#include "export/export.h"
#include "item/item.h"
#include "renderer/texture.h"
#include "utils.h"
#include "voxel/itemIntersection.h"
#include "voxel/voxel.h"
#include "voxel/voxelConfig.h"
#include <string.h>

#define SIDE_BACKSTAGE 0x7F
#define SIDE_GENVOXEL 0x3F

typedef struct
{
	ivec3 pos;
	ivec2 size;
	int dir;
	Tile* tile;
} Face;

Face* faces = 0;

const char* getMat(Voxel* voxel, int dir, char forceMini)
{
	Tile* tile;
	if (voxel->portalability[dir].portal & voxelConfig->portalBit)
		tile = voxelConfig->miniPortalTile;
	else
		tile = voxelConfig->miniNoportalTile;

	if (dir == DIR_POS_Y)
		return tile->floorTexture;
	if (dir == DIR_NEG_Y)
		return tile->ceilingTexture;
	return tile->wallTexture;
}

void exportVoxel(Voxel* voxel, ivec3 pos, ivec3 size)
{
	vec3 start = {pos[0], pos[1], pos[2]};
	vec3 end = {pos[0] + 1, pos[1] + 1, pos[2] + 1};
	if (size)
	{
		end[0] = pos[0] + size[0];
		end[1] = pos[1] + size[1];
		end[2] = pos[2] + size[2];
	}
	Brush* brush = exportCreateBrush(start, end);

	for (int i = 0; i < 6; i++)
	{
		Side* side = &brush->sides[i];
		side->material = voxelConfig->nodraw;
		if (voxel->faces & (1 << i))
		{
			if (voxel->portalability[i].portal == SIDE_BACKSTAGE)
				side->material = voxelConfig->backstage;
		}
	}
}

char portabilityCheck(Voxel* a, Voxel* b, int dir)
{
	if (a->subVoxels || b->subVoxels)
		return 1;
	if (a->faces != b->faces)
		return 1;

	char out = 0;
	if (a->faces & (1 << DIR_POS_X))
		out |= (a->portalability[DIR_POS_X].portal != b->portalability[DIR_POS_X].portal);
	if (a->faces & (1 << DIR_NEG_X))
		out |= (a->portalability[DIR_NEG_X].portal != b->portalability[DIR_NEG_X].portal);
	if (a->faces & (1 << DIR_POS_Y))
		out |= (a->portalability[DIR_POS_Y].portal != b->portalability[DIR_POS_Y].portal);
	if (a->faces & (1 << DIR_NEG_Y))
		out |= (a->portalability[DIR_NEG_Y].portal != b->portalability[DIR_NEG_Y].portal);
	if (a->faces & (1 << DIR_POS_Z))
		out |= (a->portalability[DIR_POS_Z].portal != b->portalability[DIR_POS_Z].portal);
	if (a->faces & (1 << DIR_NEG_Z))
		out |= (a->portalability[DIR_NEG_Z].portal != b->portalability[DIR_NEG_Z].portal);
	return out;
}

static char portabilityCheck2(Voxel* a, Voxel* b, int dir)
{
	if (a->subVoxels || b->subVoxels)
		return 1;

	if (a->portalability[dir].rendered)
		return 1;
	if (b->faces & (1 << dir))
		return a->portalability[dir].portal != b->portalability[dir].portal;
	return 1;
}

char getVoxelDir(Voxel* v)
{
	char isX = 1;
	char isY = 1;
	char isZ = 1;
	if (v->faces & (1 << DIR_POS_X) || v->faces & (1 << DIR_NEG_X))
		isX = 0;
	if (v->faces & (1 << DIR_POS_Y) || v->faces & (1 << DIR_NEG_Y))
		isY = 0;
	if (v->faces & (1 << DIR_POS_Z) || v->faces & (1 << DIR_NEG_Z))
		isZ = 0;
	if (!isX && isY && isZ)
		return DIR_POS_X;
	if (isX && !isY && isZ)
		return DIR_POS_Y;
	if (isX && isY && !isZ)
		return DIR_POS_Z;
	return -1;
}

static void scanX(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir,
				  char (*check)(Voxel* a, Voxel* b, int dir))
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
			if (check(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

static void scanY(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir,
				  char (*check)(Voxel* a, Voxel* b, int dir))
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
			if (check(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

static void scanZ(Voxel* voxel, int x, int y, int z, int* width, ivec2 tile, int dir,
				  char (*check)(Voxel* a, Voxel* b, int dir))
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
			if (check(voxel, v2, dir))
				return;
		}
		(*width)++;
	}
}

char itemIntersectsVoxel(Item* item, vec3 pos, float size);

void checkSubVoxel(Item* item, vec3 pos, float xoff, float yoff, float zoff, Voxel* voxel, char genMissingVoxels)
{
	vec3 newPos = {pos[0] + xoff / 2.0f, pos[1] + yoff / 2.0f, pos[2] + zoff / 2.0f};
	if (itemIntersectsVoxel(item, newPos, 0.5))
	{
		if (genMissingVoxels)
		{
			if (xoff == 0 && !(voxel->faces & (1 << DIR_NEG_X)))
				voxel->portalability[DIR_NEG_X].portal = SIDE_GENVOXEL;
			if (xoff == 1 && !(voxel->faces & (1 << DIR_POS_X)))
				voxel->portalability[DIR_POS_X].portal = SIDE_GENVOXEL;
			if (yoff == 0 && !(voxel->faces & (1 << DIR_NEG_Y)))
				voxel->portalability[DIR_NEG_Y].portal = SIDE_GENVOXEL;
			if (yoff == 1 && !(voxel->faces & (1 << DIR_POS_Y)))
				voxel->portalability[DIR_POS_Y].portal = SIDE_GENVOXEL;
			if (zoff == 0 && !(voxel->faces & (1 << DIR_NEG_Z)))
				voxel->portalability[DIR_NEG_Z].portal = SIDE_GENVOXEL;
			if (zoff == 1 && !(voxel->faces & (1 << DIR_POS_Z)))
				voxel->portalability[DIR_POS_Z].portal = SIDE_GENVOXEL;
		}
		if (xoff == 0 && yoff == 0 && zoff == 0)
			voxel->subVoxels |= (1 << SUBVOXEL_xyz);
		if (xoff == 1 && yoff == 0 && zoff == 0)
			voxel->subVoxels |= (1 << SUBVOXEL_Xyz);
		if (xoff == 0 && yoff == 1 && zoff == 0)
			voxel->subVoxels |= (1 << SUBVOXEL_xYz);
		if (xoff == 1 && yoff == 1 && zoff == 0)
			voxel->subVoxels |= (1 << SUBVOXEL_XYz);
		if (xoff == 0 && yoff == 0 && zoff == 1)
			voxel->subVoxels |= (1 << SUBVOXEL_xyZ);
		if (xoff == 1 && yoff == 0 && zoff == 1)
			voxel->subVoxels |= (1 << SUBVOXEL_XyZ);
		if (xoff == 0 && yoff == 1 && zoff == 1)
			voxel->subVoxels |= (1 << SUBVOXEL_xYZ);
		if (xoff == 1 && yoff == 1 && zoff == 1)
			voxel->subVoxels |= (1 << SUBVOXEL_XYZ);

		/*
		if (xoff == 0 && !(voxel->faces & (1 << DIR_NEG_X)))
		{
			if (pos[0] - 1 >= 0)
			{
				Voxel* v2 = getVoxel(pos[0] - 1, pos[1], pos[2]);
				if (v2->faces)
					voxel->portalability[DIR_NEG_X] = 5;
			}
		}
		if (xoff == 1 && !(voxel->faces & (1 << DIR_POS_X)))
		{
			if (pos[0] + 1 < MAP_SIZE)
			{
				Voxel* v2 = getVoxel(pos[0] + 1, pos[1], pos[2]);
				if (v2->faces)
					voxel->portalability[DIR_POS_X] = 5;
			}
		}
		if (yoff == 0 && !(voxel->faces & (1 << DIR_NEG_Y)))
		{
			if (pos[1] - 1 >= 0)
			{
				Voxel* v2 = getVoxel(pos[0], pos[1] - 1, pos[2]);
				if (v2->faces)
					voxel->portalability[DIR_NEG_Y] = 5;
			}
		}
		if (yoff == 1 && !(voxel->faces & (1 << DIR_POS_Y)))
		{
			if (pos[1] + 1 < MAP_SIZE)
			{
				Voxel* v2 = getVoxel(pos[0], pos[1] + 1, pos[2]);
				if (v2->faces)
					voxel->portalability[DIR_POS_Y] = 5;
			}
		}
		if (zoff == 0 && !(voxel->faces & (1 << DIR_NEG_Z)))
		{
			if (pos[2] - 1 >= 0)
			{
				Voxel* v2 = getVoxel(pos[0], pos[1], pos[2] - 1);
				if (v2->faces)
					voxel->portalability[DIR_NEG_Z] = 5;
			}
		}
		if (zoff == 1 && !(voxel->faces & (1 << DIR_POS_Z)))
		{
			if (pos[2] + 1 < MAP_SIZE)
			{
				Voxel* v2 = getVoxel(pos[0], pos[1], pos[2] + 1);
				if (v2->faces)
					voxel->portalability[DIR_POS_Z] = 5;
			}
		}*/
	}
}
void exportSubVoxels(int x, int y, int z, Voxel* voxel)
{
	for (int i = 0; i < 8; i++)
	{
		if ((voxel->subVoxels & (1 << i)) == 0)
		{
			float xoff = (i & 1) ? 0.5f : 0.0f;
			float yoff = (i & 2) ? 0.5f : 0.0f;
			float zoff = (i & 4) ? 0.5f : 0.0f;
			vec3 start = {x + xoff, y + yoff, z + zoff};
			vec3 end = {x + 0.5f + xoff, y + 0.5f + yoff, z + 0.5f + zoff};
			Brush* brush = exportCreateBrush(start, end);
			for (int i = 0; i < 6; i++)
				brush->sides[i].material = voxelConfig->nodraw;

			if (xoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_X))
					brush->sides[DIR_NEG_X].material = getMat(voxel, DIR_NEG_X, 1);
				brush->sides[DIR_POS_X].material = voxelConfig->backstage;
			}

			if (xoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_X))
					brush->sides[DIR_POS_X].material = getMat(voxel, DIR_POS_X, 1);
				brush->sides[DIR_NEG_X].material = voxelConfig->backstage;
			}
			if (yoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_Y))
					brush->sides[DIR_NEG_Y].material = getMat(voxel, DIR_NEG_Y, 1);
				brush->sides[DIR_POS_Y].material = voxelConfig->backstage;
			}
			if (yoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_Y))
					brush->sides[DIR_POS_Y].material = getMat(voxel, DIR_POS_Y, 1);
				brush->sides[DIR_NEG_Y].material = voxelConfig->backstage;
			}
			if (zoff == 0.0f)
			{
				if (voxel->faces & (1 << DIR_NEG_Z))
					brush->sides[DIR_NEG_Z].material = getMat(voxel, DIR_NEG_Z, 1);
				brush->sides[DIR_POS_Z].material = voxelConfig->backstage;
			}
			if (zoff == 0.5f)
			{
				if (voxel->faces & (1 << DIR_POS_Z))
					brush->sides[DIR_POS_Z].material = getMat(voxel, DIR_POS_Z, 1);
				brush->sides[DIR_NEG_Z].material = voxelConfig->backstage;
			}
		}
	}
}

void generateFaces(char subVoxels)
{
	Item* items = getItemList();
	int len = dynList_size(items);

	for (int z = 0; z < MAP_SIZE; z++)
	{
		for (int y = 0; y < MAP_SIZE; y++)
		{
			for (int x = 0; x < MAP_SIZE; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				voxel->faces = 0;
				for (int i = 0; i < 6; i++)
					voxel->portalability[i].rendered = 0;
				if (subVoxels)
					voxel->subVoxels = 0;
				if (!voxel->solid)
					continue;

				if (z + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x, y, z + 1);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_POS_Z);
				}

				if (z - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x, y, z - 1);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_NEG_Z);
				}

				if (x + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x + 1, y, z);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_POS_X);
				}

				if (x - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x - 1, y, z);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_NEG_X);
				}

				if (y + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x, y + 1, z);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_POS_Y);
				}

				if (y - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x, y - 1, z);
					if (!v2->solid)
						voxel->faces |= (1 << DIR_NEG_Y);
				}

				if (voxel->faces && subVoxels)
				{
					vec3 pos = {x, y, z};
					for (int i = 0; i < len; i++)
					{
						Item* item = &items[i];
						if (item->def == 0)
							continue;
						if ((item->def->flags & ITEM_FLAGS_DELVOXELS) == 0)
							continue;
						if (itemIntersectsVoxel(item, pos, 1))
						{
							char genMissingVoxels = (item->def->flags & ITEM_FLAGS_GENVOXELS) > 0;
							checkSubVoxel(item, pos, 0, 0, 0, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 1, 0, 0, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 0, 1, 0, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 1, 1, 0, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 0, 0, 1, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 1, 0, 1, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 0, 1, 1, voxel, genMissingVoxels);
							checkSubVoxel(item, pos, 1, 1, 1, voxel, genMissingVoxels);
						}
					}
				}
			}
		}
	}
}

static Brush* getIntersectingBrush(vec3 start, vec3 size, int dir)
{
	OBB a;
	vec3 end;
	if (dir == DIR_POS_X)
		start[0] -= 0.05;
	if (dir == DIR_NEG_X)
		size[0] += 0.05;
	if (dir == DIR_POS_Y)
		start[1] -= 0.05;
	if (dir == DIR_NEG_Y)
		size[1] += 0.05;
	if (dir == DIR_POS_Z)
		start[2] -= 0.05;
	if (dir == DIR_NEG_Z)
		size[2] += 0.05;
	end[0] = start[0] + size[0];
	end[1] = start[1] + size[1];
	end[2] = start[2] + size[2];
	start[0] += 0.01;
	start[1] += 0.01;
	start[2] += 0.01;
	end[0] -= 0.01;
	end[1] -= 0.01;
	end[2] -= 0.01;

	genOBB(start, end, 0, 0, &a);

	Brush* brushes = getBrushArray();
	for (int i = 0; i < dynList_size(brushes); i++)
	{
		Brush* brush = &brushes[i];
		OBB b;
		genOBB(brush->bound1, brush->bound2, 0, 0, &b);

		if (getCollision(&a, &b))
			return brush;
	}
	return 0;
}

static void processFace(Voxel* voxel, int x, int y, int z, int dir)
{
	if (dir == DIR_POS_X || dir == DIR_NEG_X)
	{
		int height = 1;
		ivec2 tile = {1, 0};
		scanY(voxel, x, y, z, &height, tile, dir, portabilityCheck2);

		int length = 1;
		tile[0] = 0;
		tile[1] = height;
		scanZ(voxel, x, y, z, &length, tile, dir, portabilityCheck2);

		int l = dynList_size(faces);
		dynList_resize((void**)&faces, l + 1);
		Face* face = &faces[l];

		face->pos[0] = x;
		face->pos[1] = y;
		face->pos[2] = z;
		face->size[0] = length;
		face->size[1] = height;
		face->tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
		face->dir = dir;

		for (int z2 = 0; z2 < length; z2++)
		{
			for (int y2 = 0; y2 < height; y2++)
				getVoxel(x, y + y2, z + z2)->portalability[dir].rendered = 1;
		}
	}

	if (dir == DIR_POS_Z || dir == DIR_NEG_Z)
	{
		int height = 1;
		ivec2 tile = {0, 1};
		scanY(voxel, x, y, z, &height, tile, dir, portabilityCheck2);

		int length = 1;
		tile[0] = height;
		tile[1] = 0;
		scanX(voxel, x, y, z, &length, tile, dir, portabilityCheck2);

		int l = dynList_size(faces);
		dynList_resize((void**)&faces, l + 1);
		Face* face = &faces[l];

		face->pos[0] = x;
		face->pos[1] = y;
		face->pos[2] = z;
		face->size[0] = length;
		face->size[1] = height;
		face->tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
		face->dir = dir;

		for (int x2 = 0; x2 < length; x2++)
		{
			for (int y2 = 0; y2 < height; y2++)
				getVoxel(x + x2, y + y2, z)->portalability[dir].rendered = 1;
		}
	}

	if (dir == DIR_POS_Y || dir == DIR_NEG_Y)
	{
		int width = 1;
		ivec2 tile = {1, 0};
		scanX(voxel, x, y, z, &width, tile, dir, portabilityCheck2);

		int length = 1;
		tile[0] = width;
		tile[1] = 0;
		scanZ(voxel, x, y, z, &length, tile, dir, portabilityCheck2);

		int l = dynList_size(faces);
		dynList_resize((void**)&faces, l + 1);
		Face* face = &faces[l];

		face->pos[0] = x;
		face->pos[1] = y;
		face->pos[2] = z;
		face->size[0] = width;
		face->size[1] = length;
		face->tile = &voxelConfig->tiles[voxel->portalability[dir].portal];
		face->dir = dir;

		for (int z2 = 0; z2 < length; z2++)
		{
			for (int x2 = 0; x2 < width; x2++)
				getVoxel(x + x2, y, z + z2)->portalability[dir].rendered = 1;
		}
	}
}

static void exportFaces()
{
	for (int i = 0; i < dynList_size(faces); i++)
	{
		Face* face = &faces[i];
		int x = face->pos[0];
		int y = face->pos[1];
		int z = face->pos[2];
		if (face->tile->wallTexture[strlen(face->tile->wallTexture) - 1] == 'D')
			printf("new tile\n");
		if (face->dir == DIR_POS_X || face->dir == DIR_NEG_X)
		{
			for (int z2 = 0; z2 < face->size[0]; z2++)
			{
				for (int y2 = 0; y2 < face->size[1]; y2++)
				{
					vec3 size = {1, 1, 1};
					vec3 start = {x, y + y2, z + z2};
					ivec3* direction = &dirs[face->dir];
					size[0] = (*direction)[0] * -0.01;
					if (face->dir == DIR_POS_X)
						start[0]++;

					Brush* b = getIntersectingBrush(start, size, face->dir);
					if (b == 0)
					{
						writeMessagef("voxel brush is null for %d, %d, %d side %d\n", x, y, z, face->dir);
						return;
					}

					vec2 offset;

					offset[1] = y2 / face->tile->tileHeight;
					offset[0] = z2 / face->tile->tileWidth;

					Side* side = &b->sides[face->dir];
					if (side->material != face->tile->wallTexture)
					{
						side->material = face->tile->wallTexture;
						side->texWidth = face->tile->textureWidth;
						side->texHeight = face->tile->textureHeight;
						side->uoff = offset[0] * face->tile->textureWidth;
						side->voff = -offset[1] * face->tile->textureHeight;
						if (face->dir == DIR_NEG_X)
							side->alignment = TEX_ALIGNMENT_BOTTOM_LEFT;
						else
						{
							side->uoff = -offset[0] * face->tile->textureWidth;
							side->alignment = TEX_ALIGNMENT_BOTTOM_RIGHT;
						}

						float sizey = b->bound2[1] - b->bound1[1];
						float sizez = b->bound2[2] - b->bound1[2];
						float size2y = face->size[1] - y2;
						float size2z = face->size[0] - z2;

						if (sizey > size2y)
						{
							Brush* b2 = exportBrushSplit(b, 1, size2y);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}

						if (sizez > size2z)
						{
							Brush* b2 = exportBrushSplit(b, 2, size2z);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}
					}
				}
			}
		}

		if (face->dir == DIR_POS_Z || face->dir == DIR_NEG_Z)
		{
			for (int x2 = 0; x2 < face->size[0]; x2++)
			{
				for (int y2 = 0; y2 < face->size[1]; y2++)
				{
					vec3 size = {1, 1, 1};
					vec3 start = {x + x2, y + y2, z};
					ivec3* direction = &dirs[face->dir];
					size[2] = (*direction)[2] * -0.01;
					if (face->dir == DIR_POS_Z)
						start[2]++;

					Brush* b = getIntersectingBrush(start, size, face->dir);
					if (b == 0)
					{
						writeMessagef("voxel brush is null for %d, %d, %d side %d\n", x, y, z, face->dir);
						return;
					}

					vec2 offset;

					offset[0] = x2 / face->tile->tileWidth;
					offset[1] = y2 / face->tile->tileHeight;

					Side* side = &b->sides[face->dir];
					if (side->material != face->tile->wallTexture)
					{
						side->material = face->tile->wallTexture;
						side->texWidth = face->tile->textureWidth;
						side->texHeight = face->tile->textureHeight;
						side->uoff = offset[0] * face->tile->textureWidth;
						side->voff = offset[1] * face->tile->textureHeight;
						if (face->dir == DIR_NEG_Z)
							side->alignment = TEX_ALIGNMENT_BOTTOM_LEFT;
						else
						{
							side->uoff = -offset[0] * face->tile->textureWidth;
							side->alignment = TEX_ALIGNMENT_BOTTOM_RIGHT;
						}

						float sizey = b->bound2[1] - b->bound1[1];
						float sizex = b->bound2[0] - b->bound1[0];
						float size2y = face->size[1] - y2;
						float size2x = face->size[0] - x2;

						if (sizey > size2y)
						{
							Brush* b2 = exportBrushSplit(b, 1, size2y);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}

						if (sizex > size2x)
						{
							Brush* b2 = exportBrushSplit(b, 0, size2x);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}
					}
				}
			}
		}

		if (face->dir == DIR_POS_Y || face->dir == DIR_NEG_Y)
		{
			for (int z2 = 0; z2 < face->size[1]; z2++)
			{
				for (int x2 = 0; x2 < face->size[0]; x2++)
				{
					vec3 size = {1, 1, 1};
					vec3 start = {x + x2, y, z + z2};
					ivec3* direction = &dirs[face->dir];
					size[1] = (*direction)[1] * -0.01;
					if (face->dir == DIR_POS_Y)
						start[1]++;

					vec2 offset;

					offset[0] = x2 / face->tile->tileWidth;
					offset[1] = z2 / face->tile->tileHeight;

					Brush* b = getIntersectingBrush(start, size, face->dir);
					if (b == 0)
					{
						writeMessagef("voxel brush is null for %d, %d, %d side %d\n", x, y, z, face->dir);
						return;
					}

					const char* tex = 0;
					if (face->dir == DIR_NEG_Y)
						tex = face->tile->ceilingTexture;
					else
						tex = face->tile->floorTexture;
					Side* side = &b->sides[face->dir];
					if (side->material != tex)
					{
						side->material = tex;
						side->texWidth = face->tile->textureWidth;
						side->texHeight = face->tile->textureHeight;
						side->uoff = offset[0] * face->tile->textureWidth;
						side->voff = offset[1] * face->tile->textureHeight;
						if (face->dir == DIR_NEG_Y)
							side->alignment = TEX_ALIGNMENT_BOTTOM_LEFT;
						else
						{
							side->uoff = -offset[0] * face->tile->textureWidth;
							side->alignment = TEX_ALIGNMENT_BOTTOM_RIGHT;
						}

						float sizez = b->bound2[1] - b->bound1[1];
						float sizex = b->bound2[0] - b->bound1[0];
						float size2z = face->size[1] - z2;
						float size2x = face->size[0] - x2;

						if (sizez > size2z)
						{
							Brush* b2 = exportBrushSplit(b, 2, size2z);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}

						if (sizex > size2x)
						{
							Brush* b2 = exportBrushSplit(b, 0, size2x);
							for (int i = 0; i < 6; i++)
								b2->sides[i].material = voxelConfig->nodraw;
						}
					}
				}
			}
		}
	}
}

void exportVoxels()
{
	if (faces == 0)
		faces = dynList_newR(0, 16, sizeof(Face));

	dynList_resize((void**)&faces, 0);

	Item* items = getItemList();
	int len = dynList_size(items);

	generateFaces(1);

	for (int z = 0; z < MAP_SIZE; z++)
	{
		for (int y = 0; y < MAP_SIZE; y++)
		{
			for (int x = 0; x < MAP_SIZE; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				if (voxel->subVoxels == 0)
					continue;

				char subVoxels[8];
				subVoxels[0] = voxel->subVoxels & (1 << 0);
				subVoxels[1] = voxel->subVoxels & (1 << 1);
				subVoxels[2] = voxel->subVoxels & (1 << 2);
				subVoxels[3] = voxel->subVoxels & (1 << 3);
				subVoxels[4] = voxel->subVoxels & (1 << 4);
				subVoxels[5] = voxel->subVoxels & (1 << 5);
				subVoxels[6] = voxel->subVoxels & (1 << 6);
				subVoxels[7] = voxel->subVoxels & (1 << 7);

				if (z + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x, y, z + 1);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_xyZ] || subVoxels[SUBVOXEL_XyZ] || subVoxels[SUBVOXEL_xYZ] ||
							subVoxels[SUBVOXEL_XYZ])
						{
							v2->portalability[DIR_NEG_Z].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_POS_Z].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_NEG_Z);
						}
					}
				}

				if (z - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x, y, z - 1);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_xyz] || subVoxels[SUBVOXEL_Xyz] || subVoxels[SUBVOXEL_xYz] ||
							subVoxels[SUBVOXEL_XYz])
						{
							v2->portalability[DIR_POS_Z].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_NEG_Z].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_POS_Z);
						}
					}
				}

				if (x + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x + 1, y, z);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_Xyz] || subVoxels[SUBVOXEL_XYz] || subVoxels[SUBVOXEL_XyZ] ||
							subVoxels[SUBVOXEL_XYZ])
						{
							v2->portalability[DIR_NEG_X].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_POS_X].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_NEG_X);
						}
					}
				}

				if (x - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x - 1, y, z);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_xyz] || subVoxels[SUBVOXEL_xYz] || subVoxels[SUBVOXEL_xyZ] ||
							subVoxels[SUBVOXEL_xYZ])
						{
							v2->portalability[DIR_POS_X].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_NEG_X].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_POS_X);
						}
					}
				}

				if (y + 1 < MAP_SIZE)
				{
					Voxel* v2 = getVoxel(x, y + 1, z);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_xYz] || subVoxels[SUBVOXEL_XYz] || subVoxels[SUBVOXEL_xYZ] ||
							subVoxels[SUBVOXEL_XYZ])
						{
							v2->portalability[DIR_NEG_Y].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_POS_Y].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_NEG_Y);
						}
					}
				}

				if (y - 1 >= 0)
				{
					Voxel* v2 = getVoxel(x, y - 1, z);
					if (v2->solid)
					{
						if (subVoxels[SUBVOXEL_xyz] || subVoxels[SUBVOXEL_Xyz] || subVoxels[SUBVOXEL_xyZ] ||
							subVoxels[SUBVOXEL_XyZ])
						{
							v2->portalability[DIR_POS_Y].portal = SIDE_BACKSTAGE;
							if (voxel->portalability[DIR_NEG_Y].portal == SIDE_GENVOXEL || v2->faces)
								v2->faces |= (1 << DIR_POS_Y);
						}
					}
				}
			}
		}
	}

	for (int z = 0; z < MAP_SIZE; z++)
	{
		for (int y = 0; y < MAP_SIZE; y++)
		{
			for (int x = 0; x < MAP_SIZE; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				if (voxel->faces == 0)
					continue;
				if (voxel->subVoxels)
				{
					exportSubVoxels(x, y, z, voxel);
					continue;
				}

				char dir = getVoxelDir(voxel);
				if (dir == -1)
				{
					char isX = 1;
					char isY = 1;
					char isZ = 1;
					if (voxel->faces & (1 << DIR_POS_X) || voxel->faces & (1 << DIR_NEG_X))
						isX = 0;
					if (voxel->faces & (1 << DIR_POS_Y) || voxel->faces & (1 << DIR_NEG_Y))
						isY = 0;
					if (voxel->faces & (1 << DIR_POS_Z) || voxel->faces & (1 << DIR_NEG_Z))
						isZ = 0;

					ivec3 pos = {x, y, z};
					if (!isX && !isY && !isZ)
					{
						ivec3 size = {1, 1, 1};
						exportVoxel(voxel, pos, size);
						continue;
					}

					if (isX)
					{
						int width = 1;
						while (1)
						{
							int x2 = x + width;
							if (x2 >= MAP_SIZE)
								break;
							Voxel* v2 = getVoxel(x2, y, z);
							if (portabilityCheck(voxel, v2, 0))
								break;
							width++;
						}
						ivec3 size = {width, 1, 1};
						exportVoxel(voxel, pos, size);
						for (int x2 = 0; x2 < width; x2++)
							getVoxel(x + x2, y, z)->faces = 0;
					}
					if (isY)
					{
						int width = 1;
						while (1)
						{
							int y2 = y + width;
							if (y2 >= MAP_SIZE)
								break;
							Voxel* v2 = getVoxel(x, y2, z);
							if (portabilityCheck(voxel, v2, 0))
								break;
							width++;
						}
						ivec3 size = {1, width, 1};
						exportVoxel(voxel, pos, size);
						for (int y2 = 0; y2 < width; y2++)
							getVoxel(x, y + y2, z)->faces = 0;
					}
					if (isZ)
					{
						int width = 1;
						while (1)
						{
							int z2 = z + width;
							if (z2 >= MAP_SIZE)
								break;
							Voxel* v2 = getVoxel(x, y, z2);
							if (portabilityCheck(voxel, v2, 0))
								break;
							width++;
						}
						ivec3 size = {1, 1, width};
						exportVoxel(voxel, pos, size);
						for (int z2 = 0; z2 < width; z2++)
							getVoxel(x, y, z + z2)->faces = 0;
					}
				}

				if (dir == DIR_POS_X || dir == DIR_NEG_X)
				{
					int height = 1;
					ivec2 tile = {1, 0};
					scanY(voxel, x, y, z, &height, tile, 0, portabilityCheck);

					int length = 1;
					tile[0] = 0;
					tile[1] = height;
					scanZ(voxel, x, y, z, &length, tile, 0, portabilityCheck);
					for (int z2 = 0; z2 < length; z2++)
					{
						for (int y2 = 0; y2 < height; y2++)
							getVoxel(x, y + y2, z + z2)->faces = 0;
					}
					ivec3 pos = {x, y, z};
					ivec3 size = {1, height, length};
					exportVoxel(voxel, pos, size);
				}

				if (dir == DIR_POS_Y || dir == DIR_NEG_Y)
				{
					int width = 1;
					ivec2 tile = {1, 0};
					scanX(voxel, x, y, z, &width, tile, 0, portabilityCheck);

					int length = 1;
					tile[0] = width;
					tile[1] = 0;
					scanZ(voxel, x, y, z, &length, tile, 0, portabilityCheck);
					for (int z2 = 0; z2 < length; z2++)
					{
						for (int x2 = 0; x2 < width; x2++)
							getVoxel(x + x2, y, z + z2)->faces = 0;
					}
					ivec3 pos = {x, y, z};
					ivec3 size = {width, 1, length};
					exportVoxel(voxel, pos, size);
				}

				if (dir == DIR_POS_Z || dir == DIR_NEG_Z)
				{
					int height = 1;
					ivec2 tile = {0, 1};
					scanY(voxel, x, y, z, &height, tile, 0, portabilityCheck);

					int length = 1;
					tile[0] = height;
					tile[1] = 0;
					scanX(voxel, x, y, z, &length, tile, 0, portabilityCheck);
					for (int y2 = 0; y2 < height; y2++)
					{
						for (int x2 = 0; x2 < length; x2++)
							getVoxel(x + x2, y + y2, z)->faces = 0;
					}
					ivec3 pos = {x, y, z};
					ivec3 size = {length, height, 1};
					exportVoxel(voxel, pos, size);
				}
			}
		}
	}

	generateFaces(0);

	for (int y = 0; y < MAP_SIZE; y++)
	{
		for (int z = 0; z < MAP_SIZE; z++)
		{
			for (int x = 0; x < MAP_SIZE; x++)
			{
				Voxel* voxel = getVoxel(x, y, z);
				if (voxel->solid)
				{
					ivec3 pos = {x, y, z};

					if (voxel->subVoxels)
						continue;
					if (voxel->faces == 0)
						continue;

					if (voxel->faces & (1 << DIR_POS_Z) && voxel->portalability[DIR_POS_Z].rendered == 0)
						processFace(voxel, x, y, z, DIR_POS_Z);

					if (voxel->faces & (1 << DIR_NEG_Z) && voxel->portalability[DIR_NEG_Z].rendered == 0)
						processFace(voxel, x, y, z, DIR_NEG_Z);

					if (voxel->faces & (1 << DIR_POS_X) && voxel->portalability[DIR_POS_X].rendered == 0)
						processFace(voxel, x, y, z, DIR_POS_X);

					if (voxel->faces & (1 << DIR_NEG_X) && voxel->portalability[DIR_NEG_X].rendered == 0)
						processFace(voxel, x, y, z, DIR_NEG_X);

					if (voxel->faces & (1 << DIR_POS_Y) && voxel->portalability[DIR_POS_Y].rendered == 0)
						processFace(voxel, x, y, z, DIR_POS_Y);

					if (voxel->faces & (1 << DIR_NEG_Y) && voxel->portalability[DIR_NEG_Y].rendered == 0)
						processFace(voxel, x, y, z, DIR_NEG_Y);
				}
			}
		}
	}

	exportFaces();

	mapReigonStart[0] = 9999;
	mapReigonStart[1] = 9999;
	mapReigonStart[2] = 9999;
	mapReigonEnd[0] = -1;
	mapReigonEnd[1] = -1;
	mapReigonEnd[2] = -1;

	for (int z = 0; z < MAP_SIZE; z++)
	{
		for (int y = 0; y < MAP_SIZE; y++)
		{
			for (int x = 0; x < MAP_SIZE; x++)
			{
				Voxel* v = getVoxel(x, y, z);
				if (!v->solid)
				{
					mapReigonStart[0] = min(mapReigonStart[0], x);
					mapReigonStart[1] = min(mapReigonStart[1], y);
					mapReigonStart[2] = min(mapReigonStart[2], z);
					mapReigonEnd[0] = max(mapReigonEnd[0], x);
					mapReigonEnd[1] = max(mapReigonEnd[1], y);
					mapReigonEnd[2] = max(mapReigonEnd[2], z);
				}

				for (int d = 0; d < 6; d++)
				{
					if (v->portalability[d].portal == SIDE_BACKSTAGE)
						v->portalability[d].portal = 0;
					if (v->portalability[d].portal == SIDE_GENVOXEL)
						v->portalability[d].portal = 0;
				}
			}
		}
	}
	mapReigonStart[0]--;
	mapReigonStart[1]--;
	mapReigonStart[2]--;

	mapReigonEnd[0] += 2;
	mapReigonEnd[1] += 2;
	mapReigonEnd[2] += 2;

	updateVoxelFaces();
}
