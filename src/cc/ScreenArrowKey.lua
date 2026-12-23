local M = {}
local listener
local updateNode
local loc_begin
local loc_end
local keytosend
local keysent
M.LastMove = { x = 0, y = 0 }

local director = cc.Director:getInstance()
local function sendKeyEvent(keyCode, isPressed)
    director:getEventDispatcher():dispatchKeyboardEvent(keyCode, isPressed)
end

local function sendKey(keyCode)
    if keytosend or keysent then
        return
    end
    keytosend = keyCode
    keysent = false
end

function M.start()
    if not listener then
        listener = cc.EventListenerTouchOneByOne:create()
        listener:setSwallowTouches(false)

        listener:setTouchBeganCallback(function(touch, event)
            local loc = touch:getLocation()
            loc_begin = loc
            return true
        end)

        listener:setTouchEndedCallback(function(touch, event)
            if not loc_begin then
                return false
            end
            local loc = touch:getLocation()
            loc_end = loc
            local dx, dy = loc_end.x - loc_begin.x, loc_end.y - loc_begin.y
            local adx, ady = math.abs(dx), math.abs(dy)
            if adx > 10 or ady > 10 then
                if adx > ady then
                    if dx > 0 then
                        sendKey(setting.keys.right)
                    else
                        sendKey(setting.keys.left)
                    end
                else
                    if dy > 0 then
                        sendKey(setting.keys.up)
                    else
                        sendKey(setting.keys.down)
                    end
                end
            end
            M.LastMove = { x = dx, y = dy }
            return true
        end)

        director:getEventDispatcher():addEventListenerWithFixedPriority(listener, 1)
        -- Follow the scene lifecycle without replacing the scene's own update.
        updateNode = cc.Node:create()
        director:getRunningScene():addChild(updateNode)
        updateNode:scheduleUpdate(M.update)
    end
end

function M.finish()
    if listener then
        director:getEventDispatcher():removeEventListener(listener)
        if not tolua.isnull(updateNode) then
            updateNode:removeFromParent()
        end
        listener, updateNode = nil, nil
        if keysent then
            sendKeyEvent(keytosend, false)
        end
        keytosend = nil
        keysent = false
    end
end

function M.update()
    if keytosend then
        if not keysent then
            sendKeyEvent(keytosend, true)
            keysent = true
        else
            sendKeyEvent(keytosend, false)
            keytosend = nil
            keysent = false
        end
    end
end

return M
