--- intersection between two geometries
---@class math.intersection
local M = {}
local vec2 = require('math.vec2')
local distance = require('math.distance_point')
local segment = require('math._segment')

local function SinCos(angle)
    return math.sin(angle), math.cos(angle)
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param r number
---@return boolean
function M.Point_Circle(p0, p1, r)
    local dx = p0.x - p1.x
    local dy = p0.y - p1.y
    return dx * dx + dy * dy <= r * r
end

---
---@param p0 math.vec2
---@param halfW0 number
---@param halfH0 number
---@param p1 math.vec2
---@param halfW1 number
---@param halfH1 number
---@return boolean
function M.AABB_AABB(p0, halfW0, halfH0, p1, halfW1, halfH1)
    return math.max(p0.x - halfW0, p1.x - halfW1) <= math.min(p0.x + halfW0, p1.x + halfW1) and
            math.max(p0.y - halfH0, p1.y - halfH1) <= math.min(p0.y + halfH0, p1.y + halfH1)
end

---
---@param p0 math.vec2
---@param halfW number
---@param halfH number
---@param p1 math.vec2
---@param r number
---@return boolean
function M.AABB_Circle(p0, halfW, halfH, p1, r)
    local dw = math.max(0, math.abs(p0.x - p1.x) - halfW)
    local dh = math.max(0, math.abs(p0.y - p1.y) - halfH)
    return r * r >= dh * dh + dw * dw
end

---
---@param p0 math.vec2
---@param r0 number
---@param p1 math.vec2
---@param r1 number
---@return boolean
function M.Circle_Circle(p0, r0, p1, r1)
    local d = r0 + r1
    local dx = p0.x - p1.x
    local dy = p0.y - p1.y
    return dx * dx + dy * dy <= d * d
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param halfW number
---@param halfH number
---@return boolean
function M.Point_AABB(p0, p1, halfW, halfH)
    local dx = p0.x - p1.x
    local dy = p0.y - p1.y
    if halfW == 0 or halfH == 0 then
        return math.abs(dx) <= halfW and math.abs(dy) <= halfH
    end
    return -halfW < dx and dx < halfW and -halfH < dy and dy < halfH
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param halfW number
---@param halfH number
---@param rot number
---@return boolean
function M.Point_OBB(p0, p1, halfW, halfH, rot)
    if halfW == 0 or halfH == 0 then
        return segment.centered(p0, p1, segment.half(halfW, halfH, rot)) == 0
    end
    local p = p0:getRotateAround(p1, -rot)
    return M.Point_AABB(p, p1, halfW, halfH)
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot number
---@return boolean
function M.Point_Diamond(p0, p1, a, b, rot)
    if a == 0 or b == 0 then
        return segment.centered(p0, p1, segment.half(a, b, rot)) == 0
    end
    local p = (p0 - p1):getRotated(-rot)
    local x_ = p.x / a
    local y_ = p.y / b
    local sum = x_ + y_
    local dif = x_ - y_
    return -1 < sum and sum < 1 and -1 < dif and dif < 1
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot number
---@return boolean
function M.Point_Ellipse(p0, p1, a, b, rot)
    if a == 0 or b == 0 then
        return segment.centered(p0, p1, segment.half(a, b, rot)) == 0
    end
    if (a == b) then
        return M.Point_Circle(p0, p1, a)
    end
    local p = (p0 - p1):getRotated(-rot)
    local x = p.x
    local y = p.y
    return x * x / (a * a) + y * y / (b * b) < 1
end

---
---@param p math.vec2
---@param A math.vec2
---@param B math.vec2
---@param C math.vec2
---@return boolean
function M.Point_Triangle(p, A, B, C)
    if (B - A):cross(C - A) == 0 then
        return segment.triangleDistance(p, A, B, C) == 0
    end
    return M.Point_Triangle2(p - B, A - B, C - B)
end

---
---@param P math.vec2
---@param E0 math.vec2
---@param E1 math.vec2
---@return boolean
function M.Point_Triangle2(P, E0, E1)
    local _den = E0.y * E1.x - E0.x * E1.y
    if _den == 0 then
        return segment.triangleDistance(P, vec2.zero(), E0, E1) == 0
    end
    local s = (P.y * E1.x - P.x * E1.y) / _den
    local t = (P.x * E0.y - P.y * E0.x) / _den
    return s > 0 and t > 0 and s + t < 1
end

