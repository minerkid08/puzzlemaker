#pragma once

#include "export/brush.h"
#include "export/entity.h"
#include "item/item.h"
#include "renderer/texture.h"
#include <cglm/cglm.h>
#include <lua/lua.h>

#define SCRIPT_RENDER 0
#define SCRIPT_EXPORT 1
#define SCRIPT_SAVE 2

extern int scriptMode;

void addStdlibApi(lua_State* l);
void addUtilsApi(lua_State* l);
void addItemApi(lua_State* l, Item* i);
void addVec2Api(lua_State* l);
void addVec3Api(lua_State* l);
void addMat4Api(lua_State* l);
void addRendererApi(lua_State* l);

int luaCallFunc(lua_State* l, int argc, int resc);
int luaLoadFile(lua_State* l, const char* filename, Item* item);

void luaGetVec2(lua_State* l, int pos, vec2 out);
void luaGetVec3(lua_State* l, int pos, vec3 out);
void luaGetVec4(lua_State* l, int pos, vec3 out);
void luaGetMat4(lua_State* l, int pos, mat4 out);
Mesh* luaGetMesh(lua_State* l, int pos);
Texture* luaGetTexture(lua_State* l, int pos);

void luaPushVec2(lua_State* l, vec2 vec);
void luaPushVec3(lua_State* l, vec3 vec);
void luaPushVec4(lua_State* l, vec3 vec);
void luaPushiVec2(lua_State* l, ivec2 vec);
void luaPushMat4(lua_State* l, mat4 mat);
void luaPushMesh(lua_State* l, Mesh* mesh);
void luaPushTexture(lua_State* l, Texture* texture);

void luaUpdateMat4(lua_State* l, int index, mat4 mat);
