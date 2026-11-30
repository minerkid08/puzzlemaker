#include "export/brush.h"
#include "cglm/mat4.h"
#include "cglm/quat.h"
#include "cglm/vec3.h"
#include "dynList.h"
#include "export/exportUtils.h"
#include "renderer/texture.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Brush* brushes;

static int sideId = 0;

__attribute__((constructor)) static void brushInit()
{
	brushes = dynList_newR(0, 128, sizeof(Brush));
}

Brush* getBrushArray()
{
	return brushes;
}

void exportStartBrushes()
{
	sideId = 1;
	dynList_resize((void**)&brushes, 0);
}

Brush* exportCreateBrush(vec3 start, vec3 end)
{
	float minx = min(start[0], end[0]);
	float miny = min(start[1], end[1]);
	float minz = min(start[2], end[2]);

	float maxx = max(start[0], end[0]);
	float maxy = max(start[1], end[1]);
	float maxz = max(start[2], end[2]);

	vec3 vertxyz = {minx, miny, minz};
	vec3 vertXyz = {maxx, miny, minz};
	vec3 vertxYz = {minx, maxy, minz};
	vec3 vertXYz = {maxx, maxy, minz};
	vec3 vertxyZ = {minx, miny, maxz};
	vec3 vertXyZ = {maxx, miny, maxz};
	vec3 vertxYZ = {minx, maxy, maxz};
	vec3 vertXYZ = {maxx, maxy, maxz};

	int len = dynList_size(brushes);
	dynList_resize((void**)&brushes, len + 1);
	Brush* brush = &brushes[len];
	brush->id = len;
	brush->ent = 0;
	brush->script = 0;
	brush->pos[0] = 0;
	brush->pos[1] = 0;
	brush->pos[2] = 0;
	brush->rot[0] = 0;
	brush->rot[1] = 0;
	brush->rot[2] = 0;

	brush->bound1[0] = minx;
	brush->bound1[1] = miny;
	brush->bound1[2] = minz;
	brush->bound2[0] = maxx;
	brush->bound2[1] = maxy;
	brush->bound2[2] = maxz;

	for (int i = 0; i < 6; i++)
	{
		Side* side = &brush->sides[i];
		side->id = sideId;
		sideId++;
		side->lightmapscale = 16;
		side->alignment = TEX_ALIGNMENT_NONE;
		side->texHeight = 512;
		side->texWidth = 512;
		side->material = 0;
		side->uoff = 0;
		side->voff = 0;
		side->uScale = 0.25;
		side->vScale = 0.25;
		side->rotation = 0;
	}

	Side* side = &brush->sides[DIR_POS_X];
	memcpy(side->verts[0], vertXyz, sizeof(vec3));
	memcpy(side->verts[1], vertXyZ, sizeof(vec3));
	memcpy(side->verts[2], vertXYZ, sizeof(vec3));
	memcpy(side->verts[3], vertXYz, sizeof(vec3));

	side = &brush->sides[DIR_NEG_X];
	memcpy(side->verts[0], vertxyZ, sizeof(vec3));
	memcpy(side->verts[1], vertxyz, sizeof(vec3));
	memcpy(side->verts[2], vertxYz, sizeof(vec3));
	memcpy(side->verts[3], vertxYZ, sizeof(vec3));

	side = &brush->sides[DIR_POS_Y];
	memcpy(side->verts[0], vertxYz, sizeof(vec3));
	memcpy(side->verts[1], vertXYz, sizeof(vec3));
	memcpy(side->verts[2], vertXYZ, sizeof(vec3));
	memcpy(side->verts[3], vertxYZ, sizeof(vec3));

	side = &brush->sides[DIR_NEG_Y];
	memcpy(side->verts[0], vertXyz, sizeof(vec3));
	memcpy(side->verts[1], vertxyz, sizeof(vec3));
	memcpy(side->verts[2], vertxyZ, sizeof(vec3));
	memcpy(side->verts[3], vertXyZ, sizeof(vec3));

	side = &brush->sides[DIR_POS_Z];
	memcpy(side->verts[0], vertXyZ, sizeof(vec3));
	memcpy(side->verts[1], vertxyZ, sizeof(vec3));
	memcpy(side->verts[2], vertxYZ, sizeof(vec3));
	memcpy(side->verts[3], vertXYZ, sizeof(vec3));

	side = &brush->sides[DIR_NEG_Z];
	memcpy(side->verts[0], vertxyz, sizeof(vec3));
	memcpy(side->verts[1], vertXyz, sizeof(vec3));
	memcpy(side->verts[2], vertXYz, sizeof(vec3));
	memcpy(side->verts[3], vertxYz, sizeof(vec3));

	return brush;
}

