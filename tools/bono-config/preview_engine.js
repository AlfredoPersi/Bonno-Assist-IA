(function (root, factory) {
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = factory();
  } else {
    root.BonnoPreview = factory();
  }
})(typeof self !== 'undefined' ? self : this, function () {
  const kHorRes = 128;
  const kVerRes = 128;
  const kEyeCenterY = -22;
  const kSubtitleHeight = 64;
  const kBlinkClosedMs = 150;
  const kClosedEyeHeight = 4;

  const kIdleTickMs = 50;
  const kMotionTickMs = 25;
  const kMotionEasePercent = 40;
  const kPropEasePercent = 50;
  const kFadeStepPercent = 15;
  const kSteamFadeOutStep = 12;
  const kSteamCycleSteps = 14;
  const kZzzBaseX = [88, 98, 108];
  const kZzzBaseY = [50, 36, 20];
  const kZzzSizes = [8, 10, 13];
  const kZzzThickness = 3;
  const kZzzDotStep = 2;
  const kBlinkStepPercent = 34;
  const kLaughSteps = 12;
  const kLaughOffsets = [0, -1, -2, -2, -1, 0, 1, 2, 2, 1, 0, 0];
  const kBallSize = 10;
  const kBallAreaMargin = 4;
  const kBallDodgeShrinkPercent = 55;
  const kBallDodgeClearance = 4;
  const kDodgeEdgeMargin = 2;
  const kBallLaughPeriodTicks = 120;
  const kBallLaughTicks = 30;
  const kWanderTiltPercent = 150;
  const kBallSpeedX = 6;
  const kBallSpeedY = 4;
  const kBallDodgeLookaheadTicks = 3;
  const kBallDodgeReleaseMargin = 6;
  const kNoDodge = -1;
  const kFollowBallTicks = 360;
  const kLookHoldTicks = 28;
  const kSnoozeCloseTicks = 50;
  const kSnoozeHoldTicks = 110;
  const kSnoozeOpenTicks = 20;
  const kSnoozeMinOpenPercent = 10;
  const kSnoozeZzzStartTick = 30;
  const kSnoozeZzzStepTicks = 16;
  const kCrossEyeRampTicks = 16;
  const kCrossEyeHoldTicks = 70;
  const kCrossEyeMaxOffset = 7;
  const kCrossEyeShrinkPercent = 25;
  const kGazeMaxX = 9;
  const kGazeMaxDown = 5;
  const kWanderTicks = 220;
  const kResizeSegmentTicks = 34;
  const kResizeTransitionTicks = 10;
  const kReadBookTicks = 400;
  const kReadLineTicks = 24;
  const kReadPageTicks = 80;
  const kReadFlipTicks = 8;
  const kPetTicks = 440;
  const kPetWalkInTicks = 140;
  const kPetSitUntilTick = 300;
  const kPetStartX = -26;
  const kPetCenterX = 52;
  const kPetExitX = 130;
  const kPetBaseY = 96;
  const kCookTicks = 400;
  const kCookTossTicks = 36;
  const kCookAirTicks = 30;
  const kCookTossCount = 8;
  const kCookRestY = 100;
  const kCookTossHeight = 38;
  const kHappyCoverBoost = 16;
  const kListeningOffsetY = 22;
  const kSpeakingOffsetY = -22;
  const kAttentionScaleStep = 7;
  const kAttentionOffsetStep = 3;

  const kInfoParticleMax = 56;
  const kParticleEasePercent = 18;
  const kClockCellPitch = 7;
  const kClockCellSize = 6;
  const kClockDigitWidth = 3 * kClockCellPitch;
  const kClockDigitGap = 4;
  const kClockStartX = 10;
  const kClockTopY = 46;
  const kClockFormStartTick = 4;
  const kClockStaggerTicks = 12;
  const kClockHoldEndTick = 150;
  const kClockEyesBackTick = 166;
  const kClockParticlesFadeTick = 176;
  const kClockEndTick = 196;
  const kInfoEyeShrinkPercent = 30;
  const kWeatherEyeScalePercent = 45;
  const kWeatherEyeOffsetY = -24;
  const kWeatherGazeHoldTicks = 14;
  const kWeatherFadeOutTick = 236;
  const kWeatherEyesBackTick = 240;
  const kWeatherEndTick = 262;
  const kTempCellPitch = 5;
  const kTempCellSize = 4;
  const kTempStartX = 66;
  const kTempTopY = 40;
  const kTempDigitGap = 4;
  const kWeatherIconX = 6;
  const kWeatherIconY = 36;
  const kRayAngleStepDeg = 2;
  const kCloudBobPeriodTicks = 20;
  const kDropPeriodTicks = 24;
  const kFlakePeriodTicks = 36;
  const kPrecipitationTop = 40;
  const kPrecipitationTravel = 20;
  const kBoltPeriodTicks = 24;
  const kBoltOnTicks = 8;
  const kWeatherGazePath = [-4, 0, 5, 0];
  const kDigitFont = [0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF];
  const kGroupSun = 1;
  const kGroupSmallSun = 2;
  const kGroupCloud = 4;
  const kGroupDarkCloud = 8;
  const kGroupDrops = 16;
  const kGroupFlakes = 32;
  const kGroupBolt = 64;
  const kGroupFog = 128;
  const kWeatherKinds = ['sunny', 'partly_cloudy', 'cloudy', 'fog', 'rain', 'storm', 'snow'];

  const kLookAroundPath = [
    { x: -9, y: 0 }, { x: 9, y: 0 }, { x: 0, y: -5 },
    { x: -9, y: 4 }, { x: 9, y: 4 }, { x: 0, y: 0 },
  ];
  const kLookAroundSteps = kLookAroundPath.length;

  const kResizePath = [
    { widthPercent: 100, heightPercent: 100 }, { widthPercent: 150, heightPercent: 50 },
    { widthPercent: 70, heightPercent: 140 }, { widthPercent: 140, heightPercent: 135 },
    { widthPercent: 55, heightPercent: 55 }, { widthPercent: 120, heightPercent: 80 },
    { widthPercent: 100, heightPercent: 100 },
  ];
  const kResizeSegments = kResizePath.length - 1;

  const kBackground = '#000000';
  const kUserTextColor = '#9AA5B1';
  const kBallColor = '#FFE066';
  const kPageColor = '#E8E4D0';
  const kFlipPageColor = '#FFFFFF';
  const kTextLineColor = '#9A9A9A';
  const kWoodColor = '#8B5A2B';
  const kCatColor = '#FF9F43';
  const kCatEarColor = '#E67E22';
  const kCatNoseColor = '#FF8FA3';
  const kPanColor = '#6B6B6B';
  const kFlameOrange = '#FF6B35';
  const kFoodRawColor = '#F4C27A';
  const kFoodCookedColor = '#D08A3C';
  const kSteamColor = '#B0B0B0';
  const kSunYellow = '#FFD23F';
  const kRayColor = '#FFB347';
  const kCloudLight = '#E6EBF0';
  const kCloudDark = '#9AA5B1';
  const kDropBlue = '#4FA3FF';
  const kFlakeWhite = '#FFFFFF';
  const kBoltYellow = '#FFE14D';
  const kFogLine = '#B8C4D0';
  const kTempColor = '#FFFFFF';
  const kMaxColor = '#FF8A4C';
  const kMinColor = '#6EC1FF';
  const kHumidityColor = '#4FD8FF';

  const kShapes = [
    { emotion: 'neutral', width: 34, height: 44, radius: 12, topCover: 0, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'relaxed', width: 34, height: 44, radius: 12, topCover: 10, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'confident', width: 34, height: 44, radius: 12, topCover: 12, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'cool', width: 34, height: 44, radius: 12, topCover: 14, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'sleepy', width: 34, height: 44, radius: 12, topCover: 26, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'happy', width: 34, height: 42, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 16, gazeX: 0, gazeY: 0 },
    { emotion: 'laughing', width: 34, height: 40, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 22, gazeX: 0, gazeY: 0 },
    { emotion: 'funny', width: 34, height: 40, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 20, gazeX: 0, gazeY: 0 },
    { emotion: 'loving', width: 34, height: 42, radius: 16, topCover: 0, topTiltDeg: 0, bottomCover: 14, gazeX: 0, gazeY: 0 },
    { emotion: 'delicious', width: 34, height: 42, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 14, gazeX: 0, gazeY: 0 },
    { emotion: 'kissy', width: 34, height: 42, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 14, gazeX: 0, gazeY: 0 },
    { emotion: 'silly', width: 34, height: 42, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 12, gazeX: 4, gazeY: 0 },
    { emotion: 'winking', width: 34, height: 42, radius: 14, topCover: 0, topTiltDeg: 0, bottomCover: 12, gazeX: 0, gazeY: 0 },
    { emotion: 'sad', width: 34, height: 44, radius: 12, topCover: 14, topTiltDeg: -22, bottomCover: 0, gazeX: 0, gazeY: 2 },
    { emotion: 'crying', width: 34, height: 44, radius: 12, topCover: 16, topTiltDeg: -22, bottomCover: 0, gazeX: 0, gazeY: 3 },
    { emotion: 'embarrassed', width: 34, height: 44, radius: 12, topCover: 10, topTiltDeg: -14, bottomCover: 0, gazeX: 0, gazeY: 3 },
    { emotion: 'angry', width: 36, height: 40, radius: 8, topCover: 18, topTiltDeg: 22, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'surprised', width: 38, height: 52, radius: 18, topCover: 0, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'shocked', width: 40, height: 54, radius: 20, topCover: 0, topTiltDeg: 0, bottomCover: 0, gazeX: 0, gazeY: 0 },
    { emotion: 'thinking', width: 34, height: 44, radius: 12, topCover: 6, topTiltDeg: 0, bottomCover: 0, gazeX: -8, gazeY: -5 },
    { emotion: 'confused', width: 34, height: 44, radius: 12, topCover: 4, topTiltDeg: 0, bottomCover: 0, gazeX: 6, gazeY: -4 },
  ];

  const kActivityKeys = [
    'look_around', 'follow_ball', 'snooze', 'cross_eyes', 'wander', 'resize_eyes', 'read_book', 'pet', 'cook', 'clock',
  ];

  const kConfigDefaults = {
    eye_color: '#7DF9FF',
    eye_width_percent: 100,
    eye_height_percent: 100,
    eye_gap_px: 18,
    blink_min_s: 2.5,
    blink_max_s: 5.5,
    idle_duration_percent: 100,
    listening_scale_percent: 135,
    speaking_scale_percent: 62,
    assistant_text_color: '#FFFFFF',
  };

  const div = (numerator, denominator) => Math.trunc(numerator / denominator) + 0;
  const clamp = (value, low, high) => Math.min(Math.max(value, low), high);
  const clone = (value) => JSON.parse(JSON.stringify(value));
  const block = (x, y, w, h, radius, color) => ({ x, y, w, h, radius, color });

  // eyes_display.cc: EaseTowardPercent
  function easeTowardPercent(current, target, percent) {
    const delta = target - current;
    if (delta === 0) {
      return current;
    }
    const step = div(delta * percent, 100);
    return current + (step !== 0 ? step : delta > 0 ? 1 : -1);
  }

  // eyes_display.cc: EaseToward
  function easeToward(current, target) {
    return easeTowardPercent(current, target, kMotionEasePercent);
  }

  const eased = (value) => ({ shown: value, target: value });
  const newFade = (percent, hidden) => ({ shown: percent, target: percent, hidden });

  // eyes_display.cc: EaseProp
  function easeProp(value) {
    value.shown = easeTowardPercent(value.shown, value.target, kPropEasePercent);
  }

  // eyes_display.cc: SetFadeTarget (hidden mirrors LV_OBJ_FLAG_HIDDEN)
  function setFadeTarget(fade, visible) {
    fade.target = visible ? 100 : 0;
    if (visible) {
      fade.hidden = false;
    }
  }

  // eyes_display.cc: StepFade
  function stepFade(fade) {
    if (fade.shown !== fade.target) {
      fade.shown += clamp(fade.target - fade.shown, -kFadeStepPercent, kFadeStepPercent);
    }
    if (fade.shown === 0 && fade.target === 0) {
      fade.hidden = true;
    }
  }

  const toHex = (value) => value.toString(16).padStart(2, '0').toUpperCase();
  const parseRgb = (hex) => [1, 3, 5].map((index) => parseInt(hex.slice(index, index + 2), 16));
  const kFoodRaw = parseRgb(kFoodRawColor);
  const kFoodCooked = parseRgb(kFoodCookedColor);


  // eyes_display.cc: AppendDigitCells
  function appendDigitCells(digit, originX, originY, pitch, cells) {
    for (let row = 0; row < 5; row += 1) {
      for (let column = 0; column < 3; column += 1) {
        if ((kDigitFont[digit] >> (14 - (row * 3 + column))) & 1) {
          cells.push({ x: originX + column * pitch, y: originY + row * pitch });
        }
      }
    }
  }

  // eyes_display.cc: BuildClockCells
  function buildClockCells(hour, minute) {
    const cells = [];
    let x = kClockStartX;
    appendDigitCells(div(hour, 10), x, kClockTopY, kClockCellPitch, cells);
    x += kClockDigitWidth + kClockDigitGap;
    appendDigitCells(hour % 10, x, kClockTopY, kClockCellPitch, cells);
    x += kClockDigitWidth + kClockDigitGap;
    cells.push({ x, y: kClockTopY + kClockCellPitch });
    cells.push({ x, y: kClockTopY + 3 * kClockCellPitch });
    x += kClockCellPitch + kClockDigitGap;
    appendDigitCells(div(minute, 10), x, kClockTopY, kClockCellPitch, cells);
    x += kClockDigitWidth + kClockDigitGap;
    appendDigitCells(minute % 10, x, kClockTopY, kClockCellPitch, cells);
    return cells;
  }

  // eyes_display.cc: BuildTemperatureCells
  function buildTemperatureCells(temperature) {
    const cells = [];
    let x = kTempStartX;
    const magnitude = Math.min(99, Math.abs(temperature));
    if (temperature < 0) {
      cells.push({ x, y: kTempTopY + 2 * kTempCellPitch });
      cells.push({ x: x + kTempCellPitch, y: kTempTopY + 2 * kTempCellPitch });
      x += 2 * kTempCellPitch + kTempDigitGap;
    }
    if (magnitude >= 10) {
      appendDigitCells(div(magnitude, 10), x, kTempTopY, kTempCellPitch, cells);
      x += 3 * kTempCellPitch + kTempDigitGap;
    }
    appendDigitCells(magnitude % 10, x, kTempTopY, kTempCellPitch, cells);
    return { cells, endX: x + 3 * kTempCellPitch };
  }

  // eyes_display.cc: GroupsForKind
  function groupsForKind(kind) {
    switch (kind) {
      case 'sunny': return kGroupSun;
      case 'partly_cloudy': return kGroupSmallSun | kGroupCloud;
      case 'fog': return kGroupCloud | kGroupFog;
      case 'rain': return kGroupCloud | kGroupDarkCloud | kGroupDrops;
      case 'storm': return kGroupCloud | kGroupDarkCloud | kGroupBolt;
      case 'snow': return kGroupCloud | kGroupDarkCloud | kGroupFlakes;
      default: return kGroupCloud;
    }
  }

  // eyes_display.cc: PrecipitationOpacityPercent
  function precipitationOpacityPercent(phase, period) {
    return clamp(Math.min(phase * 25, (period - 1 - phase) * 25), 0, 100);
  }

  // eyes_display.cc: AsciiOnly
  function asciiOnly(text, maxLength) {
    let clean = '';
    for (const c of String(text)) {
      const code = c.charCodeAt(0);
      if (code >= 0x20 && code < 0x7f && clean.length < maxLength) clean += c;
    }
    return clean;
  }

  // eyes_display.cc: Lerp
  function lerp(from, to, percent) {
    return from + div((to - from) * percent, 100);
  }

  // eyes_display.cc: ShapeForEmotion
  function shapeForEmotion(emotion) {
    return kShapes.find((candidate) => candidate.emotion === emotion) || kShapes[0];
  }

  // eyes_display.cc: LoadBonoConfig (app config to firmware integer values)
  function parseConfig(config) {
    const merged = Object.assign({}, kConfigDefaults, config || {});
    return {
      eyeColor: merged.eye_color,
      eyeWidthPercent: Math.trunc(merged.eye_width_percent),
      eyeHeightPercent: Math.trunc(merged.eye_height_percent),
      eyeGapPx: Math.trunc(merged.eye_gap_px),
      blinkMinMs: Math.round(merged.blink_min_s * 1000),
      blinkMaxMs: Math.round(merged.blink_max_s * 1000),
      idleDurationPercent: Math.trunc(merged.idle_duration_percent),
      listeningScalePercent: Math.trunc(merged.listening_scale_percent),
      speakingScalePercent: Math.trunc(merged.speaking_scale_percent),
      assistantTextColor: merged.assistant_text_color,
    };
  }

  function defaultClockNow() {
    const now = new Date();
    return { hour: now.getHours(), minute: now.getMinutes() };
  }

  function createEngine(initialConfig, rng = Math.random, clockNow = defaultClockNow) {
    let config = parseConfig(initialConfig);
    const rand = (bound) => Math.floor(rng() * bound);

    let shape = shapeForEmotion('neutral');
    let neutral = true;
    let eyesClosed = false;
    let idleGazeX = 0;
    let attentionMode = 'idle';
    let attentionScalePercent = 100;
    let attentionOffsetY = 0;

    let activityKey = null;
    let activityTick = 0;
    let activityGazeX = 0;
    let activityGazeY = 0;
    let crossEyeOffset = 0;
    let activityTiltDeg = 0;
    let dodgeDirection = kNoDodge;
    let activityLaughing = false;
    let eyeOpennessPercent = 100;
    let eyeWidthPercent = 100;
    let bottomCoverBoost = 0;
    let wanderNextChangeTick = 0;
    let durationAccumulator = 0;

    let ball = { x: 0, y: 0, dx: 0, dy: 0, viewX: eased(0), viewY: eased(0), fade: newFade(0, true) };
    let zzz = [0, 1, 2].map((i) => ({ y: eased(kZzzBaseY[i]), fade: newFade(0, true) }));
    let book = { fade: newFade(0, true), flip: { w: eased(2), x: eased(31), fade: newFade(0, true) } };
    let pet = { x: kPetStartX, viewX: eased(kPetStartX), viewY: eased(kPetBaseY), tailY: eased(12), fade: newFade(0, true) };
    let cook = {
      fade: newFade(0, true),
      flames: [0, 1, 2].map((i) => ({ x: 40 + i * 14, y: eased(116), h: eased(8) })),
      steam: [0, 1].map((i) => ({ x: 54 + i * 14, y: eased(90), fade: newFade(0, true) })),
      food: { y: eased(kCookRestY), h: eased(6), cookedPercent: eased(0) },
    };

    let infoMode = null;
    let infoTick = 0;
    let infoSawSpeaking = false;
    let infoEyeScalePercent = 100;
    let infoOffsetY = 0;
    let infoGazeY = 0;
    let subtitleHiddenByInfo = false;
    let particleCount = 0;
    let particleSize = 0;
    let particleColor = kTempColor;
    const particles = Array.from({ length: kInfoParticleMax }, () => ({
      cellX: 0, cellY: 0, scatterX: 0, scatterY: 0, x: eased(0), y: eased(0),
    }));
    const infoFade = newFade(0, true);
    const eyeFade = [newFade(100, false), newFade(100, false)];
    const weatherFade = newFade(0, true);
    const boltFade = [newFade(0, true), newFade(0, true)];
    let weather = null;
    let degreeX = 0;
    let rayAngle = eased(0);
    let cloudBob = eased(0);
    const dropY = [0, 1, 2].map(() => eased(kWeatherIconY + kPrecipitationTop));
    const flakeY = [0, 1, 2].map(() => eased(kWeatherIconY + kPrecipitationTop));
    const fogDx = [0, 1, 2].map(() => eased(0));
    const dropOpacity = [0, 0, 0];
    const flakeOpacity = [0, 0, 0];

    let subtitleText = '';
    let subtitleRole = 'assistant';
    let subtitleHiddenByActivity = false;
    let subtitleHiddenByListening = false;
    let subtitleFade = newFade(100, false);
    let subtitleClearPending = false;

    let blinkPeriodMs = config.blinkMaxMs;
    let blinkElapsedMs = 0;

    let targetGeometry = null;
    let shownGeometry = null;
    let geometryInitialized = false;
    let blinkTargetPercent = 100;
    let blinkOpennessPercent = 100;
    let laughing = false;
    let laughTick = 0;
    let laughOffsetY = 0;

    // eyes_display.cc: EyesDisplay::ComputeTargetGeometry
    function computeTargetGeometry() {
      const maxEyeWidth = div(kHorRes, 2) - div(config.eyeGapPx, 2) - 1;
      const width = clamp(
        div(div(div(shape.width * eyeWidthPercent * attentionScalePercent, 10000) * infoEyeScalePercent, 100) * config.eyeWidthPercent, 100),
        kClosedEyeHeight,
        maxEyeWidth
      );
      const openHeight = Math.max(
        kClosedEyeHeight,
        div(div(div(shape.height * eyeOpennessPercent * attentionScalePercent, 10000) * infoEyeScalePercent, 100) * config.eyeHeightPercent, 100)
      );
      const gazeX = shape.gazeX + idleGazeX + activityGazeX;
      const gazeY = shape.gazeY + activityGazeY + infoGazeY;
      const centerX = [0, 1].map((side) => {
        const direction = side === 0 ? -1 : 1;
        return direction * (div(config.eyeGapPx, 2) + div(width, 2)) + gazeX - direction * crossEyeOffset;
      });
      return {
        width,
        openHeight,
        radius: shape.radius,
        centerX,
        centerY: kEyeCenterY + gazeY + attentionOffsetY + infoOffsetY,
        topCover: shape.topCover,
        topTiltDeg: shape.topTiltDeg,
        bottomCover: shape.bottomCover + bottomCoverBoost,
        rotationDeg: activityTiltDeg,
      };
    }

    // eyes_display.cc: EyesDisplay::ApplyShape
    function applyShape() {
      targetGeometry = computeTargetGeometry();
      blinkTargetPercent = eyesClosed ? 0 : 100;
      if (!geometryInitialized) {
        shownGeometry = clone(targetGeometry);
        blinkOpennessPercent = blinkTargetPercent;
        geometryInitialized = true;
      }
    }

    // eyes_display.cc: EyesDisplay::StepMotion
    function stepMotion() {
      if (!geometryInitialized) {
        return;
      }
      const g = shownGeometry;
      const t = targetGeometry;
      g.width = easeToward(g.width, t.width);
      g.openHeight = easeToward(g.openHeight, t.openHeight);
      g.radius = easeToward(g.radius, t.radius);
      g.centerX[0] = easeToward(g.centerX[0], t.centerX[0]);
      g.centerX[1] = easeToward(g.centerX[1], t.centerX[1]);
      g.centerY = easeToward(g.centerY, t.centerY);
      g.topCover = easeToward(g.topCover, t.topCover);
      g.topTiltDeg = easeToward(g.topTiltDeg, t.topTiltDeg);
      g.bottomCover = easeToward(g.bottomCover, t.bottomCover);
      g.rotationDeg = easeToward(g.rotationDeg, t.rotationDeg);

      blinkOpennessPercent += clamp(blinkTargetPercent - blinkOpennessPercent, -kBlinkStepPercent, kBlinkStepPercent);

      laughOffsetY = laughing ? kLaughOffsets[laughTick++ % kLaughSteps] : 0;

      stepProps();
      stepFades();
    }

    // eyes_display.cc: EyesDisplay::StepProps
    function stepProps() {
      easeProp(ball.viewX);
      easeProp(ball.viewY);
      zzz.forEach((entry) => easeProp(entry.y));
      easeProp(book.flip.w);
      easeProp(book.flip.x);
      easeProp(pet.viewX);
      easeProp(pet.viewY);
      easeProp(pet.tailY);
      cook.flames.forEach((flame) => {
        easeProp(flame.y);
        easeProp(flame.h);
      });
      easeProp(cook.food.y);
      easeProp(cook.food.h);
      easeProp(cook.food.cookedPercent);
      cook.steam.forEach((puff) => easeProp(puff.y));
      stepInfoProps();
    }

    // eyes_display.cc: EyesDisplay::StepFades
    function stepFades() {
      stepFade(ball.fade);
      zzz.forEach((entry) => stepFade(entry.fade));
      stepFade(book.fade);
      stepFade(book.flip.fade);
      stepFade(pet.fade);
      stepFade(cook.fade);
      cook.steam.forEach((puff) => stepFade(puff.fade));
      stepFade(infoFade);
      stepFade(weatherFade);
      eyeFade.forEach(stepFade);
      boltFade.forEach(stepFade);
      stepFade(subtitleFade);
      if (subtitleClearPending && subtitleFade.shown === 0) {
        subtitleClearPending = false;
        subtitleText = '';
      }
    }

    // eyes_display.cc: EyesDisplay::UpdateSubtitleFade
    function updateSubtitleFade() {
      setFadeTarget(subtitleFade, !subtitleHiddenByActivity && !subtitleHiddenByListening && !subtitleHiddenByInfo);
    }

    function foodColor() {
      const percent = cook.food.cookedPercent.shown;
      return '#' + [0, 1, 2].map((c) => toHex(lerp(kFoodRaw[c], kFoodCooked[c], percent))).join('');
    }

    // eyes_display.cc: EyesDisplay::RenderGeometry
    function buildEyeLayout() {
      const g = shownGeometry;
      const eyeHeight = kClosedEyeHeight + div((g.openHeight - kClosedEyeHeight) * blinkOpennessPercent, 100);
      const centerYOffset = g.centerY + laughOffsetY;
      return [0, 1].map((side) => {
        const direction = side === 0 ? -1 : 1;
        const lidWidth = g.width * 2;
        const bottomWidth = g.width * 2;
        const bottomHeight = g.openHeight * 2;
        return {
          x: div(kHorRes - g.width, 2) + g.centerX[side],
          y: div(kVerRes - eyeHeight, 2) + centerYOffset,
          w: g.width,
          h: eyeHeight,
          radius: Math.min(g.radius, div(eyeHeight, 2), div(g.width, 2)),
          color: config.eyeColor,
          rotationDeg: g.rotationDeg,
          visible: !eyeFade[side].hidden,
          opacity: eyeFade[side].shown,
          topLid: {
            x: div(-g.width, 2),
            y: g.topCover - g.openHeight,
            w: lidWidth,
            h: g.openHeight,
            rotationDeg: direction * g.topTiltDeg + 0,
            visible: g.topCover > 0,
            radius: 0,
            color: kBackground,
          },
          bottomLid: {
            x: div(g.width - bottomWidth, 2),
            y: g.openHeight - g.bottomCover,
            w: bottomWidth,
            h: bottomHeight,
            visible: g.bottomCover > 0,
            radius: Math.floor(Math.min(bottomWidth, bottomHeight) / 2),
            color: kBackground,
          },
        };
      });
    }

    // eyes_display.cc: EyesDisplay::StepAttention
    function stepAttention(targetScalePercent, targetOffsetY) {
      const scaleDelta = clamp(targetScalePercent - attentionScalePercent, -kAttentionScaleStep, kAttentionScaleStep);
      const offsetDelta = clamp(targetOffsetY - attentionOffsetY, -kAttentionOffsetStep, kAttentionOffsetStep);
      if (scaleDelta === 0 && offsetDelta === 0) {
        return;
      }
      attentionScalePercent += scaleDelta;
      attentionOffsetY += offsetDelta;
      applyShape();
    }

    // eyes_display.cc: EyesDisplay::UpdateZzz
    function updateZzz(visibleCount) {
      for (let i = 0; i < 3; i += 1) {
        setFadeTarget(zzz[i].fade, i < visibleCount);
        zzz[i].y.target = kZzzBaseY[i] - (div(activityTick, 6) + i) % 3;
      }
    }

    // eyes_display.cc: EyesDisplay::HideAllProps
    function hideAllProps() {
      setFadeTarget(ball.fade, false);
      setFadeTarget(book.fade, false);
      setFadeTarget(book.flip.fade, false);
      setFadeTarget(pet.fade, false);
      setFadeTarget(cook.fade, false);
      cook.steam.forEach((puff) => setFadeTarget(puff.fade, false));
      updateZzz(0);
    }

    // eyes_display.cc: EyesDisplay::HideSubtitleForActivity
    function hideSubtitleForActivity() {
      subtitleHiddenByActivity = true;
      updateSubtitleFade();
    }

    // eyes_display.cc: EyesDisplay::StopIdleActivity
    function stopIdleActivity() {
      durationAccumulator = 0;
      if (activityKey === null) {
        return;
      }
      activityKey = null;
      activityTick = 0;
      activityGazeX = 0;
      activityGazeY = 0;
      crossEyeOffset = 0;
      activityTiltDeg = 0;
      dodgeDirection = kNoDodge;
      eyeOpennessPercent = 100;
      eyeWidthPercent = 100;
      bottomCoverBoost = 0;
      if (activityLaughing) {
        activityLaughing = false;
        laughing = false;
        shape = shapeForEmotion('neutral');
      }
      hideAllProps();
      if (subtitleHiddenByActivity) {
        subtitleHiddenByActivity = false;
        updateSubtitleFade();
      }
      applyShape();
    }

    // eyes_display.cc: EyesDisplay::RegisterUserActivity
    function registerUserActivity() {
      stopIdleActivity();
    }

    // eyes_display.cc: EyesDisplay::StartRandomActivity (per-activity setup)
    function startActivity(key) {
      if (!kActivityKeys.includes(key)) {
        return false;
      }
      stopIdleActivity();
      if (key === 'clock') {
        const time = clockNow();
        showClock(time.hour, time.minute);
        return true;
      }
      activityKey = key;
      activityTick = 0;
      durationAccumulator = 0;
      wanderNextChangeTick = 0;

      switch (key) {
        case 'follow_ball':
          ball.x = kBallAreaMargin + rand(kHorRes - 2 * kBallAreaMargin - kBallSize);
          ball.y = kBallAreaMargin + rand(kVerRes - 2 * kBallAreaMargin - kBallSize);
          ball.dx = rand(2) === 0 ? kBallSpeedX : -kBallSpeedX;
          ball.dy = rand(2) === 0 ? kBallSpeedY : -kBallSpeedY;
          ball.viewX = eased(ball.x);
          ball.viewY = eased(ball.y);
          eyeWidthPercent = kBallDodgeShrinkPercent;
          eyeOpennessPercent = kBallDodgeShrinkPercent;
          dodgeDirection = kNoDodge;
          hideSubtitleForActivity();
          setFadeTarget(ball.fade, true);
          break;
        case 'read_book':
          hideSubtitleForActivity();
          setFadeTarget(book.fade, true);
          break;
        case 'pet':
          pet.x = kPetStartX;
          pet.viewX = eased(kPetStartX);
          pet.viewY = eased(kPetBaseY);
          pet.tailY = eased(12);
          hideSubtitleForActivity();
          setFadeTarget(pet.fade, true);
          break;
        case 'cook':
          cook.food = { y: eased(kCookRestY), h: eased(6), cookedPercent: eased(0) };
          cook.steam.forEach((puff) => {
            puff.fade = newFade(0, true);
          });
          hideSubtitleForActivity();
          setFadeTarget(cook.fade, true);
          break;
        default:
          break;
      }
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepLookAround
    function stepLookAround() {
      const targetIndex = div(activityTick, kLookHoldTicks);
      if (targetIndex >= kLookAroundSteps) {
        return false;
      }
      if (activityTick % kLookHoldTicks === 0) {
        activityGazeX = kLookAroundPath[targetIndex].x;
        activityGazeY = kLookAroundPath[targetIndex].y;
        applyShape();
      }
      activityTick += 1;
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepFollowBall
    function stepFollowBall() {
      const maxX = kHorRes - kBallAreaMargin - kBallSize;
      const maxY = kVerRes - kBallAreaMargin - kBallSize;

      ball.x += ball.dx;
      ball.y += ball.dy;
      if (ball.x <= kBallAreaMargin) {
        ball.x = kBallAreaMargin;
        ball.dx = Math.abs(ball.dx);
      } else if (ball.x >= maxX) {
        ball.x = maxX;
        ball.dx = -Math.abs(ball.dx);
      }
      if (ball.y <= kBallAreaMargin) {
        ball.y = kBallAreaMargin;
        ball.dy = Math.abs(ball.dy);
      } else if (ball.y >= maxY) {
        ball.y = maxY;
        ball.dy = -Math.abs(ball.dy);
      }
      ball.viewX.target = ball.x;
      ball.viewY.target = ball.y;

      const size = computeTargetGeometry();
      const halfPairWidth = div(config.eyeGapPx, 2) + size.width;
      const halfHeight = div(size.openHeight, 2);
      const homeX = div(kHorRes, 2);
      const homeY = div(kVerRes, 2) + kEyeCenterY;
      const limitX = Math.max(0, div(kHorRes, 2) - kDodgeEdgeMargin - halfPairWidth);
      const minGazeY = kDodgeEdgeMargin + halfHeight - div(kVerRes, 2) - kEyeCenterY;
      const maxGazeY = div(kVerRes, 2) - kDodgeEdgeMargin - halfHeight - kEyeCenterY;

      const ballCenterX = ball.x + div(kBallSize, 2);
      const ballCenterY = ball.y + div(kBallSize, 2);
      const aheadX = clamp(ballCenterX + ball.dx * kBallDodgeLookaheadTicks, div(kBallSize, 2), kHorRes - div(kBallSize, 2));
      const aheadY = clamp(ballCenterY + ball.dy * kBallDodgeLookaheadTicks, div(kBallSize, 2), kVerRes - div(kBallSize, 2));
      const reach = div(kBallSize, 2) + kBallDodgeClearance + (dodgeDirection !== kNoDodge ? kBallDodgeReleaseMargin : 0);
      const zoneLeft = Math.min(ballCenterX, aheadX) - reach;
      const zoneRight = Math.max(ballCenterX, aheadX) + reach;
      const zoneTop = Math.min(ballCenterY, aheadY) - reach;
      const zoneBottom = Math.max(ballCenterY, aheadY) + reach;
      const inPath = zoneLeft < homeX + halfPairWidth && zoneRight > homeX - halfPairWidth &&
        zoneTop < homeY + halfHeight && zoneBottom > homeY - halfHeight;

      let gazeX = 0;
      let gazeY = 0;
      if (!inPath) {
        dodgeDirection = kNoDodge;
      } else {
        // Directions: 0 left, 1 right, 2 up, 3 down.
        const wanted = [
          zoneLeft - halfPairWidth - homeX,
          zoneRight + halfPairWidth - homeX,
          zoneTop - halfHeight - homeY,
          zoneBottom + halfHeight - homeY,
        ];
        const low = [-limitX, -limitX, minGazeY, minGazeY];
        const high = [limitX, limitX, maxGazeY, maxGazeY];
        const cutOff = (i) => Math.abs(wanted[i] - clamp(wanted[i], low[i], high[i]));
        let best = dodgeDirection;
        if (best === kNoDodge || cutOff(best) !== 0) {
          best = 0;
          for (let i = 1; i < 4; i += 1) {
            if (cutOff(i) * 1000 + Math.abs(wanted[i]) < cutOff(best) * 1000 + Math.abs(wanted[best])) {
              best = i;
            }
          }
        }
        dodgeDirection = best;
        const shift = clamp(wanted[best], low[best], high[best]);
        if (best < 2) gazeX = shift;
        else gazeY = shift;
      }
      activityGazeX = gazeX;
      activityGazeY = gazeY;

      const shouldLaugh = activityTick % kBallLaughPeriodTicks >= kBallLaughPeriodTicks - kBallLaughTicks;
      if (shouldLaugh !== activityLaughing) {
        activityLaughing = shouldLaugh;
        laughing = shouldLaugh;
        laughTick = 0;
        shape = shapeForEmotion(shouldLaugh ? 'laughing' : 'neutral');
      }
      applyShape();

      activityTick += 1;
      return activityTick < kFollowBallTicks;
    }

    // eyes_display.cc: EyesDisplay::StepSnooze
    function stepSnooze() {
      const kClosedUntil = kSnoozeCloseTicks;
      const kHeldUntil = kClosedUntil + kSnoozeHoldTicks;
      const kTotalTicks = kHeldUntil + kSnoozeOpenTicks;
      const kOpenRange = 100 - kSnoozeMinOpenPercent;

      const tick = activityTick;
      activityTick += 1;
      if (tick >= kTotalTicks) {
        return false;
      }
      if (tick < kClosedUntil) {
        eyeOpennessPercent = 100 - div(kOpenRange * tick, kSnoozeCloseTicks);
      } else if (tick < kHeldUntil) {
        eyeOpennessPercent = kSnoozeMinOpenPercent;
      } else {
        eyeOpennessPercent = kSnoozeMinOpenPercent + div(kOpenRange * (tick - kHeldUntil), kSnoozeOpenTicks);
      }

      const zzzActive = tick >= kSnoozeZzzStartTick && tick < kHeldUntil;
      updateZzz(zzzActive ? div(tick - kSnoozeZzzStartTick, kSnoozeZzzStepTicks) % 4 : 0);
      applyShape();
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepCrossEyes
    function stepCrossEyes() {
      const kRampUpUntil = kCrossEyeRampTicks;
      const kHeldUntil = kRampUpUntil + kCrossEyeHoldTicks;
      const kTotalTicks = kHeldUntil + kCrossEyeRampTicks;

      const tick = activityTick;
      activityTick += 1;
      if (tick >= kTotalTicks) {
        return false;
      }
      if (tick < kRampUpUntil) {
        crossEyeOffset = div(kCrossEyeMaxOffset * tick, kCrossEyeRampTicks);
      } else if (tick < kHeldUntil) {
        crossEyeOffset = kCrossEyeMaxOffset;
      } else {
        crossEyeOffset = div(kCrossEyeMaxOffset * (kTotalTicks - tick), kCrossEyeRampTicks);
      }
      eyeWidthPercent = 100 - div(kCrossEyeShrinkPercent * crossEyeOffset, kCrossEyeMaxOffset);
      eyeOpennessPercent = eyeWidthPercent;
      applyShape();
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepWander
    function stepWander() {
      const tick = activityTick;
      activityTick += 1;
      if (tick >= kWanderTicks) {
        return false;
      }
      if (tick >= wanderNextChangeTick) {
        activityGazeX = rand(25) - 12;
        activityGazeY = rand(15) - 8;
        activityTiltDeg = div(activityGazeX * kWanderTiltPercent, 100);
        wanderNextChangeTick = tick + 4 + rand(8);
        applyShape();
      }
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepResizeEyes
    function stepResizeEyes() {
      const tick = activityTick;
      activityTick += 1;
      const segment = div(tick, kResizeSegmentTicks);
      if (segment >= kResizeSegments) {
        return false;
      }
      const phase = Math.min(tick % kResizeSegmentTicks, kResizeTransitionTicks);
      const progressPercent = div(phase * 100, kResizeTransitionTicks);
      const from = kResizePath[segment];
      const to = kResizePath[segment + 1];
      eyeWidthPercent = lerp(from.widthPercent, to.widthPercent, progressPercent);
      eyeOpennessPercent = lerp(from.heightPercent, to.heightPercent, progressPercent);
      applyShape();
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepReadBook
    function stepReadBook() {
      const tick = activityTick;
      activityTick += 1;
      if (tick >= kReadBookTicks) {
        return false;
      }
      const pagePhase = tick % kReadPageTicks;
      const flipStart = kReadPageTicks - kReadFlipTicks;
      const flipping = pagePhase >= flipStart;

      if (flipping) {
        const flipStep = pagePhase - flipStart;
        const half = div(kReadFlipTicks, 2);
        const flipWidth = div((flipStep < half ? flipStep : kReadFlipTicks - flipStep) * 16, half) + 2;
        book.flip.w.target = flipWidth;
        book.flip.x.target = 32 - div(flipWidth, 2);
        if (book.flip.fade.shown === 0) {
          book.flip.w.shown = book.flip.w.target;
          book.flip.x.shown = book.flip.x.target;
        }
        activityGazeX = 7;
      } else {
        activityGazeX = -7 + div((pagePhase % kReadLineTicks) * 14, kReadLineTicks);
      }
      setFadeTarget(book.flip.fade, flipping);

      activityGazeY = kGazeMaxDown;
      eyeOpennessPercent = 70;
      applyShape();
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepPet
    function stepPet() {
      const tick = activityTick;
      activityTick += 1;
      if (tick >= kPetTicks) {
        return false;
      }

      let hopOffset = 0;
      if (tick < kPetWalkInTicks) {
        pet.x = kPetStartX + div((kPetCenterX - kPetStartX) * tick, kPetWalkInTicks);
        hopOffset = div(tick, 4) % 2;
      } else if (tick < kPetSitUntilTick) {
        pet.x = kPetCenterX;
        const hopPhase = (tick - kPetWalkInTicks) % 40;
        hopOffset = hopPhase < 10 ? (hopPhase < 5 ? hopPhase : 10 - hopPhase) * 2 : 0;
      } else {
        pet.x = kPetCenterX + div((kPetExitX - kPetCenterX) * (tick - kPetSitUntilTick), kPetTicks - kPetSitUntilTick);
        hopOffset = div(tick, 4) % 2;
      }

      pet.viewX.target = pet.x;
      pet.viewY.target = kPetBaseY - hopOffset;
      pet.tailY.target = div(tick, 5) % 2 === 0 ? 12 : 8;

      const nearPet = tick >= kPetWalkInTicks - 10 && tick < kPetSitUntilTick + 10;
      bottomCoverBoost = nearPet ? kHappyCoverBoost : 0;
      activityGazeX = clamp(div(pet.x + 14 - div(kHorRes, 2), 6), -kGazeMaxX, kGazeMaxX);
      activityGazeY = kGazeMaxDown;
      applyShape();
      return true;
    }

    // eyes_display.cc: EyesDisplay::StepCook
    function stepCook() {
      const tick = activityTick;
      activityTick += 1;
      if (tick >= kCookTicks) {
        return false;
      }

      for (let i = 0; i < 3; i += 1) {
        const flameHeight = 6 + ((div(tick, 3) + i) % 3) * 2;
        cook.flames[i].h.target = flameHeight;
        cook.flames[i].y.target = 124 - flameHeight;
      }

      const tossTicks = kCookTossCount * kCookTossTicks;
      if (tick < tossTicks) {
        const phase = tick % kCookTossTicks;
        const air = Math.min(phase, kCookAirTicks);
        const lift = div(kCookTossHeight * 4 * air * (kCookAirTicks - air), kCookAirTicks * kCookAirTicks);
        const midAir = phase > 8 && phase < 22;
        const foodHeight = midAir ? 3 : 6;
        const foodY = kCookRestY - lift + (6 - foodHeight);

        if (phase === 0) {
          cook.food.cookedPercent.target = div(tick, kCookTossTicks) % 2 === 0 ? 0 : 100;
        }
        cook.food.h.target = foodHeight;
        cook.food.y.target = foodY;
        activityGazeY = kGazeMaxDown - div((kCookRestY - foodY) * 9, kCookTossHeight);
        bottomCoverBoost = 0;
      } else {
        cook.food.cookedPercent.target = 100;
        cook.food.h.target = 6;
        cook.food.y.target = kCookRestY;
        for (let i = 0; i < 2; i += 1) {
          const puff = cook.steam[i];
          const cycleStep = (div(tick, 3) + i * 5) % kSteamCycleSteps;
          puff.y.target = 96 - cycleStep;
          if (puff.fade.shown === 0) {
            puff.y.shown = puff.y.target;
          }
          setFadeTarget(puff.fade, cycleStep < kSteamFadeOutStep);
        }
        activityGazeY = kGazeMaxDown - 1;
        bottomCoverBoost = kHappyCoverBoost;
      }
      activityGazeX = 0;
      applyShape();
      return true;
    }

    const activitySteppers = {
      look_around: stepLookAround,
      follow_ball: stepFollowBall,
      snooze: stepSnooze,
      cross_eyes: stepCrossEyes,
      wander: stepWander,
      resize_eyes: stepResizeEyes,
      read_book: stepReadBook,
      pet: stepPet,
      cook: stepCook,
    };

    // eyes_display.cc: EyesDisplay::StepActiveActivity
    function stepActiveActivity() {
      const stepper = activitySteppers[activityKey];
      return stepper ? stepper() : false;
    }

    // eyes_display.cc: EyesDisplay::StepIdle (attention, duration scaling; auto-start omitted)
    function step() {
      const listening = attentionMode === 'listening';
      const speaking = attentionMode === 'speaking';
      const deviceIdle = attentionMode === 'idle';
      const infoActive = infoMode !== null;
      stepAttention(
        listening && !infoActive ? config.listeningScalePercent : speaking && !infoActive ? config.speakingScalePercent : 100,
        listening && !infoActive ? kListeningOffsetY : speaking && !infoActive ? kSpeakingOffsetY : 0
      );
      if (listening && activityKey !== null) {
        registerUserActivity();
      }
      if (listening && !subtitleHiddenByListening) {
        subtitleHiddenByListening = true;
        subtitleClearPending = true;
        updateSubtitleFade();
      } else if (!listening && subtitleHiddenByListening) {
        subtitleHiddenByListening = false;
        if (subtitleClearPending) {
          subtitleClearPending = false;
          subtitleText = '';
        }
        updateSubtitleFade();
      }
      if (infoActive) {
        stepInfo(listening, speaking);
        return;
      }
      if (listening || (speaking && attentionScalePercent !== 100)) {
        return;
      }
      if (!deviceIdle && activityKey !== null) {
        registerUserActivity();
        return;
      }
      if (activityKey === null) {
        return;
      }

      let stillRunning = true;
      const percent = Math.max(1, config.idleDurationPercent);
      durationAccumulator += 100;
      while (stillRunning && durationAccumulator >= percent) {
        durationAccumulator -= percent;
        stillRunning = stepActiveActivity();
      }

      if (!stillRunning) {
        stopIdleActivity();
      }
    }

    // eyes_display.cc: EyesDisplay::StepBlinkCycle
    function fireBlinkTimer() {
      if (eyesClosed) {
        eyesClosed = false;
        applyShape();
        const span = config.blinkMaxMs > config.blinkMinMs ? config.blinkMaxMs - config.blinkMinMs : 0;
        blinkPeriodMs = config.blinkMinMs + (span > 0 ? rand(span) : 0);
        return;
      }
      const roll = rand(3);
      idleGazeX = roll === 0 ? -5 : roll === 1 ? 5 : 0;
      eyesClosed = true;
      applyShape();
      blinkPeriodMs = kBlinkClosedMs;
    }

    function stepBlink(deltaMs) {
      blinkElapsedMs += deltaMs;
      if (blinkElapsedMs >= blinkPeriodMs) {
        blinkElapsedMs = 0;
        fireBlinkTimer();
      }
    }

    // eyes_display.cc: EyesDisplay::SetEmotion
    function setEmotion(name) {
      registerUserActivity();
      neutral = name === undefined || name === null || name === 'neutral';
      laughing = name === 'laughing';
      laughTick = 0;
      shape = shapeForEmotion(name);
      eyesClosed = false;
      applyShape();
    }

    function setAttention(mode) {
      attentionMode = mode === 'listening' || mode === 'speaking' ? mode : 'idle';
    }

    function setConfig(nextConfig) {
      config = parseConfig(nextConfig);
      applyShape();
    }

    // eyes_display.cc: EyesDisplay::SetChatMessage
    function setSubtitle(text, role) {
      registerUserActivity();
      subtitleRole = role === 'user' ? 'user' : 'assistant';
      subtitleClearPending = false;
      subtitleText = text === undefined || text === null ? '' : String(text);
    }

    function stopActivity() {
      stopIdleActivity();
    }

    function activity() {
      return activityKey;
    }

    function isNeutral() {
      return neutral;
    }

    // eyes_display.cc: EyesDisplay::CreateProps (zzz blocks)
    function zzzRects(i, y) {
      const x = kZzzBaseX[i];
      const size = kZzzSizes[i];
      const t = kZzzThickness;
      const span = size - t;
      const color = config.eyeColor;
      const rects = [block(x, y, size, t, div(t, 2), color), block(x, y + span, size, t, div(t, 2), color)];
      let dot = 0;
      for (; dot <= span; dot += kZzzDotStep) {
        rects.push(block(x + span - dot, y + dot, t, t, t, color));
      }
      if (dot - kZzzDotStep !== span) {
        rects.push(block(x, y + span, t, t, t, color));
      }
      return rects;
    }

    function bookRects() {
      const rects = [
        block(32, 94, 31, 24, 2, kPageColor),
        block(65, 94, 31, 24, 2, kPageColor),
        block(63, 94, 2, 25, 0, kWoodColor),
      ];
      for (let line = 0; line < 3; line += 1) {
        rects.push(block(37, 99 + line * 6, 21, 2, 1, kTextLineColor));
        rects.push(block(70, 99 + line * 6, 21, 2, 1, kTextLineColor));
      }
      return rects;
    }

    function petRects() {
      const x = pet.viewX.shown;
      const y = pet.viewY.shown;
      return [
        block(x + 22, y + pet.tailY.shown, 4, 12, 2, kCatColor),
        block(x + 2, y + 12, 20, 14, 7, kCatColor),
        block(x + 3, y + 3, 18, 14, 7, kCatColor),
        block(x + 3, y, 5, 6, 1, kCatEarColor),
        block(x + 16, y, 5, 6, 1, kCatEarColor),
        block(x + 8, y + 8, 2, 3, 1, kBackground),
        block(x + 14, y + 8, 2, 3, 1, kBackground),
        block(x + 11, y + 12, 2, 2, 1, kCatNoseColor),
      ];
    }

    const fadeFields = (fade) => ({ visible: !fade.hidden, opacity: fade.shown });

    // eyes_display.cc: EyesDisplay::BeginInfo
    function beginInfo(mode) {
      registerUserActivity();
      infoMode = mode;
      infoTick = 0;
      infoSawSpeaking = false;
      subtitleHiddenByInfo = true;
      updateSubtitleFade();
    }

    // eyes_display.cc: EyesDisplay::FinishInfo
    function finishInfo() {
      infoMode = null;
      infoTick = 0;
      infoEyeScalePercent = 100;
      infoOffsetY = 0;
      infoGazeY = 0;
      setEyesVisible(true);
      setFadeTarget(infoFade, false);
      setFadeTarget(weatherFade, false);
      subtitleHiddenByInfo = false;
      updateSubtitleFade();
      applyShape();
    }

    // eyes_display.cc: EyesDisplay::SetEyesVisible
    function setEyesVisible(visible) {
      eyeFade.forEach((fade) => setFadeTarget(fade, visible));
    }

    // eyes_display.cc: EyesDisplay::ShowClock
    function showClock(hour, minute) {
      const cells = buildClockCells(clamp(hour, 0, 23), clamp(minute, 0, 59));
      beginInfo('clock');
      particleCount = cells.length;
      particleSize = kClockCellSize;
      particleColor = config.eyeColor;
      cells.forEach((cell, i) => {
        particles[i].cellX = cell.x;
        particles[i].cellY = cell.y;
      });
    }

    // eyes_display.cc: EyesDisplay::ShowWeather
    function showWeather(reading) {
      const temperature = buildTemperatureCells(reading.temperatureC);
      beginInfo('weather');
      weather = {
        place: asciiOnly(reading.place, 18),
        temperatureC: reading.temperatureC,
        maxC: reading.maxC,
        minC: reading.minC,
        humidityPercent: reading.humidityPercent,
        kind: reading.kind,
      };
      particleCount = temperature.cells.length;
      particleSize = kTempCellSize;
      particleColor = kTempColor;
      temperature.cells.forEach((cell, i) => {
        particles[i].cellX = cell.x;
        particles[i].cellY = cell.y;
      });
      degreeX = temperature.endX;
      for (let i = 0; i < 3; i += 1) {
        dropOpacity[i] = 0;
        flakeOpacity[i] = 0;
        dropY[i].shown = dropY[i].target = kWeatherIconY + kPrecipitationTop;
        flakeY[i].shown = flakeY[i].target = kWeatherIconY + kPrecipitationTop;
        fogDx[i].shown = fogDx[i].target = 0;
      }
      boltFade.forEach((fade) => Object.assign(fade, newFade(0, true)));
      rayAngle.shown = rayAngle.target = 0;
      cloudBob.shown = cloudBob.target = 0;
    }

    // eyes_display.cc: EyesDisplay::StepInfo
    function stepInfo(listening, speaking) {
      infoSawSpeaking = infoSawSpeaking || speaking;
      const dismissTick = infoMode === 'clock' ? kClockHoldEndTick : kWeatherFadeOutTick;
      if (listening && infoSawSpeaking && infoTick < dismissTick) {
        infoTick = dismissTick;
      }
      const tick = infoTick;
      infoTick += 1;
      const running = infoMode === 'clock' ? stepInfoClock(tick) : stepInfoWeather(tick);
      if (!running) {
        finishInfo();
      }
    }

    // eyes_display.cc: EyesDisplay::StepInfoClock
    function stepInfoClock(tick) {
      if (tick === 0) {
        for (let i = 0; i < particleCount; i += 1) {
          const side = i % 2;
          const width = Math.max(1, shownGeometry.width);
          const height = Math.max(1, shownGeometry.openHeight);
          const x = div(kHorRes, 2) + shownGeometry.centerX[side] - div(width, 2) + ((i * 7) % width) - div(particleSize, 2);
          const y = div(kVerRes, 2) + shownGeometry.centerY - div(height, 2) + ((i * 11) % height) - div(particleSize, 2);
          particles[i].scatterX = x;
          particles[i].scatterY = y;
          particles[i].x = { shown: x, target: x };
          particles[i].y = { shown: y, target: y };
        }
        setFadeTarget(infoFade, true);
        setEyesVisible(false);
        infoEyeScalePercent = kInfoEyeShrinkPercent;
        applyShape();
      }
      for (let i = 0; i < particleCount; i += 1) {
        const stagger = (i * 5) % kClockStaggerTicks;
        if (tick === kClockFormStartTick + stagger) {
          particles[i].x.target = particles[i].cellX;
          particles[i].y.target = particles[i].cellY;
        }
        if (tick === kClockHoldEndTick + stagger) {
          particles[i].x.target = particles[i].scatterX;
          particles[i].y.target = particles[i].scatterY;
        }
      }
      if (tick === kClockEyesBackTick) {
        setEyesVisible(true);
        infoEyeScalePercent = 100;
        applyShape();
      }
      if (tick === kClockParticlesFadeTick) {
        setFadeTarget(infoFade, false);
      }
      return tick + 1 < kClockEndTick;
    }

    // eyes_display.cc: EyesDisplay::StepInfoWeather
    function stepInfoWeather(tick) {
      if (tick === 0) {
        for (let i = 0; i < particleCount; i += 1) {
          particles[i].x = { shown: particles[i].cellX, target: particles[i].cellX };
          particles[i].y = { shown: particles[i].cellY, target: particles[i].cellY };
        }
        setFadeTarget(infoFade, true);
        setFadeTarget(weatherFade, true);
        infoEyeScalePercent = kWeatherEyeScalePercent;
        infoOffsetY = kWeatherEyeOffsetY;
        applyShape();
      }
      if (tick < kWeatherEyesBackTick) {
        const gaze = kWeatherGazePath[div(tick, kWeatherGazeHoldTicks) % 4];
        if (gaze !== infoGazeY) {
          infoGazeY = gaze;
          applyShape();
        }
      }
      const groups = groupsForKind(weather.kind);
      rayAngle.target = tick * kRayAngleStepDeg;
      cloudBob.target = (div(tick, kCloudBobPeriodTicks) % 2) * 2;
      for (let i = 0; i < 3; i += 1) {
        const dropPhase = (tick + i * 8) % kDropPeriodTicks;
        dropY[i].target = kWeatherIconY + kPrecipitationTop + div(dropPhase * kPrecipitationTravel, kDropPeriodTicks);
        if (dropPhase === 0) dropY[i].shown = dropY[i].target;
        const flakePhase = (tick + i * 12) % kFlakePeriodTicks;
        flakeY[i].target = kWeatherIconY + kPrecipitationTop + div(flakePhase * kPrecipitationTravel, kFlakePeriodTicks);
        if (flakePhase === 0) flakeY[i].shown = flakeY[i].target;
        if (groups & kGroupDrops) dropOpacity[i] = precipitationOpacityPercent(dropPhase, kDropPeriodTicks);
        if (groups & kGroupFlakes) flakeOpacity[i] = precipitationOpacityPercent(flakePhase, kFlakePeriodTicks);
        fogDx[i].target = (i % 2 === 0 ? 1 : -1) * (div(tick, kCloudBobPeriodTicks) % 2) * 4;
      }
      if (groups & kGroupBolt) {
        boltFade.forEach((fade) => setFadeTarget(fade, tick % kBoltPeriodTicks < kBoltOnTicks && tick < kWeatherFadeOutTick));
      }
      if (tick === kWeatherFadeOutTick) {
        setFadeTarget(infoFade, false);
        setFadeTarget(weatherFade, false);
      }
      if (tick === kWeatherEyesBackTick) {
        infoEyeScalePercent = 100;
        infoOffsetY = 0;
        infoGazeY = 0;
        applyShape();
      }
      return tick + 1 < kWeatherEndTick;
    }

    // eyes_display.cc: EyesDisplay::StepInfoProps
    function stepInfoProps() {
      for (let i = 0; i < particleCount; i += 1) {
        particles[i].x.shown = easeTowardPercent(particles[i].x.shown, particles[i].x.target, kParticleEasePercent);
        particles[i].y.shown = easeTowardPercent(particles[i].y.shown, particles[i].y.target, kParticleEasePercent);
      }
      if (infoMode !== 'weather') {
        return;
      }
      easeProp(rayAngle);
      easeProp(cloudBob);
      for (let i = 0; i < 3; i += 1) {
        easeProp(dropY[i]);
        easeProp(flakeY[i]);
        easeProp(fogDx[i]);
      }
    }

    function weatherShapes() {
      const groups = groupsForKind(weather.kind);
      const part = (x, y, w, h, radius, color, extra) =>
        Object.assign(block(kWeatherIconX + x, kWeatherIconY + y, w, h, radius, color), { opacity: 100, rotationDeg: 0 }, extra);
      const cloudColor = groups & kGroupDarkCloud ? kCloudDark : kCloudLight;
      const shapes = [];
      if (groups & kGroupSun) {
        for (let i = 0; i < 4; i += 1) shapes.push(part(26, 4, 4, 48, 2, kRayColor, { rotationDeg: rayAngle.shown + 45 * i }));
        shapes.push(part(11, 11, 34, 34, 17, kBackground));
        shapes.push(part(15, 15, 26, 26, 13, kSunYellow));
      }
      if (groups & kGroupSmallSun) shapes.push(part(2, 6, 24, 24, 12, kSunYellow));
      if (groups & kGroupCloud) {
        shapes.push(part(6, 22 + cloudBob.shown, 46, 16, 8, cloudColor));
        shapes.push(part(12, 10 + cloudBob.shown, 20, 20, 10, cloudColor));
        shapes.push(part(26, 6 + cloudBob.shown, 26, 26, 13, cloudColor));
      }
      for (let i = 0; i < 3; i += 1) {
        if (groups & kGroupDrops) {
          shapes.push(Object.assign(block(kWeatherIconX + 14 + 12 * i, dropY[i].shown, 3, 8, 2, kDropBlue), { opacity: dropOpacity[i], rotationDeg: 0 }));
        }
        if (groups & kGroupFlakes) {
          shapes.push(Object.assign(block(kWeatherIconX + 14 + 12 * i, flakeY[i].shown, 5, 5, 2, kFlakeWhite), { opacity: flakeOpacity[i], rotationDeg: 0 }));
        }
        if (groups & kGroupFog) {
          shapes.push(part(10 + (i % 2) * 6 + fogDx[i].shown, 40 + 8 * i, 36, 4, 2, kFogLine));
        }
      }
      if (groups & kGroupBolt) {
        shapes.push(part(27, 38, 6, 13, 1, kBoltYellow, { opacity: boltFade[0].hidden ? 0 : boltFade[0].shown, rotationDeg: 25 }));
        shapes.push(part(22, 48, 6, 13, 1, kBoltYellow, { opacity: boltFade[1].hidden ? 0 : boltFade[1].shown, rotationDeg: 25 }));
      }
      shapes.push(Object.assign(block(degreeX + 3, kTempTopY, 8, 8, 4, kTempColor), { opacity: 100, rotationDeg: 0 }));
      shapes.push(Object.assign(block(degreeX + 5, kTempTopY + 2, 4, 4, 2, kBackground), { opacity: 100, rotationDeg: 0 }));
      shapes.push(Object.assign(block(64, 95, 8, 8, 4, kHumidityColor), { opacity: 100, rotationDeg: 0 }));
      shapes.push(Object.assign(block(65, 91, 5, 5, 1, kHumidityColor), { opacity: 100, rotationDeg: 45 }));
      return shapes;
    }

    function weatherLabels() {
      return [
        { symbol: 'up', text: String(weather.maxC), x: 62, y: 70, color: kMaxColor },
        { symbol: 'down', text: String(weather.minC), x: 94, y: 70, color: kMinColor },
        { symbol: '', text: weather.humidityPercent + '%', x: 76, y: 90, color: kHumidityColor },
        { symbol: '', text: weather.place, x: 0, y: 108, w: kHorRes, align: 'center', color: kUserTextColor },
      ];
    }

    function infoFrame() {
      return {
        particles: Object.assign(fadeFields(infoFade), {
          rects: particles.slice(0, particleCount).map((particle) =>
            block(particle.x.shown, particle.y.shown, particleSize, particleSize, 1, particleColor)
          ),
        }),
        weather: Object.assign(fadeFields(weatherFade), {
          shapes: weather ? weatherShapes() : [],
          labels: weather ? weatherLabels() : [],
        }),
      };
    }

    function frame() {
      return {
        background: kBackground,
        eyes: buildEyeLayout(),
        ball: Object.assign(fadeFields(ball.fade), {
          x: ball.viewX.shown,
          y: ball.viewY.shown,
          w: kBallSize,
          h: kBallSize,
          radius: Math.floor(kBallSize / 2),
          color: kBallColor,
        }),
        zzz: zzz.map((entry, i) =>
          Object.assign(fadeFields(entry.fade), {
            x: kZzzBaseX[i],
            y: entry.y.shown,
            rects: zzzRects(i, entry.y.shown),
          })
        ),
        book: Object.assign(fadeFields(book.fade), {
          rects: bookRects(),
          flip: Object.assign(fadeFields(book.flip.fade), {
            x: 32 + book.flip.x.shown,
            y: 94,
            w: book.flip.w.shown,
            h: 24,
            radius: 2,
            color: kFlipPageColor,
          }),
        }),
        pet: Object.assign(fadeFields(pet.fade), {
          x: pet.viewX.shown,
          y: pet.viewY.shown,
          tailY: pet.tailY.shown,
          rects: petRects(),
        }),
        cook: Object.assign(fadeFields(cook.fade), {
          pan: block(30, 106, 56, 8, 4, kPanColor),
          handle: block(86, 108, 24, 4, 2, kWoodColor),
          flames: cook.flames.map((flame) => block(flame.x, flame.y.shown, 6, flame.h.shown, 3, kFlameOrange)),
          steam: cook.steam.map((puff) =>
            Object.assign(block(puff.x, puff.y.shown, 3, 8, 1, kSteamColor), fadeFields(puff.fade))
          ),
          food: block(44, cook.food.y.shown, 28, cook.food.h.shown, 3, foodColor()),
        }),
        info: infoFrame(),
        subtitle: Object.assign(fadeFields(subtitleFade), {
          text: subtitleText,
          color: subtitleRole === 'user' ? kUserTextColor : config.assistantTextColor,
          x: div(kHorRes - (kHorRes - 8), 2),
          y: kVerRes - kSubtitleHeight - 2,
          w: kHorRes - 8,
          h: kSubtitleHeight,
        }),
      };
    }

    applyShape();

    return {
      setConfig,
      setEmotion,
      setAttention,
      startActivity,
      showClock,
      showWeather,
      infoMode: () => infoMode,
      stopInfo: () => {
        if (infoMode !== null) finishInfo();
      },
      stopActivity,
      activity,
      isNeutral,
      step,
      stepMotion,
      stepBlink,
      setSubtitle,
      frame,
      tickMs: kIdleTickMs,
      motionTickMs: kMotionTickMs,
    };
  }

  return { createEngine, kActivityKeys, kShapes, kWeatherKinds };
});
