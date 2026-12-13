--!strict
-- ExtendedShops: loads the mod's logo into the game as the picture dictionary "extshops_pause" (VISE 0.5.0
-- vise.gameui.picture_load). ExtendedShops.asi points its own pause menu row's icon at that name. Without this
-- script the row shows no icon picture of its own; nothing else depends on it.
local NAME = "extshops_pause"
local FILE = "ExtendedShops/pause_icon.png"

local done = false
local tries = 0
local wait_s = 0.0

vise.on_tick(function(dt: number)
    if done then
        return
    end
    wait_s -= dt
    if wait_s > 0 then
        return
    end
    wait_s = 2.0
    tries += 1
    if tries > 90 then
        done = true
        vise.log("ExtendedShops pause icon: gave up, the game's picture store never became ready")
        return
    end
    local ui = (vise :: any).gameui
    if type(ui) ~= "table" or type(ui.picture_load) ~= "function" then
        done = true
        vise.log("ExtendedShops pause icon: this VISE has no picture_load (needs 0.5.0 or newer)")
        return
    end
    if not ui.available() then
        return
    end
    local key, why = ui.picture_load(FILE, NAME)
    if type(key) == "string" then
        done = true
        vise.log("ExtendedShops pause icon: loaded as '" .. NAME .. "', key " .. key)
    elseif tries % 10 == 1 then
        vise.log("ExtendedShops pause icon: not loaded yet: " .. tostring(why))
    end
end)
