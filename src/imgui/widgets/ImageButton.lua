local base = require('imgui.Widget')

---@class im.ImageButton:im.Widget
local M = class('im.ImageButton', base)

function M:ctor(...)
    base.ctor(self, ...)
    local p1 = self._param[1]
    if iskindof(p1, 'cc.Sprite') then
        self._isTexture = false
    elseif iskindof(p1, 'cc.Texture2D') then
        self._isTexture = true
    else
        error('parameter #1 should be cc.Sprite or cc.Texture2D')
    end
end

function M:setTexCoord(uv0, uv1)
    if self._isTexture then
        if uv0 then
            self:setParam(3, uv0)
        end
        if uv1 then
            self:setParam(4, uv1)
        end
    end
    return self
end

function M:setFramePadding(v)
    local idx = self._isTexture and 5 or 3
    self:setParam(idx, v)
    return self
end

function M:getFramePadding(v)
    local idx = self._isTexture and 5 or 3
    return self:getParam(idx, v)
end

function M:setBgColor(v)
    local idx = self._isTexture and 6 or 4
    self:setParam(idx, v)
    return self
end

function M:getBgColor(v)
    local idx = self._isTexture and 6 or 4
    return self:getParam(idx, v)
end

function M:setTintColor(v)
    local idx = self._isTexture and 7 or 5
    self:setParam(idx, v)
    return self
end

function M:getTintColor(v)
    local idx = self._isTexture and 7 or 5
    return self:getParam(idx, v)
end

function M:setContentSize(size)
    base.setContentSize(self, size)
    self:setParam(2, imgui.size(size))
    return self
end

function M:getContentSize()
    return imgui.toccsize(self:getParam(2))
end

function M:setOnClick(f)
    self._onclick = f
    return self
end

local zero = imgui.vec2(0, 0)
local one = imgui.vec2(1, 1)
local transparent = imgui.vec4(0, 0, 0, 0)
local white = imgui.vec4(1, 1, 1, 1)

local function draw(self)
    local p = self._param
    local bg = self:getBgColor() or transparent
    local tint = self:getTintColor() or white
    if self._isTexture then
        return imgui.imageButton(tostring(self), p[1], p[2] or zero, p[3] or zero, p[4] or one, bg, tint)
    end
    return imgui.imageButton(tostring(self), p[1], p[2] or zero, bg, tint)
end

function M:_handler()
    local padding = self:getFramePadding()
    local clicked
    if padding and padding >= 0 then
        imgui.pushStyleVar(imgui.StyleVar.FramePadding, imgui.vec2(padding, padding))
        local ok, result = pcall(draw, self)
        imgui.popStyleVar()
        if not ok then error(result, 0) end
        clicked = result
    else
        clicked = draw(self)
    end
    self._ret = { clicked }
    if clicked and self._onclick then
        self:_onclick()
    end
    base._handler(self)
end

return M
