# AGENTS.md — Bonno (robot-s3-st7735)

## Animation rule

Every visual change on Bonno's display must be an interpolated transition. Never hard-cut or jump per tick: shape, size, position, gaze, lids, blink, props (ball, zzz, book, cat, pan, food, steam), colors, and show/hide (fade, not instant).

- Logic ticks (idle activities, 50 ms) set **targets**; the 25 ms motion tick eases the **shown** values toward them (`EaseToward`, `StepMotion` in `eyes_display.cc`).
- New animations follow the same pattern: add a target and a shown value, never write final values straight to LVGL objects from a logic tick.
- Show/hide uses opacity fades; set `LV_OBJ_FLAG_HIDDEN` only after a fade-out completes. Do not use layered opacity (no full-screen temporary buffers): internal RAM is tight (min ~45 KB).
- A new or changed animation must be mirrored in the config app preview (`tools/bono-config/preview_engine.js` and `preview_render.js`) with the same constants and integer math, and its tests updated.
