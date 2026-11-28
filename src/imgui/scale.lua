local M = {}
local baseSizes, currentInterface, currentFont, currentDpiScale

-- Public size fields changed by ImGuiStyle::ScaleAllSizes().
local sizeFields = {
    'WindowPadding', 'WindowRounding', 'WindowBorderSize', 'WindowMinSize', 'WindowBorderHoverPadding',
    'ChildRounding', 'ChildBorderSize', 'PopupRounding', 'PopupBorderSize',
    'FramePadding', 'FrameBorderSize', 'FrameRounding', 'ItemSpacing', 'ItemInnerSpacing', 'CellPadding',
    'TouchExtraPadding', 'IndentSpacing', 'ColumnsMinSpacing', 'ScrollbarSize', 'ScrollbarRounding',
    'ScrollbarPadding', 'GrabMinSize', 'GrabRounding', 'LogSliderDeadzone', 'ImageRounding', 'ImageBorderSize',
    'TabRounding', 'TabBorderSize', 'TabMinWidthBase', 'TabMinWidthShrink', 'TabCloseButtonMinWidthSelected',
    'TabCloseButtonMinWidthUnselected', 'TabBarBorderSize', 'TabBarOverlineSize', 'TreeLinesSize',
    'TreeLinesRounding', 'MenuItemRounding', 'SelectableRounding', 'DragDropTargetRounding',
    'DragDropTargetBorderSize', 'DragDropTargetPadding', 'ColorMarkerSize', 'InputTextCursorSize',
    'SeparatorSize', 'SeparatorTextBorderSize', 'SeparatorTextPadding', 'DockingSeparatorSize',
    'DisplayWindowPadding', 'DisplaySafeAreaPadding', 'MouseCursorScale',
}

local function isPercent(value, minimum, maximum)
    return type(value) == 'number' and value >= minimum and value <= maximum and value % 1 == 0
end

function M.normalizeInterface(value)
    return isPercent(value, 75, 400) and value or 0
end

function M.normalizeFont(value)
    return isPercent(value, 50, 200) and value or 100
end

local function positive(value)
    if type(value) == 'number' and value > 0 and value < math.huge then return value end
end

local function displayScale(info, platform)
    if not info then return nil end
    if platform == 'ios' then
        -- The mobile ImGui backend uses surface pixels for its window coordinates.
        return positive(info.devicePixelRatio)
    end
    local content = info.contentScale
    local factor = content and positive(content.x)
    if factor then return factor end
    local logical = info.logicalDpi
    local dpi = logical and positive(logical.x)
    if dpi then return dpi / (platform == 'android' and 160 or 96) end
end

local function resolveDisplayScale()
    local platform = lstg.GetPlatform()
    -- On macOS the backend already renders window coordinates at Retina density.
    if platform == 'mac' then return 1 end

    local mobile = platform == 'android' or platform == 'ios'
    local view = cc.Director:getInstance():getRenderView()
    local factor = view and view.getCurrentDisplayInfo and displayScale(view:getCurrentDisplayInfo(), platform)
    if not factor and cc.Display then
        factor = displayScale(cc.Display:getPrimaryDisplayInfo(), platform)
    end
    return math.min(4, math.max(0.75, factor or (mobile and 1.5 or 1)))
end

function M.getCurrentScales()
    return currentInterface or 1, currentFont or 1
end

function M.getDisplayScale()
    return currentDpiScale or 1
end

function M.applyPreferences(preferences)
    local dpiScale = resolveDisplayScale()
    local interfacePercent = M.normalizeInterface(preferences and preferences.imgui_scale)
    local interface = interfacePercent == 0 and dpiScale or interfacePercent / 100
    local font = M.normalizeFont(preferences and preferences.imgui_font_scale) / 100
    local style = imgui.getStyle()
    if interface ~= currentInterface then
        -- Undo ImGui's internal scale, then restore the original public sizes.
        -- ScaleAllSizes rounds dimensions, so scaling from the current sizes would accumulate errors.
        if currentInterface and currentInterface ~= 1 then style:scaleAllSizes(1 / currentInterface) end
        for field, value in pairs(baseSizes) do style[field] = value end
        if interface ~= 1 then style:scaleAllSizes(interface) end
    end
    style.FontScaleDpi = dpiScale
    style.FontScaleMain = font
    if interface ~= currentInterface or font ~= currentFont then
        lstg.SystemLog(('ImGui scaling: interface=%g%%, font=%g%%'):format(interface * 100, font * 100))
    end
    currentInterface, currentFont = interface, font
    currentDpiScale = dpiScale
end

function M.initializeStyle()
    if baseSizes then return end
    local style = imgui.getStyle()
    style.DisplaySafeAreaPadding = cc.p(30, 30)
    style.TabBorderSize = 1
    style.TabRounding = 0
    style.ScrollbarRounding = 0
    baseSizes = {}
    for _, field in ipairs(sizeFields) do baseSizes[field] = style[field] end
    M.applyPreferences(setting)
end

return M
