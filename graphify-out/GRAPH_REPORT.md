# Graph Report - .bonno-src  (2026-12-14)

## Corpus Check
- Corpus is ~23,476 words - fits in a single context window. You may not need a graph.

## Summary
- 393 nodes · 665 edges · 17 communities (14 shown, 3 thin omitted)
- Extraction: 88% EXTRACTED · 12% INFERRED · 0% AMBIGUOUS · INFERRED: 81 edges (avg confidence: 0.8)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- Eyes Idle Activities
- Config Loader (firmware)
- LVGL Scene Builders
- Config Image Builder
- Config HTTP Server
- Preview Engine (JS)
- Board and Codec Setup
- Mic Codec Gain
- Preview Canvas Renderer
- Eye Shape Data
- End-of-Conversation Phrases
- HTTP Content-Type Tests
- Static Script Tests
- Eye Timers
- Gaze Target
- Size Keyframe
- Host Test Runner

## God Nodes (most connected - your core abstractions)
1. `EyesDisplay` - 128 edges
2. `BonoConfig` - 23 edges
3. `RobotMicCodec` - 19 edges
4. `ApplyShape` - 18 edges
5. `ConfigRequestHandler` - 17 edges
6. `BonoImageTest` - 16 edges
7. `BonoExtractJson()` - 13 edges
8. `RobotS3St7735Board` - 13 edges
9. `StepActiveActivity` - 12 edges
10. `BonoParseJson()` - 11 edges

## Surprising Connections (you probably didn't know these)
- `SetupUI` --calls--> `LoadBonoConfig()`  [INFERRED]
  main/boards/robot-s3-st7735/eyes_display.h → main/boards/robot-s3-st7735/bono_config_loader.cc
- `defaults_match_spec()` --calls--> `BonoConfigDefaults()`  [INFERRED]
  main/boards/robot-s3-st7735/tests/test_bono_config_parser.cc → main/boards/robot-s3-st7735/bono_config_parser.cc
- `blank_partition_is_blank()` --calls--> `BonoExtractJson()`  [INFERRED]
  main/boards/robot-s3-st7735/tests/test_bono_config_parser.cc → main/boards/robot-s3-st7735/bono_config_parser.cc
- `main()` --references--> `BonoConfig`  [INFERRED]
  main/boards/robot-s3-st7735/tests/test_bono_config_parser.cc → main/boards/robot-s3-st7735/bono_config_parser.h
- `DefaultsWithLog()` --calls--> `BonoConfigDefaults()`  [INFERRED]
  main/boards/robot-s3-st7735/bono_config_loader.cc → main/boards/robot-s3-st7735/bono_config_parser.cc

## Import Cycles
- None detected.

## Communities (17 total, 3 thin omitted)

### Community 0 - "Eyes Idle Activities"
Cohesion: 0.02
Nodes (84): Eased, EyeShape, Fade, IdleActivity, EyesDisplay, activity_, activity_gaze_x_, activity_gaze_y_ (+76 more)

### Community 1 - "Config Loader (firmware)"
Cohesion: 0.06
Nodes (59): BonoImageStatus, cJSON, DefaultsWithLog(), LoadBonoConfig(), ActivitiesMaskOf(), BonoConfig, activities_mask, assistant_text_color_rgb (+51 more)

### Community 2 - "LVGL Scene Builders"
Cohesion: 0.10
Nodes (52): lv_color_t, EyeGeometry, lv_obj_t, CreateBlock(), CreateScene(), EaseProp(), EaseToward(), EaseTowardPercent() (+44 more)

### Community 3 - "Config Image Builder"
Cohesion: 0.05
Nodes (11): build_image(), normalize(), _normalize_activities(), _normalize_color(), _normalize_number(), BonoImageTest, ApplyToDeviceTest, BuildApplyCommandTest (+3 more)

### Community 4 - "Config HTTP Server"
Cohesion: 0.12
Nodes (12): BaseHTTPRequestHandler, apply_to_device(), build_apply_command(), ConfigRequestHandler, defaults_payload(), _esptool_python_candidates(), find_esptool(), list_serial_ports() (+4 more)

### Community 5 - "Preview Engine (JS)"
Cohesion: 0.11
Nodes (13): createEngine(), easeProp(), easeToward(), easeTowardPercent(), parseConfig(), shapeForEmotion(), ACTIVITY_TICKS, { createEngine, kActivityKeys, kShapes } (+5 more)

### Community 6 - "Board and Codec Setup"
Cohesion: 0.13
Nodes (9): AudioCodec, Backlight, Button, Display, LcdDisplay, RobotS3St7735Board, boot_button_, display_ (+1 more)

### Community 7 - "Mic Codec Gain"
Cohesion: 0.13
Nodes (13): RobotMicCodec, before_previous_sample_, clipped_samples_, dc_estimate_, kDcShift, kLogIntervalSamples, kMicGain, kTag (+5 more)

### Community 8 - "Preview Canvas Renderer"
Cohesion: 0.45
Nodes (10): draw(), drawBook(), drawCook(), drawEye(), drawPet(), drawSubtitle(), drawZzz(), fillRect() (+2 more)

### Community 9 - "Eye Shape Data"
Cohesion: 0.20
Nodes (10): NamedShape, bottom_cover, emotion, gaze_x, gaze_y, height, radius, top_cover (+2 more)

### Community 10 - "End-of-Conversation Phrases"
Cohesion: 0.36
Nodes (6): string, IsConversationEndPhrase(), IsIgnorableByte(), NormalizeUtterance(), Expect(), main()

### Community 13 - "Eye Timers"
Cohesion: 0.50
Nodes (4): lv_timer_t, OnBlinkTimer, OnIdleTimer, OnMotionTimer

### Community 14 - "Gaze Target"
Cohesion: 0.67
Nodes (3): GazeTarget, x, y

### Community 15 - "Size Keyframe"
Cohesion: 0.67
Nodes (3): SizeKeyframe, height_percent, width_percent

## Knowledge Gaps
- **123 isolated node(s):** `eye_color_rgb`, `eye_width_percent`, `eye_height_percent`, `eye_gap_px`, `blink_min_ms` (+118 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **3 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `EyesDisplay` connect `Eyes Idle Activities` to `Config Loader (firmware)`, `LVGL Scene Builders`, `Eye Timers`?**
  _High betweenness centrality (0.304) - this node is a cross-community bridge._
- **Why does `BonoConfig` connect `Config Loader (firmware)` to `Eyes Idle Activities`?**
  _High betweenness centrality (0.129) - this node is a cross-community bridge._
- **Why does `RobotMicCodec` connect `Mic Codec Gain` to `Board and Codec Setup`?**
  _High betweenness centrality (0.059) - this node is a cross-community bridge._
- **Are the 16 inferred relationships involving `ApplyShape` (e.g. with `ComputeTargetGeometry` and `RenderGeometry`) actually correct?**
  _`ApplyShape` has 16 INFERRED edges - model-reasoned connections that need verification._
- **What connects `eye_color_rgb`, `eye_width_percent`, `eye_height_percent` to the rest of the system?**
  _123 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Eyes Idle Activities` be split into smaller, more focused modules?**
  _Cohesion score 0.023809523809523808 - nodes in this community are weakly interconnected._
- **Should `Config Loader (firmware)` be split into smaller, more focused modules?**
  _Cohesion score 0.061057692307692306 - nodes in this community are weakly interconnected._