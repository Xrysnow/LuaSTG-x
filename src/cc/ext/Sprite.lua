---@type cc.Sprite
local Sprite = cc.Sprite

--- clone sprite
---@return cc.Sprite
function Sprite:clone()
    return cc.Sprite:createWithSpriteFrame(self:getSpriteFrame())
end
