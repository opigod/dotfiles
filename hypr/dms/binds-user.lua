-- Your keybinds. dms setup never overwrites this file.
-- Loaded after binds.lua: binding a stock key here replaces it, hl.unbind("SUPER + X") frees it.
-- Saving in the DMS keybind editor rewrites this file and keeps only hl.bind/hl.unbind lines.

hl.unbind("SUPER + SHIFT + Tab")
hl.bind("SUPER + SHIFT + Tab", hl.dsp.exec_cmd("dms ipc call wallhavenCarousel toggle"), { description = "Wallhaven Carousel" })
hl.unbind("ALT + Print")
hl.unbind("CTRL + Print")
hl.unbind("CTRL + SUPER + mouse_up")
hl.unbind("Print")
hl.unbind("SUPER + CTRL + mouse_down")
hl.unbind("SUPER + CTRL + mouse_up")
hl.unbind("SUPER + CTRL + down")
