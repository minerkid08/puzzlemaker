require("utils");

local meshes = {
	Item.getResource("30"),
	Item.getResource("45"),
	Item.getResource("60"),
	Item.getResource("90")
};

local openAnimations = {
	"ramp_30_deg_open",
	"ramp_45_deg_open",
	"ramp_60_deg_open",
	"ramp_90_deg_open"
};

local closeAnimations = {
	"ramp_30_deg_close",
	"ramp_45_deg_close",
	"ramp_60_deg_close",
	"ramp_90_deg_close"
};

local noPortalTextures = {
	"METAL/BLACK_FLOOR_METAL_001C",
	"METAL/BLACK_WALL_METAL_002A",
	"METAL/BLACK_CEILING_METAL_001A"
};

local portalTextures = {
	"TILE/WHITE_FLOOR_TILE002A",
	"TILE/WHITE_WALL_STATE",
	"TILE/WHITE_CEILING_TILE002A"
};

local kv = Item.getKv("angle");
local surface = Item.getKv("surface");
local portal = Item.getKv("portal");

function itemRender()
	local transform = Item.getFloorTransform();
	Renderer.setTransform(transform);
	local mesh = meshes[kv:getValue() + 1];
	---@cast mesh Mesh
	Renderer.renderMesh(mesh);
end

function itemExport()
	local zero = { 0, 0, 0 };
	local transform = Item.getFloorTransform();
	local arm = Entity.new("arm", "prop_dynamic", transform:get());
	arm:setKv("model", "models/props_ingame/arm_4panel.mdl");
	arm:setKv("holdAnimation", true);
	arm:setKv("skin", 0);

	local relay = Entity.new("relay", "logic_relay", Item.getPosition(), zero);

	local t = kv:getValue() + 1;

	relay:addOutput("OnUser1", arm, "SetAnimation", openAnimations[t]);
	relay:addOutput("OnUser2", arm, "SetAnimation", closeAnimations[t]);
	relay:markAsIO();

	local tex = surface:getValue();

	if (tex == 0) then
		local transform2 = Item.getTransform();
		local dot = vec3.dot(transform2:forward(), vec3.up);

		if (dot > 0.5) then
			tex = 1;
		elseif (dot < -0.5) then
			tex = 3;
		else
			tex = 2;
		end
	end
	local texture = "";
	if (portal:getValue()) then
		texture = portalTextures[tex];
	else
		texture = noPortalTextures[tex];
	end

	local rot = vec3.lookAt(transform:forward());

	local brush = Brush.new({ -1, -1 / 32, -1 }, { 1, 0, 1 });
	brush:setTexture(Direction.POS_X, "ANIM_WP/FRAMEWORK/BACKPANELS");
	brush:setTexture(Direction.NEG_X, "ANIM_WP/FRAMEWORK/BACKPANELS");
	brush:setTexture(Direction.POS_Y, texture);
	brush:setTexture(Direction.NEG_Y, "ANIM_WP/FRAMEWORK/BACKPANELS");
	brush:setTexture(Direction.POS_Z, "ANIM_WP/FRAMEWORK/BACKPANELS");
	brush:setTexture(Direction.NEG_Z, "ANIM_WP/FRAMEWORK/BACKPANELS");

	brush:transform(transform:getPosition(), rot);

	local brushEnt = Entity.new("prop", "func_brush", transform:get());
	brushEnt:attachBrush(brush);

	brushEnt:setKv("parentname", arm);

	local auto = Entity.new("auto", "logic_auto", Item.getPosition(), zero);
	auto:addOutput("OnMapSpawn", brushEnt, "setParentAttachmentMaintainOffset", "panel_attach");

	local clipBrush = Brush.new({ -1, -1, -1 }, { 1, 0, 1 });
	for i = 0, 5 do
		clipBrush:setTexture(i, "TOOLS/TOOLSCLIP");
	end
	clipBrush:transformMat(transform);
end
