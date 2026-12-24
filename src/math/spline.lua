--- spline
---@class math.spline
local M = {}

---
---@param t number
---@param p1 number
---@param p2 number
---@param p3 number
---@param p4 number
---@param alpha number
---@return number
function M.Cardinal(t, p1, p2, p3, p4, alpha)
    local t2 = t * t
    local t3 = t2 * t
    local m0 = alpha * (p3 - p1)
    local m0_add_m1 = m0 + alpha * (p4 - p2)
    local c2 = 3 * (p3 - p2) - m0_add_m1 - m0
    local c3 = -2 * (p3 - p2) + m0_add_m1
    return c3 * t3 + c2 * t2 + m0 * t + p2
end

---
---@param t number
---@param p1 number
---@param p2 number
---@param p3 number
---@param p4 number
---@return number
function M.CatmullRom(t, p1, p2, p3, p4)
    return M.Cardinal(t, p1, p2, p3, p4, 0.5)
end

-- Scale before squaring to preserve very short and very long chords.
local function chordLength(x, y)
    x, y = math.abs(x), math.abs(y)
    if x < y then x, y = y, x end
    if x == 0 then return 0 end
    local ratio = y / x
    return x * math.sqrt(1 + ratio * ratio)
end

-- Hermite tangent minus the central chord, using local knot intervals.
local function tangentOffset(a, b, dx, dy, length, step)
    local x, y = b.x - a.x, b.y - a.y
    local neighbor = chordLength(x, y)
    if neighbor == 0 then return 0, 0 end
    local outerStep = math.sqrt(neighbor)
    local outerWeight = outerStep / (outerStep + step)
    local innerWeight = step / (outerStep + step)
    return outerWeight * length * (x / neighbor) - innerWeight * dx,
           outerWeight * length * (y / neighbor) - innerWeight * dy
end

--- Interpolate p2 to p3 on [0, 1]. Coincident endpoints give a constant segment.
--- Repeating either outer control uses the segment chord as that endpoint's tangent.
---@param t number
---@param p1 vec2_table
---@param p2 vec2_table
---@param p3 vec2_table
---@param p4 vec2_table
---@return vec2_table
function M.CentripetalCatmullRom(t, p1, p2, p3, p4)
    if t == 1 then return {x = p3.x, y = p3.y} end
    if t == 0 or (p2.x == p3.x and p2.y == p3.y) then
        return {x = p2.x, y = p2.y}
    end

    local dx, dy = p3.x - p2.x, p3.y - p2.y
    local length = chordLength(dx, dy)
    local step = math.sqrt(length)
    local lx, ly = tangentOffset(p1, p2, dx, dy, length, step)
    local rx, ry = tangentOffset(p3, p4, dx, dy, length, step)
    local u = 1 - t
    return {
        x = u * p2.x + t * p3.x + u * t * (u * lx - t * rx),
        y = u * p2.y + t * p3.y + u * t * (u * ly - t * ry)
    }
end

return M