---
---@param p0 math.vec2
---@param p1 math.vec2
---@param halfDiagA math.vec2
---@param halfDiagB math.vec2
---@return boolean
function M.Point_Parallelogram(p0, p1, halfDiagA, halfDiagB)
    if halfDiagA:cross(halfDiagB) == 0 then
        return segment.centered(p0, p1, segment.longer(halfDiagA, halfDiagB)) == 0
    end
    local E0 = halfDiagA + halfDiagB
    local E1 = halfDiagA - halfDiagB
    local P = p0 - p1 + halfDiagA
    local _den = E0.y * E1.x - E0.x * E1.y
    local s = (P.y * E1.x - P.x * E1.y) / _den
    local t = (P.x * E0.y - P.y * E0.x) / _den
    return 0 < s and s < 1 and 0 < t and t < 1
end

---
---@param p0 math.vec2
---@param halfW number
---@param halfH number
---@param rot number
---@param p1 math.vec2
---@param r number
---@return boolean
function M.OBB_Circle(p0, halfW, halfH, rot, p1, r)
    if halfW == 0 or halfH == 0 then
        return segment.centered(p1, p0, segment.half(halfW, halfH, rot)) <= r
    end
    local tSin, tCos = SinCos(rot)
    local d = p0 - p1
    local dw = math.max(0, math.abs(tCos * d.x + tSin * d.y) - halfW)
    local dh = math.max(0, math.abs(-tSin * d.x + tCos * d.y) - halfH)
    return r * r >= dh * dh + dw * dw
end

---
---@param p0 math.vec2
---@param halfW0 number
---@param halfH0 number
---@param rot0 number
---@param p1 math.vec2
---@param halfW1 number
---@param halfH1 number
---@param rot1 number
---@return boolean
function M.OBB_OBB(p0, halfW0, halfH0, rot0, p1, halfW1, halfH1, rot1)
    if halfW0 == 0 and halfH0 == 0 then return M.OBB_Circle(p1, halfW1, halfH1, rot1, p0, 0) end
    if halfW1 == 0 and halfH1 == 0 then return M.OBB_Circle(p0, halfW0, halfH0, rot0, p1, 0) end
    local tSin0, tCos0 = SinCos(rot0)
    local tSin1, tCos1 = SinCos(rot1)
    local e = {
        vec2(tCos0, tSin0), vec2(-tSin0, tCos0),
        vec2(tCos1, tSin1), vec2(-tSin1, tCos1)
    }
    if halfW0 == 0 or halfH0 == 0 or halfW1 == 0 or halfH1 == 0 then
        local w0, h0 = e[1] * halfW0, e[2] * halfH0
        local w1, h1 = e[3] * halfW1, e[4] * halfH1
        return M.Parallelogram_Parallelogram(p0, w0 + h0, w0 - h0, p1, w1 + h1, w1 - h1)
    end
    local projOther = { halfW0, halfH0, halfW1, halfH1 }
    local d = p0 - p1
    for i = 1, 4 do
        --3311
        local ii = 3 - math.floor((i - 1) / 2) * 2
        local v0 = e[ii] * projOther[ii]
        local v1 = e[ii + 1] * projOther[ii + 1]
        local ex = e[i].x
        local ey = e[i].y
        local projHalfDiag = math.max(
                math.abs(ex * (v0.x + v1.x) + ey * (v0.y + v1.y)),
                math.abs(ex * (v0.x - v1.x) + ey * (v0.y - v1.y))
        )
        if (projHalfDiag + projOther[i] < math.abs(ex * d.x + ey * d.y)) then
            return false
        end
    end
    return true
end

---
---@param p0 math.vec2
---@param halfW0 number
---@param halfH0 number
---@param rot0 number
---@param p1 math.vec2
---@param rot1 number
---@return boolean
function M.OBB_Line(p0, halfW0, halfH0, rot0, p1, rot1)
    local tSin0, tCos0 = SinCos(rot0)
    local tSin1, tCos1 = SinCos(rot1)
    local e00 = vec2(tCos0, tSin0)
    local e01 = vec2(-tSin0, tCos0)
    local halfDiag0 = e00 * halfW0 + e01 * halfH0
    local halfDiag1 = e00 * halfW0 - e01 * halfH0
    local eProj = vec2(-tSin1, tCos1)
    local halfProj = math.max(
            math.abs(eProj:dot(halfDiag0)),
            math.abs(eProj:dot(halfDiag1)))
    local d = distance.line(p0, p1, eProj)
    return d <= halfProj
end

