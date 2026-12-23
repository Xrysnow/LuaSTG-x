--[[

Copyright (c) 2014-2017 Chukong Technologies Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

]]
---@type cc.Layer
local Layer = cc.Layer

function Layer:onTouch(callback, isMultiTouches, swallowTouches)
    if callback == nil then return self:removeTouch() end
    assert(type(callback) == "function", "Layer:onTouch expects a callback")
    local multi = isMultiTouches == true
    local function handle(state, x, y)
        local event = {name = state}
        if multi then
            local coords, points = x, {}
            for i = 1, #coords, 3 do
                local id = coords[i + 2]
                points[id] = {x = coords[i], y = coords[i + 1], id = id}
            end
            event.points = points
        else
            event.x, event.y = x, y
        end
        return callback(event)
    end
    self:setTouchCallback(handle, multi, swallowTouches == true)
    return self
end

function Layer:removeTouch()
    self:setTouchCallback(nil)
    return self
end

function Layer:onKeypad(callback)
    self:setKeypadCallback(callback)
    return self
end

function Layer:removeKeypad()
    self:setKeypadCallback(nil)
    return self
end

function Layer:onAccelerate(callback)
    self:setAccelerationCallback(callback)
    return self
end

function Layer:removeAccelerate()
    self:setAccelerationCallback(nil)
    return self
end
