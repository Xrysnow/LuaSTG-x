---@class (partial) cc.FileDialog
local dialog = cc.FileDialog

---Each factory returns a fresh filter. Callers can customize its label and types.
---@class cc.FileDialogFilters
local filters = {}

---Create a filter for images.
---@return cc.FileDialogFilter
function filters.image()
    return {
        label = "Images",
        extensions = { "png", "jpg", "jpeg", "gif", "webp", "bmp" },
        mimeTypes = { "image/png", "image/jpeg", "image/gif", "image/webp", "image/bmp" },
    }
end

---Create a filter for audio files.
---@return cc.FileDialogFilter
function filters.audio()
    return {
        label = "Audio",
        extensions = { "wav", "mp3", "ogg", "flac", "m4a" },
        mimeTypes = { "audio/wav", "audio/x-wav", "audio/mpeg", "audio/ogg", "audio/flac", "audio/mp4" },
    }
end

---Create a filter for video files.
---@return cc.FileDialogFilter
function filters.video()
    return {
        label = "Video",
        extensions = { "mp4", "mov", "webm" },
        mimeTypes = { "video/mp4", "video/quicktime", "video/webm" },
    }
end

---Create a filter for fonts.
---@return cc.FileDialogFilter
function filters.font()
    return {
        label = "Fonts",
        extensions = { "ttf", "otf", "ttc" },
        mimeTypes = { "font/ttf", "font/otf", "font/collection" },
    }
end

---Create a filter for plain text.
---@return cc.FileDialogFilter
function filters.text()
    return { label = "Text files", extensions = { "txt" }, mimeTypes = { "text/plain" },
        appleTypeIdentifiers = { "public.plain-text" } }
end

---Create a filter for JSON documents.
---@return cc.FileDialogFilter
function filters.json()
    return { label = "JSON", extensions = { "json" }, mimeTypes = { "application/json" },
        appleTypeIdentifiers = { "public.json" } }
end

---Create a filter for Lua scripts.
---@return cc.FileDialogFilter
function filters.lua()
    -- Some providers assign Lua scripts a generic text or binary MIME type.
    return { label = "Lua scripts", extensions = { "lua" } }
end

---Create a filter for ZIP archives.
---@return cc.FileDialogFilter
function filters.zip()
    return { label = "ZIP archives", extensions = { "zip" }, mimeTypes = { "application/zip" },
        appleTypeIdentifiers = { "public.zip-archive" } }
end

dialog.filters = filters

local function open(multiple, filter, callback)
    if type(filter) == "function" and callback == nil then
        callback, filter = filter, nil
    end
    return dialog.openFiles({
        allowMultiple = multiple,
        allowAllFiles = filter == nil,
        filters = { filter },
    }, callback)
end

---Select one file using the optional filter.
---@overload fun(callback: fun(result: cc.SelectionResult)): cc.DialogRequest?, cc.FileDialogError?
---@param filter cc.FileDialogFilter|nil
---@param callback fun(result: cc.SelectionResult)
---@return cc.DialogRequest? request
---@return cc.FileDialogError? error Immediate submission failure.
function dialog.openFile(filter, callback)
    return open(false, filter, callback)
end

---Select multiple files using the optional filter.
---@overload fun(callback: fun(result: cc.SelectionResult)): cc.DialogRequest?, cc.FileDialogError?
---@param filter cc.FileDialogFilter|nil
---@param callback fun(result: cc.SelectionResult)
---@return cc.DialogRequest? request
---@return cc.FileDialogError? error Immediate submission failure.
function dialog.openMultiple(filter, callback)
    return open(true, filter, callback)
end

---Select a directory with default picker options.
---@param callback fun(result: cc.SelectionResult)
---@return cc.DialogRequest? request
---@return cc.FileDialogError? error Immediate submission failure.
function dialog.openFolder(callback)
    return dialog.pickFolder({}, callback)
end

---Export a document with a suggested filename.
---@param source cc.Document
---@param suggestedName string
---@param callback fun(result: cc.ExportResult)
---@return cc.DialogRequest? request
---@return cc.FileDialogError? error Immediate submission failure.
function dialog.exportAs(source, suggestedName, callback)
    return dialog.exportFile({ suggestedName = suggestedName }, source, callback)
end

return dialog
