-- Closed segments shared by point distances and intersection tests.
local vec2 = require('math.vec2')
local M = {}

-- At least one half-extent is zero.
function M.half(a, b, rot)
    local c, s = math.cos(rot), math.sin(rot)
    return vec2(c * a - s * b, s * a + c * b)
end

function M.longer(a, b)
    return a:lengthSquared() >= b:lengthSquared() and a or b
end

function M.distance(p, a, b)
    local d, q = b - a, p - a
    local len2, dot = d:lengthSquared(), q:dot(d)
    if dot <= 0 then return q:length() end
    if dot >= len2 then return (p - b):length() end
    return math.abs(d:cross(q)) / math.sqrt(len2)
end

function M.centered(p, center, half)
    p, center = vec2(p), vec2(center)
    if p == center + half or p == center - half then return 0 end
    local d = p - center
    return M.distance(d, vec2.zero(), d:dot(half) < 0 and -half or half)
end

function M.triangleDistance(p, a, b, c)
    return math.min(M.distance(p, a, b), M.distance(p, b, c), M.distance(p, c, a))
end

function M.inTriangle(p, a, b, c)
    if (b - a):cross(c - a) == 0 then
        return M.triangleDistance(p, a, b, c) == 0
    end
    local x = (b - a):cross(p - a)
    local y = (c - b):cross(p - b)
    local z = (a - c):cross(p - c)
    return (x >= 0 and y >= 0 and z >= 0) or (x <= 0 and y <= 0 and z <= 0)
end

function M.intersects(a, b, c, d)
    local ab, cd = b - a, d - c
    local u, v = ab:cross(c - a), ab:cross(d - a)
    local x, y = cd:cross(a - c), cd:cross(b - c)
    if u == 0 and v == 0 and x == 0 and y == 0 then
        local function overlap(p, q, r, s)
            return math.max(math.min(p, q), math.min(r, s)) <= math.min(math.max(p, q), math.max(r, s))
        end
        return overlap(a.x, b.x, c.x, d.x) and overlap(a.y, b.y, c.y, d.y)
    end
    return ((u <= 0 and v >= 0) or (u >= 0 and v <= 0)) and
           ((x <= 0 and y >= 0) or (x >= 0 and y <= 0))
end

function M.triangle(u, v, a, b, c)
    return M.inTriangle(u, a, b, c) or M.inTriangle(v, a, b, c) or
           M.intersects(u, v, a, b) or M.intersects(u, v, b, c) or M.intersects(u, v, c, a)
end

-- Both axes must be positive. Transform the whole segment into the unit disk's coordinates.
function M.ellipse(u, v, center, a, b, rot)
    local axes = vec2(a, b)
    local x = (u - center):getRotated(-rot) / axes
    local y = (v - center):getRotated(-rot) / axes
    return M.distance(vec2.zero(), x, y) <= 1
end

return M
