local native = cc.gamepad

---Shortcuts to the current Director's gamepad service. Native enums are available on this table.
---@class cocos.Gamepad
---@field frame fun(): cc.gamepad.Frame Borrow the current frame until the next input update.
---@field importMappings fun(utf8: string, source?: cc.gamepad.MappingSource): cc.gamepad.ImportReport Import SDL mapping lines.
---@field mappingFor fun(id: integer): string?, cc.gamepad.Error? Read the mapping selected for a connection.
---@field watchRaw fun(id: integer): cc.gamepad.Subscription?, cc.gamepad.Error? Keep the subscription to receive raw input.
---@field subscribeSensor fun(id: integer, sensor: cc.gamepad.Sensor, depth: integer): cc.gamepad.Subscription?, cc.gamepad.Error? Keep the newest samples per frame (largest active depth, 1–4096). InputGap reports the sensor and loss count.
---@field rumble fun(id: integer, low: number, high: number, durationMs: integer): integer?, cc.gamepad.Error? Set body motor strengths (0–1). A zero duration stops both.
---@field triggerRumble fun(id: integer, left: number, right: number, durationMs: integer): integer?, cc.gamepad.Error? Queue independent trigger motor strengths (0–1).
---@field rgb fun(id: integer, r: integer, g: integer, b: integer): integer?, cc.gamepad.Error? Set the controller light using 8-bit RGB components.
---@field playerLights fun(id: integer, mask: integer): integer?, cc.gamepad.Error? Set the supported player indicator bits.
---@field adaptiveTrigger fun(id: integer, side: cc.gamepad.Side, mode: cc.gamepad.TriggerMode, start: number, strength: number, hz: number): integer?, cc.gamepad.Error? Configure one trigger using the pad's reported limits.
---@field stop fun(id: integer, channel?: cc.gamepad.Channel): integer?, cc.gamepad.Error? Stop feedback on the selected channel or on all channels by default.
local Gamepad = setmetatable({}, { __index = native })

local function service()
    return cc.Director:getInstance():getGamepads()
end

for _, name in ipairs({
    'frame', 'importMappings', 'mappingFor', 'watchRaw', 'subscribeSensor',
    'rumble', 'triggerRumble', 'rgb', 'playerLights', 'adaptiveTrigger', 'stop',
}) do
    Gamepad[name] = function(...)
        local pads = service()
        return pads[name](pads, ...)
    end
end

local function status(err)
    if err == native.Error.None then return true end
    return nil, err
end

---Reserve a logical player slot for this connection. A nil slot releases it.
---@param id integer
---@param slot integer?
---@return true? success
---@return cc.gamepad.Error? error
function Gamepad.assignPlayer(id, slot)
    return status(service():assignPlayer(id, slot))
end

---Release this connection's logical player slot.
---@param id integer
---@return true? success
---@return cc.gamepad.Error? error
function Gamepad.clearPlayer(id)
    return status(service():clearPlayer(id))
end

local function mappingResult(result)
    local change = result.change
    local code = change == native.MappingChange.Added and 1
        or change == native.MappingChange.Error and -1 or 0
    return code, result.diagnostics
end

---Import an SDL mapping line. Returns 1 for an addition, -1 for an error, or 0 otherwise, followed by diagnostics.
---@overload fun(line: string, source?: cc.gamepad.MappingSource): integer, cc.gamepad.Diagnostic[]
function Gamepad.addGamepadMapping(...)
    return mappingResult(service():addGamepadMapping(...))
end

---Apply SDL binding fields to the connection's current input layout. Returns the same code and diagnostics as addGamepadMapping.
---Prefix fields with "inherit:1," to keep unedited outputs of the default mapping. Empty fields restore defaults.
---@overload fun(id: integer, layoutId: string, bindingFields: string): integer, cc.gamepad.Diagnostic[]
function Gamepad.setLocalBindings(...)
    return mappingResult(service():setLocalBindings(...))
end

---Create a grip waveform handle from a static or independently reopenable source. Call play() to start it.
---@param id integer
---@param source cc.AudioSource
---@return cc.gamepad.HapticPlayback? playback
---@return cc.gamepad.Error? error
function Gamepad.createHapticPlayback(id, source)
    if source == nil then return nil, native.Error.InvalidArgument end
    return service():createHapticPlayback(id, source)
end

---@alias cocos.GamepadEventIterator fun(): cc.gamepad.GamepadEvent?, cc.gamepad.Error?

---Create a Lua iterator over this frame. An expired frame can report StaleFrame when creating or advancing it.
---@param frame cc.gamepad.Frame
---@return cocos.GamepadEventIterator? iterator
---@return cc.gamepad.Error? error
function Gamepad.events(frame)
    local cursor, err = frame:events()
    if not cursor then return nil, err end
    return function() return cursor:next() end
end

return Gamepad
