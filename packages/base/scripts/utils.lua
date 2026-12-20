---@return mat4
function Item.getFloorTransform()
	local transform = Item.getTransform();
	local start = mat4.newRotate({ 90, 0, 0 });
	return transform:mul(start);
end

---@return mat4
function Item.getCeilingTransform()
	local transform = Item.getTransform();
	local start = mat4.newRotate({ -90, 0, 0 });
	return transform:mul(start);
end

local mat4Mt = getmetatable(mat4);
---@param self mat4
---@return vec3, vec3
function mat4Mt.__index.get(self)
	return self:getPosition(), self:getRotation();
end

---@return vec3, vec3
function mat4:get()
	return self:getPosition(), self:getRotation();
end