---
---@param p math.vec2
---@param halfW number
---@param halfH number
---@param rot number
---@param A math.vec2
---@param B math.vec2
---@param C math.vec2
---@return boolean
function M.OBB_Triangle(p, halfW, halfH, rot, A, B, C)
    if halfW == 0 or halfH == 0 then
        local h = segment.half(halfW, halfH, rot)
        return segment.triangle(p - h, p + h, A, B, C)
    end
    local tSin, tCos = SinCos(rot)
    local hw = vec2(tCos * halfW, tSin * halfW)
    local hh = vec2(-tSin * halfH, tCos * halfH)
    local v0 = p + hw + hh
    local v1 = p + hw - hh
    local v2 = p - hw - hh
    local v3 = p - hw + hh
    return M.Triangle_Triangle(A, B, C, v0, v1, v2) or M.Triangle_Triangle(A, B, C, v0, v3, v2)
end

---
---@param p0 math.vec2
---@param halfW number
---@param halfH number
---@param rot0 number
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot1 number
---@return boolean
function M.OBB_Diamond(p0, halfW, halfH, rot0, p1, a, b, rot1)
    if a == 0 or b == 0 then return M.OBB_OBB(p0, halfW, halfH, rot0, p1, a, b, rot1) end
    if halfW == 0 and halfH == 0 then return M.Circle_Diamond(p0, 0, p1, a, b, rot1) end
    local tSin0, tCos0 = SinCos(rot0)
    local tSin1, tCos1 = SinCos(rot1)
    local hw = vec2(tCos0 * halfW, tSin0 * halfW)
    local hh = vec2(-tSin0 * halfH, tCos0 * halfH)
    return M.Parallelogram_Parallelogram(
            p0, hw + hh, hw - hh,
            p1, vec2(tCos1 * a, tSin1 * a), vec2(-tSin1 * b, tCos1 * b))
end

---
---@param p0 math.vec2
---@param halfW number
---@param halfH number
---@param rot0 number
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot1 number
---@return boolean
function M.OBB_Ellipse(p0, halfW, halfH, rot0, p1, a, b, rot1)
    if a == 0 or b == 0 then
        return M.OBB_OBB(p0, halfW, halfH, rot0, p1, a, b, rot1)
    end
    if halfW == 0 or halfH == 0 then
        local h = segment.half(halfW, halfH, rot0)
        return segment.ellipse(p0 - h, p0 + h, p1, a, b, rot1)
    end
    if (a == b) then
        return M.OBB_Circle(p0, halfW, halfH, rot0, p1, a)
    end
    local tSin0, tCos0 = SinCos(rot0)
    local tSin1, tCos1 = SinCos(rot1)
    local e00 = vec2(tCos0, tSin0)
    local e01 = vec2(-tSin0, tCos0)
    local e11 = vec2(-tSin1, tCos1)
    local f = e11 * (a / b - 1)
    local p0_ = p0 + f * distance.line_signed(p0, p1, e11)
    local tmp = e00 * halfW + p0
    local vDiag0 = tmp + e01 * halfH
    local vDiag1 = tmp - e01 * halfH
    local vDiag0_ = vDiag0 + f * distance.line_signed(vDiag0, p1, e11)
    local vDiag1_ = vDiag1 + f * distance.line_signed(vDiag1, p1, e11)
    local halfDiag0_ = vDiag0_ - p0_
    local halfDiag1_ = vDiag1_ - p0_
    local d = distance.parallelogram(p1, p0_, halfDiag0_, halfDiag1_)
    return d <= a
end

---
---@param p0 math.vec2
---@param r number
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot number
---@return boolean
function M.Circle_Ellipse(p0, r, p1, a, b, rot)
    if r == 0 and a > 0 and b > 0 then
        return segment.ellipse(p0, p0, p1, a, b, rot)
    end
    return distance.ellipse(p0, p1, a, b, rot) <= r
end

---
---@param p0 math.vec2
---@param r number
---@param p1 math.vec2
---@param a number
---@param b number
---@param rot number
---@return boolean
function M.Circle_Diamond(p0, r, p1, a, b, rot)
    if r == 0 and a > 0 and b > 0 then
        local p = (p0 - p1):getRotated(-rot)
        return math.abs(p.x) / a + math.abs(p.y) / b <= 1
    end
    return distance.diamond(p0, p1, a, b, rot) <= r
end

