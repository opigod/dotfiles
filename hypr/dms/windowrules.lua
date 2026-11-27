-- DMS Window Rules — managed by Dux Modular Shell
-- Do not edit manually; changes may be overwritten

-- DMS-RULE: id=dms-floating-windows, name=DMS Floating Windows
hl.window_rule({ match = { class = "^(dev\\.duxlabs\\.shell|com\\.danklinux\\.dms)$" }, float = true })

-- DMS-RULE: id=wr_1795265409552222531, name=qalsheet
hl.window_rule({ match = { class = "^qalsheet$" }, float = true, opacity = 0.8 })

-- DMS-RULE: id=wr_1795265487463859093, name=xdm-app
hl.window_rule({ match = { class = "^xdm-app$" }, float = true, opacity = 0.8 })

-- DMS-RULE: id=dms-window-opaque, name=DMS Window Opaque
hl.window_rule({ match = { class = "^(dev\\.duxlabs\\.shell|com\\.danklinux\\.dms)$" }, opaque = true })
