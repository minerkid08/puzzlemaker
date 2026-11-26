#pragma once

typedef struct Tile Tile;

struct Tile
{
	const char* name;
	const char* wallTexture;
	const char* floorTexture;
	const char* ceilingTexture;
	Tile* fallback;
	float tileWidth;
	float tileHeight;
	int textureWidth;
	int textureHeight;
	unsigned int editorTexture;
	char portalable;
};