---
---@param p math.vec2
---@param r number
---@param A math.vec2
---@param B math.vec2
---@param C math.vec2
---@return boolean
function M.Circle_Triangle(p, r, A, B, C)
    if r == 0 then return segment.inTriangle(p, A, B, C) end
    return distance.triangle(p, A, B, C) <= r
end

---
---@param p0 math.vec2
---@param a0 number
---@param b0 number
---@param rot0 number
---@param p1 math.vec2
---@param a1 number
---@param b1 number
---@param rot1 number
---@return boolean
function M.Ellipse_Ellipse(p0, a0, b0, rot0, p1, a1, b1, rot1)
    if a0 == 0 or b0 == 0 then
        return M.OBB_Ellipse(p0, a0, b0, rot0, p1, a1, b1, rot1)
    end
    if a1 == 0 or b1 == 0 then
        return M.OBB_Ellipse(p1, a1, b1, rot1, p0, a0, b0, rot0)
    end
    if (a0 == b0) then
        return M.Circle_Ellipse(p0, a0, p1, a1, b1, rot1)
    end
    if (a1 == b1) then
        return M.Circle_Ellipse(p1, a1, p0, a0, b0, rot0)
    end
    local s, c = SinCos(rot1 - rot0)
    local c2 = c * c
    local s2 = s * s
    local sc = s * c
    local a_ = 1 / (a1 * a1)
    local b_ = 1 / (b1 * b1)
    local m00 = (a_ * c2 + b_ * s2) * (a0 * a0)
    local m11 = (b_ * c2 + a_ * s2) * (b0 * b0)
    local m01 = (a_ - b_) * sc * (a0 * b0)
    local sum = m00 + m11
    local tmp = m00 - m11
    local dif = math.sqrt(tmp * tmp + 4 * m01 * m01)
    local tanv = 2 * m01 / (dif + m00 - m11)
    local s0, c0 = SinCos(-rot0)
    local d = p1 - p0
    local d_ = vec2(d.x * c0 - d.y * s0, d.y * c0 + d.x * s0)
    d_.x = d_.x / a0
    d_.y = d_.y / b0
    return distance.ellipse(
            vec2.zero(), d_,
            math.sqrt(2 / (sum + dif)), math.sqrt(2 / (sum - dif)), math.atan(tanv)) <= 1
end

---
---@param p0 math.vec2
---@param a0 number
---@param b0 number
---@param rot0 number
---@param p1 math.vec2
---@param a1 number
---@param b1 number
---@param rot1 number
---@return boolean
function M.Ellipse_Diamond(p0, a0, b0, rot0, p1, a1, b1, rot1)
    if a0 == 0 or b0 == 0 then
        return M.OBB_Diamond(p0, a0, b0, rot0, p1, a1, b1, rot1)
    end
    if a1 == 0 or b1 == 0 then
        return M.OBB_Ellipse(p1, a1, b1, rot1, p0, a0, b0, rot0)
    end
    if (a0 == b0) then
        return M.Circle_Diamond(p0, a0, p1, a1, b1, rot1)
    end
    local s, c = SinCos(rot1 - rot0)
    local fac = a0 / b0
    local p = (p1 - p0):getRotated(-rot0)
    p.y = p.y * fac
    return distance.parallelogram(
            vec2.zero(), p, vec2(c * a1, s * a1 * fac), vec2(-s * b1, c * b1 * fac)) <= a0
end

---
---@param p math.vec2
---@param a number
---@param b number
---@param rot number
---@param A math.vec2
---@param B math.vec2
---@param C math.vec2
---@return boolean
function M.Ellipse_Triangle(p, a, b, rot, A, B, C)
    if a == 0 or b == 0 then
        local h = segment.half(a, b, rot)
        return segment.triangle(p - h, p + h, A, B, C)
    end
    if (B - A):cross(C - A) == 0 then
        return segment.ellipse(A, B, p, a, b, rot) or segment.ellipse(B, C, p, a, b, rot) or
               segment.ellipse(C, A, p, a, b, rot)
    end
    if (a == b) then
        return M.Circle_Triangle(p, a, A, B, C)
    end
    local s, c = SinCos(-rot)
    local fac = a / b
    local PA = A - p
    local PB = B - p
    local PC = C - p
    local A_ = vec2(PA.x * c - PA.y * s, (PA.y * c + PA.x * s) * fac)
    local B_ = vec2(PB.x * c - PB.y * s, (PB.y * c + PB.x * s) * fac)
    local C_ = vec2(PC.x * c - PC.y * s, (PC.y * c + PC.x * s) * fac)
    return M.Point_Triangle(vec2.zero(), A_, B_, C_)
