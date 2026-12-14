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
  const kBallSize = 7;
  const kBallAreaTop = 76;
  const kBallAreaMargin = 4;
  const kBallSpeedX = 3;
  const kBallSpeedY = 2;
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

  const kLookAroundPath = [
    { x: -9, y: 0 }, { x: 9, y: 0 }, { x: 0, y: -5 }, { x: -9, y: 4 }, { x: 9, y: 4 }, { x: 0, y: 0 },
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
    'look_around', 'follow_ball', 'snooze', 'cross_eyes', 'wander', 'resize_eyes', 'read_book', 'pet', 'cook',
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

  function createEngine(initialConfig, rng = Math.random) {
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
        div(div(shape.width * eyeWidthPercent * attentionScalePercent, 10000) * config.eyeWidthPercent, 100),
        kClosedEyeHeight,
        maxEyeWidth
      );
      const openHeight = Math.max(
        kClosedEyeHeight,
        div(div(shape.height * eyeOpennessPercent * attentionScalePercent, 10000) * config.eyeHeightPercent, 100)
      );
      const gazeX = shape.gazeX + idleGazeX + activityGazeX;
      const gazeY = shape.gazeY + activityGazeY;
      const centerX = [0, 1].map((side) => {
        const direction = side === 0 ? -1 : 1;
        return direction * (div(config.eyeGapPx, 2) + div(width, 2)) + gazeX - direction * crossEyeOffset;
      });
      return {
        width,
        openHeight,
        radius: shape.radius,
        centerX,
        centerY: kEyeCenterY + gazeY + attentionOffsetY,
        topCover: shape.topCover,
        topTiltDeg: shape.topTiltDeg,
        bottomCover: shape.bottomCover + bottomCoverBoost,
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
      stepFade(subtitleFade);
      if (subtitleClearPending && subtitleFade.shown === 0) {
        subtitleClearPending = false;
        subtitleText = '';
      }
    }

    // eyes_display.cc: EyesDisplay::UpdateSubtitleFade
    function updateSubtitleFade() {
      setFadeTarget(subtitleFade, !subtitleHiddenByActivity && !subtitleHiddenByListening);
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
      eyeOpennessPercent = 100;
      eyeWidthPercent = 100;
      bottomCoverBoost = 0;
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
      activityKey = key;
      activityTick = 0;
      durationAccumulator = 0;
      wanderNextChangeTick = 0;

      switch (key) {
        case 'follow_ball':
          ball.x = kBallAreaMargin + rand(90);
          ball.y = kBallAreaTop + rand(30);
          ball.dx = rand(2) === 0 ? kBallSpeedX : -kBallSpeedX;
          ball.dy = rand(2) === 0 ? kBallSpeedY : -kBallSpeedY;
          ball.viewX = eased(ball.x);
          ball.viewY = eased(ball.y);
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
      if (ball.y <= kBallAreaTop) {
        ball.y = kBallAreaTop;
        ball.dy = Math.abs(ball.dy);
      } else if (ball.y >= maxY) {
        ball.y = maxY;
        ball.dy = -Math.abs(ball.dy);
      }
      ball.viewX.target = ball.x;
      ball.viewY.target = ball.y;

      const ballOffsetFromCenter = ball.x + div(kBallSize, 2) - div(kHorRes, 2);
      activityGazeX = clamp(div(ballOffsetFromCenter, 6), -kGazeMaxX, kGazeMaxX);
      activityGazeY = clamp(div(ball.y - kBallAreaTop, 8), 0, kGazeMaxDown);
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
      stepAttention(
        listening ? config.listeningScalePercent : speaking ? config.speakingScalePercent : 100,
        listening ? kListeningOffsetY : speaking ? kSpeakingOffsetY : 0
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

  return { createEngine, kActivityKeys, kShapes };
});