void updateBrushVerts(Brush* brush)
{
	float minx = min(brush->bound1[0], brush->bound2[0]);
	float miny = min(brush->bound1[1], brush->bound2[1]);
	float minz = min(brush->bound1[2], brush->bound2[2]);

	float maxx = max(brush->bound1[0], brush->bound2[0]);
	float maxy = max(brush->bound1[1], brush->bound2[1]);
	float maxz = max(brush->bound1[2], brush->bound2[2]);

	vec3 vertxyz = {minx, miny, minz};
	vec3 vertXyz = {maxx, miny, minz};
	vec3 vertxYz = {minx, maxy, minz};
	vec3 vertXYz = {maxx, maxy, minz};
	vec3 vertxyZ = {minx, miny, maxz};
	vec3 vertXyZ = {maxx, miny, maxz};
	vec3 vertxYZ = {minx, maxy, maxz};
	vec3 vertXYZ = {maxx, maxy, maxz};

	Side* side = &brush->sides[DIR_POS_X];
	memcpy(side->verts[0], vertXyz, sizeof(vec3));
	memcpy(side->verts[1], vertXyZ, sizeof(vec3));
	memcpy(side->verts[2], vertXYZ, sizeof(vec3));
	memcpy(side->verts[3], vertXYz, sizeof(vec3));

	side = &brush->sides[DIR_NEG_X];
	memcpy(side->verts[0], vertxyZ, sizeof(vec3));
	memcpy(side->verts[1], vertxyz, sizeof(vec3));
	memcpy(side->verts[2], vertxYz, sizeof(vec3));
	memcpy(side->verts[3], vertxYZ, sizeof(vec3));

	side = &brush->sides[DIR_POS_Y];
	memcpy(side->verts[0], vertxYz, sizeof(vec3));
	memcpy(side->verts[1], vertXYz, sizeof(vec3));
	memcpy(side->verts[2], vertXYZ, sizeof(vec3));
	memcpy(side->verts[3], vertxYZ, sizeof(vec3));

	side = &brush->sides[DIR_NEG_Y];
	memcpy(side->verts[0], vertXyz, sizeof(vec3));
	memcpy(side->verts[1], vertxyz, sizeof(vec3));
	memcpy(side->verts[2], vertxyZ, sizeof(vec3));
	memcpy(side->verts[3], vertXyZ, sizeof(vec3));

	side = &brush->sides[DIR_POS_Z];
	memcpy(side->verts[0], vertXyZ, sizeof(vec3));
	memcpy(side->verts[1], vertxyZ, sizeof(vec3));
	memcpy(side->verts[2], vertxYZ, sizeof(vec3));
	memcpy(side->verts[3], vertXYZ, sizeof(vec3));

	side = &brush->sides[DIR_NEG_Z];
	memcpy(side->verts[0], vertxyz, sizeof(vec3));
	memcpy(side->verts[1], vertXyz, sizeof(vec3));
	memcpy(side->verts[2], vertXYz, sizeof(vec3));
	memcpy(side->verts[3], vertxYz, sizeof(vec3));
}

Brush* exportBrushSplit(Brush* brush, int axis, float newSize)
{
	float oldSize = brush->bound2[axis] - brush->bound1[axis];

	printf("split: %.2f, %.2f\n", newSize, oldSize);

	if (newSize >= oldSize)
		return 0;

	float start = brush->bound1[axis] + newSize;
	float end = brush->bound2[axis];
	brush->bound2[axis] = brush->bound1[axis] + newSize;
	updateBrushVerts(brush);

	vec3 startv;
	vec3 endv;

	glm_vec3_copy(brush->bound1, startv);
	glm_vec3_copy(brush->bound2, endv);

	startv[axis] = start;
	endv[axis] = end;

	return exportCreateBrush(startv, endv);
}

char planeIntersect(vec3 planePos, vec3 planeNormal, vec3 rayPos, vec3 rayDir, vec3 out)
{
	float d = glm_vec3_dot(rayDir, planeNormal);

	if (fabs(d) < 1e-6)
		return 0;

	vec3 v;
	glm_vec3_sub(planePos, rayPos, v);
	float t = glm_vec3_dot(v, planeNormal) / d;

	vec3 b;
	glm_vec3_scale(rayDir, t, b);
	glm_vec3_add(rayPos, b, out);
	return 1;
}