end

---
---@param A0 math.vec2
---@param B0 math.vec2
---@param A1 math.vec2
---@param B1 math.vec2
---@return boolean
function M.Segment_Segment(A0, B0, A1, B1)
    return segment.intersects(A0, B0, A1, B1)
end

---
---@param A0 math.vec2
---@param B0 math.vec2
---@param C0 math.vec2
---@param A1 math.vec2
---@param B1 math.vec2
---@param C1 math.vec2
---@return boolean
function M.Triangle_Triangle(A0, B0, C0, A1, B1, C1)
    -- Test every edge, including a triangle reduced to one segment or point.
    return segment.triangle(A0, B0, A1, B1, C1) or segment.triangle(B0, C0, A1, B1, C1) or
           segment.triangle(C0, A0, A1, B1, C1) or segment.inTriangle(A1, A0, B0, C0)
end

---
---@param p0 math.vec2
---@param halfDiagA0 math.vec2
---@param halfDiagB0 math.vec2
---@param p1 math.vec2
---@param halfDiagA1 math.vec2
---@param halfDiagB1 math.vec2
---@return boolean
function M.Parallelogram_Parallelogram(p0, halfDiagA0, halfDiagB0, p1, halfDiagA1, halfDiagB1)
    local d = p1 - p0
    local function separated(axis)
        local r0 = math.max(math.abs(axis:dot(halfDiagA0)), math.abs(axis:dot(halfDiagB0)))
        local r1 = math.max(math.abs(axis:dot(halfDiagA1)), math.abs(axis:dot(halfDiagB1)))
        return r0 + r1 < math.abs(axis:dot(d))
    end
    if halfDiagA0:cross(halfDiagB0) == 0 or halfDiagA1:cross(halfDiagB1) == 0 then
        if separated(vec2(1, 0)) or separated(vec2(0, 1)) then return false end
    end
    -- A zero-length edge cannot separate the shapes. No normalization is needed.
    return not (separated((halfDiagA0 + halfDiagB0):getPerp()) or
                separated((halfDiagA0 - halfDiagB0):getPerp()) or
                separated((halfDiagA1 + halfDiagB1):getPerp()) or
                separated((halfDiagA1 - halfDiagB1):getPerp()))
end

---
---@param p0 math.vec2
---@param a0 number
---@param b0 number
---@param rot0 number
---@param p1 math.vec2
---@param a1 number
---@param b1 number
---@param rot1 number
---@return boolean
function M.Diamond_Diamond(p0, a0, b0, rot0, p1, a1, b1, rot1)
    if a0 == 0 or b0 == 0 then return M.OBB_Diamond(p0, a0, b0, rot0, p1, a1, b1, rot1) end
    if a1 == 0 or b1 == 0 then return M.OBB_Diamond(p1, a1, b1, rot1, p0, a0, b0, rot0) end
    local tSin0, tCos0 = SinCos(rot0)
    local tSin1, tCos1 = SinCos(rot1)
    return M.Parallelogram_Parallelogram(
            p0, vec2(tCos0 * a0, tSin0 * a0), vec2(-tSin0 * b0, tCos0 * b0),
            p1, vec2(tCos1 * a1, tSin1 * a1), vec2(-tSin1 * b1, tCos1 * b1))
end

---
---@param p math.vec2
---@param a number
---@param b number
---@param rot number
---@param A math.vec2
---@param B math.vec2
---@param C math.vec2
---@return boolean
function M.Diamond_Triangle(p, a, b, rot, A, B, C)
    if a == 0 or b == 0 then
        local h = segment.half(a, b, rot)
        return segment.triangle(p - h, p + h, A, B, C)
    end
    local tSin, tCos = SinCos(rot)
    local hd0 = vec2(tCos * a, tSin * a)
    local hd1 = vec2(-tSin * b, tCos * b)
    local v0 = p + hd0
    local v1 = p + hd1
    local v2 = p - hd0
    local v3 = p - hd1
    return M.Triangle_Triangle(A, B, C, v0, v1, v2) or M.Triangle_Triangle(A, B, C, v0, v3, v2)
end

---
---@param p0 math.vec2
---@param r number
---@param p1 math.vec2
---@param rot number
---@return boolean
function M.Line_Circle(p0, r, p1, rot)
    local tSin0, tCos0 = SinCos(rot)
    return distance.line(p0, p1, vec2(-tSin0, tCos0)) <= r
end

return M
