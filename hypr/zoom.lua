-- KDE/KineticWE-style screen magnifier on CTRL + SUPER + scroll wheel.
-- The pointer stays in the middle of the screen and the view follows it.
-- Scroll up zooms in, down zooms out.
--
-- Hyprland's own zoom blit is bilinear. The zoom-xbrz plugin replaces that
-- blit with KineticWE/KWin's xBRZ pattern upscaler so text stays sharp.

local MIN_ZOOM = 1.0
local MAX_ZOOM = 10.0
local ZOOM_STEP = 1.2
local PLUGIN = (os.getenv("HOME") or "") .. "/.config/hypr/plugins/zoom-xbrz/zoom-xbrz.so"

local plugin_file = io.open(PLUGIN, "r")
if plugin_file then
	plugin_file:close()
	hl.plugin.load(PLUGIN)
end

hl.config({
	cursor = {
		-- Keep the pointer centered instead of only panning at screen edges.
		zoom_rigid = true,
		zoom_detached_camera = false,
		-- xBRZ samples the source texture itself; keep bilinear as the base.
		zoom_disable_aa = false,
	},
	binds = {
		-- KineticWE/KWin has no wheel-bind cooldown. Any delay here both
		-- throttles the zoom and lets the skipped wheel notches reach the
		-- focused app, so every notch must be consumed by the zoom bind.
		scroll_event_delay = 0,
	},
})

-- KWin animates a 1.2x step over 150 * 1.2 = 180 ms; without overriding this
-- leaf it inherits the slow global animation (speed 8) and smears every step.
hl.animation({ leaf = "zoomFactor", enabled = true, speed = 1.8, bezier = "default" })

local function set_zoom(factor)
	factor = math.max(MIN_ZOOM, math.min(MAX_ZOOM, factor))
	hl.config({ cursor = { zoom_factor = factor } })
end

local function zoom_by(scale)
	local current = hl.get_config("cursor.zoom_factor") or MIN_ZOOM
	set_zoom(current * scale)
end

hl.bind("SUPER + CTRL + mouse_up", function()
	zoom_by(ZOOM_STEP)
end, { description = "Zoom in" })

hl.bind("SUPER + CTRL + mouse_down", function()
	zoom_by(1 / ZOOM_STEP)
end, { description = "Zoom out" })