void exportBrush(FILE* file, Brush* brush)
{
	fprintf(file, "solid\n{\n");
	fprintf(file, "  \"id\" \"%d\"\n", brush->id);
	for (int j = 0; j < 6; j++)
	{
		Side* side = &brush->sides[j];
		transformPos(side->verts[0]);
		transformPos(side->verts[1]);
		transformPos(side->verts[2]);
		transformPos(side->verts[3]);
		char v1[40];
		char v2[40];
		char v3[40];
		snprintf(v1, 40, "(%.2f %.2f %.2f)", side->verts[0][0], side->verts[0][1], side->verts[0][2]);
		snprintf(v2, 40, "(%.2f %.2f %.2f)", side->verts[2][0], side->verts[2][1], side->verts[2][2]);
		snprintf(v3, 40, "(%.2f %.2f %.2f)", side->verts[3][0], side->verts[3][1], side->verts[3][2]);

		char planeBuf[140];
		snprintf(planeBuf, 140, "%s %s %s", v1, v2, v3);
		fprintf(file, "  side\n  {\n");
		fprintf(file, "    \"id\" \"%d\"\n", side->id);
		fprintf(file, "    \"plane\" \"%s\"\n", planeBuf);

		fprintf(file, "    point_data\n    {\n");
		fprintf(file, "      \"numpts\" \"4\"\n");

		fprintf(file, "      \"point\" \"0 %.2f %.2f %.2f\"\n", side->verts[0][0], side->verts[0][1],
				side->verts[0][2]);
		fprintf(file, "      \"point\" \"1 %.2f %.2f %.2f\"\n", side->verts[1][0], side->verts[1][1],
				side->verts[1][2]);
		fprintf(file, "      \"point\" \"2 %.2f %.2f %.2f\"\n", side->verts[2][0], side->verts[2][1],
				side->verts[2][2]);
		fprintf(file, "      \"point\" \"3 %.2f %.2f %.2f\"\n", side->verts[3][0], side->verts[3][1],
				side->verts[3][2]);

		fprintf(file, "    }\n");

		vec3 uDir;
		vec3 vDir;

		vec3 ref;
		if (side->alignment == TEX_ALIGNMENT_FIT || side->alignment == TEX_ALIGNMENT_BOTTOM_LEFT)
		{
			ref[0] = side->verts[1][0];
			ref[1] = side->verts[1][1];
			ref[2] = side->verts[1][2];
		}
		if (side->alignment == TEX_ALIGNMENT_BOTTOM_RIGHT)
		{
			ref[0] = side->verts[0][0];
			ref[1] = side->verts[0][1];
			ref[2] = side->verts[0][2];
		}

		uDir[0] = side->verts[3][0] - side->verts[2][0];
		uDir[1] = side->verts[3][1] - side->verts[2][1];
		uDir[2] = side->verts[3][2] - side->verts[2][2];

		float horizScale = side->uScale;
		if (side->alignment == TEX_ALIGNMENT_FIT)
		{
			float width = sqrtf(uDir[0] * uDir[0] + uDir[1] * uDir[1] + uDir[2] * uDir[2]);
			horizScale = width / side->texWidth;
		}

		vDir[0] = side->verts[1][0] - side->verts[2][0];
		vDir[1] = side->verts[1][1] - side->verts[2][1];
		vDir[2] = side->verts[1][2] - side->verts[2][2];

		vec3 normal;
		glm_cross(uDir, vDir, normal);
		glm_normalize(normal);
		memcpy(side->normal, normal, sizeof(vec3));

		mat4 m;
		vec4 q;
		glm_quat(q, glm_rad(side->rotation), normal[0], normal[1], normal[2]);
		glm_quat_mat4(q, m);
		glm_mat4_mulv3(m, uDir, 1, uDir);
		glm_mat4_mulv3(m, vDir, 1, vDir);

		float vertScale = side->vScale;
		if (side->alignment == TEX_ALIGNMENT_FIT)
		{
			float height = sqrtf(vDir[0] * vDir[0] + vDir[1] * vDir[1] + vDir[2] * vDir[2]);
			vertScale = height / side->texHeight;
		}
		glm_normalize(uDir);
		glm_normalize(vDir);

		float xoff = 0;
		float yoff = 0;
		if (side->alignment != TEX_ALIGNMENT_NONE)
		{
			vec3 zero = {0, 0, 0};
			vec3 intersect;
			planeIntersect(ref, normal, zero, normal, intersect);
			char shouldPrint = (side->material[strlen(side->material) - 1] == 'D');
			if (shouldPrint)
			{
				printf("\nside %d\n", side->id);
				printf("tex %s\n", side->material);
				printf("offsetx: %.2f\n", side->uoff);
				printf("offsety: %.2f\n", side->voff);
				printf("texSize: %d\n", side->texWidth);
				printf("xscale: %.2f\n", side->uScale);
				printf("yscale: %.2f\n", side->vScale);
				vec3* v = &side->verts[0];
				printf("v0: %.2f, %.2f, %.2f\n", (*v)[0], (*v)[1], (*v)[2]);
				v = &side->verts[1];
				printf("v1: %.2f, %.2f, %.2f\n", (*v)[0], (*v)[1], (*v)[2]);
				v = &side->verts[2];
				printf("v2: %.2f, %.2f, %.2f\n", (*v)[0], (*v)[1], (*v)[2]);
				v = &side->verts[3];
				printf("v3: %.2f, %.2f, %.2f\n", (*v)[0], (*v)[1], (*v)[2]);
				printf("udir: %.2f, %.2f, %.2f\n", uDir[0], uDir[1], uDir[2]);
				printf("vdir: %.2f, %.2f, %.2f\n", vDir[0], vDir[1], vDir[2]);
				printf("ref: %.2f, %.2f, %.2f\n", ref[0], ref[1], ref[2]);
				printf("intersect: %.2f, %.2f, %.2f\n", intersect[0], intersect[1], intersect[2]);
			}

			vec3 intersect2;
			planeIntersect(ref, uDir, intersect, uDir, intersect2);
			if (shouldPrint)
				printf("intersect2: %.2f, %.2f, %.2f\n", intersect2[0], intersect2[1], intersect2[2]);
			vec3 offLine;
			offLine[0] = intersect2[0] - intersect[0];
			offLine[1] = intersect2[1] - intersect[1];
			offLine[2] = intersect2[2] - intersect[2];
			if (shouldPrint)
				printf("offlinex: %.2f, %.2f, %.2f\n", offLine[0], offLine[1], offLine[2]);
			xoff = -sqrtf(offLine[0] * offLine[0] + offLine[1] * offLine[1] + offLine[2] * offLine[2]);
			glm_normalize(offLine);
			float d = glm_vec3_dot(offLine, uDir);
			if (d < 0)
				xoff = -xoff;
			if (shouldPrint)
				printf("xoff: %.2f\n", xoff);
			xoff /= horizScale;
			if (shouldPrint)
				printf("d: %.2f\n", d);

			offLine[0] = ref[0] - intersect2[0];
			offLine[1] = ref[1] - intersect2[1];
			offLine[2] = ref[2] - intersect2[2];
			yoff = sqrtf(offLine[0] * offLine[0] + offLine[1] * offLine[1] + offLine[2] * offLine[2]);
			if (shouldPrint)
				printf("offliney: %.2f, %.2f, %.2f\n", offLine[0], offLine[1], offLine[2]);
			glm_normalize(offLine);
			d = glm_vec3_dot(offLine, vDir);
			if (d > 0)
				yoff = -yoff;
			if (shouldPrint)
				printf("yoff: %.2f\n", yoff);
			yoff /= vertScale;
			if (shouldPrint)
				printf("d: %.2f\n", d);
			xoff += side->uoff;
			yoff += side->voff;
			if (shouldPrint)
				printf("xoff + offset: %.2f\n", xoff);
			if (shouldPrint)
				printf("yoff + offset: %.2f\n", yoff);
			xoff = fmodf(xoff, side->texWidth);
			yoff = fmodf(yoff, side->texHeight);
			if (shouldPrint)
				printf("xoff %% texSize: %.2f\n", xoff);
			if (shouldPrint)
				printf("yoff %% texSize: %.2f\n", yoff);
		}
		else
		{
			xoff += side->uoff;
			yoff += side->voff;
		}
		fprintf(file, "    \"uaxis\" \"[%.4f %.4f %.4f %.4f] %.4f\"\n", uDir[0], uDir[1], uDir[2], xoff, horizScale);
		fprintf(file, "    \"vaxis\" \"[%.4f %.4f %.4f %.4f] %.4f\"\n", vDir[0], vDir[1], vDir[2], yoff, vertScale);

		fprintf(file, "    \"material\" \"%s\"\n", side->material);
		fprintf(file, "    \"rotation\" \"0\"\n");
		fprintf(file, "    \"lightmapscale\" \"%d\"\n", side->lightmapscale);
		fprintf(file, "    \"smoothing_groups\" \"0\"\n");
		fprintf(file, "  }\n");
		if (brush->script)
			free((char*)side->material);
	}
	fprintf(file, "}\n");
}

void exportEndBrushes(FILE* file)
{
	int len = dynList_size(brushes);
	for (int i = 0; i < len; i++)
	{
		Brush* brush = &brushes[i];
		if (brush->ent)
			continue;
		exportBrush(file, brush);
	}
}
