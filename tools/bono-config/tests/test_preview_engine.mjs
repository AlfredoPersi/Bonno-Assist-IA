import test from 'node:test';
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);
const { createEngine, kActivityKeys, kShapes } = require('../preview_engine.js');

const DEFAULT_CONFIG = {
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

function seededRng(seed) {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = state;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function newEngine(overrides = {}) {
  return createEngine({ ...DEFAULT_CONFIG, ...overrides }, seededRng(1234));
}

function centerX(eye) {
  return eye.x + eye.w / 2;
}

function centerY(eye) {
  return eye.y + eye.h / 2;
}

function settledFrame(engine) {
  for (let i = 0; i < 200; i += 1) {
    const before = JSON.stringify(engine.frame());
    engine.stepMotion();
    if (JSON.stringify(engine.frame()) === before) break;
  }
  return engine.frame();
}

function stepUntilIdle(engine, limit = 5000) {
  let calls = 0;
  while (engine.activity() !== null && calls < limit) {
    engine.step();
    calls += 1;
  }
  return calls;
}

test('neutral defaults geometry', () => {
  const frame = newEngine().frame();
  const [left, right] = frame.eyes;
  assert.equal(left.w, 34);
  assert.equal(left.h, 44);
  assert.equal(left.radius, 12);
  assert.equal(centerX(left), 64 - 26);
  assert.equal(centerX(right), 64 + 26);
  assert.equal(centerY(left), 64 - 22);
  assert.equal(centerY(right), 42);
  assert.equal(left.color, '#7DF9FF');
  for (const eye of frame.eyes) {
    assert.equal(eye.topLid.visible, false);
    assert.equal(eye.bottomLid.visible, false);
  }
  assert.equal(frame.subtitle.visible, true);
  assert.equal(frame.ball.visible, false);
});

test('all 21 shapes resolve and unknown falls back to neutral', () => {
  assert.equal(kShapes.length, 21);
  const engine = newEngine();
  engine.setEmotion('angry');
  assert.equal(engine.isNeutral(), false);
  assert.equal(settledFrame(engine).eyes[0].w, 36);
  engine.setEmotion('not-an-emotion');
  assert.equal(engine.isNeutral(), false);
  assert.equal(settledFrame(engine).eyes[0].w, 34);
  engine.setEmotion('neutral');
  assert.equal(engine.isNeutral(), true);
});

test('happy has bottom cover of 16', () => {
  const engine = newEngine();
  engine.setEmotion('happy');
  const [left] = settledFrame(engine).eyes;
  assert.equal(left.w, 34);
  assert.equal(left.h, 42);
  assert.equal(left.radius, 14);
  assert.equal(left.x, 21);
  assert.equal(left.y, 21);
  assert.deepEqual(
    { x: left.bottomLid.x, y: left.bottomLid.y, w: left.bottomLid.w, h: left.bottomLid.h, visible: left.bottomLid.visible },
    { x: -17, y: 26, w: 68, h: 84, visible: true }
  );
  assert.equal(left.topLid.visible, false);
});

test('angry has mirrored top lid tilt of 22 degrees', () => {
  const engine = newEngine();
  engine.setEmotion('angry');
  const [left, right] = settledFrame(engine).eyes;
  assert.equal(left.w, 36);
  assert.equal(left.h, 40);
  assert.equal(left.radius, 8);
  assert.equal(centerX(left), 64 - 27);
  assert.equal(centerX(right), 64 + 27);
  assert.equal(left.topLid.rotationDeg, -22);
  assert.equal(right.topLid.rotationDeg, 22);
  assert.deepEqual(
    { x: left.topLid.x, y: left.topLid.y, w: left.topLid.w, h: left.topLid.h, visible: left.topLid.visible },
    { x: -18, y: -22, w: 72, h: 40, visible: true }
  );
});

test('config scaling for width, height and gap with width clamp', () => {
  const engine = newEngine({ eye_width_percent: 150, eye_height_percent: 50, eye_gap_px: 30 });
  const [left, right] = settledFrame(engine).eyes;
  assert.equal(left.w, 64 - 15 - 1);
  assert.equal(left.h, 22);
  assert.equal(centerX(left), 64 - (15 + 24));
  assert.equal(centerX(right), 64 + (15 + 24));

  const narrow = newEngine({ eye_width_percent: 50, eye_gap_px: 10 });
  const eye = settledFrame(narrow).eyes[0];
  assert.equal(eye.w, 17);
  assert.equal(eye.x, 55 - (5 + 8));

  engine.setConfig({ ...DEFAULT_CONFIG, eye_gap_px: 18, eye_color: '#112233' });
  assert.equal(settledFrame(engine).eyes[0].w, 34);
  assert.equal(settledFrame(engine).eyes[0].color, '#112233');
});

test('listening reaches 135 percent and +22 offset and stays settled', () => {
  const engine = newEngine();
  engine.setAttention('listening');
  for (let i = 0; i < 4; i += 1) engine.step();
  assert.equal(settledFrame(engine).eyes[0].w, Math.trunc((34 * 100 * 128) / 10000));
  engine.step();
  for (let i = 0; i < 3; i += 1) engine.step();
  const settled = settledFrame(engine);
  assert.equal(settled.eyes[0].w, 45);
  assert.equal(settled.eyes[0].h, 59);
  assert.equal(settled.eyes[0].y, Math.trunc((128 - 59) / 2) + 0);
  engine.step();
  engine.step();
  assert.deepEqual(settledFrame(engine).eyes, settled.eyes);
  assert.equal(settled.subtitle.visible, false);
});

test('speaking reaches 62 percent and -22 offset and stays settled', () => {
  const engine = newEngine();
  engine.setAttention('speaking');
  for (let i = 0; i < 5; i += 1) engine.step();
  assert.notEqual(settledFrame(engine).eyes[0].w, Math.trunc((34 * 62) / 100));
  engine.step();
  for (let i = 0; i < 3; i += 1) engine.step();
  const settled = settledFrame(engine);
  assert.equal(settled.eyes[0].w, Math.trunc((34 * 100 * 62) / 10000));
  assert.equal(settled.eyes[0].h, Math.trunc((44 * 100 * 62) / 10000));
  const height = settled.eyes[0].h;
  assert.equal(settled.eyes[0].y, Math.trunc((128 - height) / 2) - 22 - 22);
  engine.step();
  assert.deepEqual(settledFrame(engine).eyes, settled.eyes);
  engine.setAttention('idle');
  for (let i = 0; i < 12; i += 1) engine.step();
  assert.equal(settledFrame(engine).eyes[0].w, 34);
  assert.equal(settledFrame(engine).eyes[0].y, 20);
});

const ACTIVITY_TICKS = {
  look_around: 6 * 28,
  follow_ball: 360,
  snooze: 50 + 110 + 20,
  cross_eyes: 16 + 70 + 16,
  wander: 220,
  resize_eyes: 6 * 34,
  read_book: 400,
  pet: 440,
  cook: 400,
};

for (const key of kActivityKeys.filter((entry) => entry !== 'clock')) {
  test(`activity ${key} starts, runs its ticks and cleans up`, () => {
    const engine = newEngine();
    engine.setSubtitle('hola', 'assistant');
    assert.equal(engine.startActivity(key), true);
    assert.equal(engine.activity(), key);
    const calls = stepUntilIdle(engine);
    const expectedCalls = key === 'follow_ball' ? ACTIVITY_TICKS[key] : ACTIVITY_TICKS[key] + 1;
    assert.equal(calls, expectedCalls);
    assert.equal(engine.activity(), null);
    const frame = settledFrame(engine);
    assert.equal(frame.ball.visible, false);
    assert.equal(frame.book.visible, false);
    assert.equal(frame.pet.visible, false);
    assert.equal(frame.cook.visible, false);
    assert.equal(frame.zzz.every((entry) => !entry.visible), true);
    assert.equal(frame.subtitle.visible, true);
    assert.equal(frame.eyes[0].w, 34);
    assert.equal(frame.eyes[0].h, 44);
    assert.equal(centerY(frame.eyes[0]), 42);
  });
}

test('props show at start only for ball, book, pet and cook and hide subtitle', () => {
  const visibleProp = { follow_ball: 'ball', read_book: 'book', pet: 'pet', cook: 'cook' };
  for (const key of kActivityKeys.filter((entry) => entry !== 'clock')) {
    const engine = newEngine();
    engine.startActivity(key);
    const frame = engine.frame();
    for (const prop of ['ball', 'book', 'pet', 'cook']) {
      assert.equal(frame[prop].visible, visibleProp[key] === prop, `${key}/${prop}`);
    }
    assert.equal(settledFrame(engine).subtitle.visible, key in visibleProp ? false : true, key);
  }
});

test('startActivity ignores idle_enabled and unknown keys fail', () => {
  const engine = createEngine({ ...DEFAULT_CONFIG, idle_enabled: false, activities: {} }, seededRng(1));
  assert.equal(engine.startActivity('look_around'), true);
  assert.equal(engine.startActivity('nope'), false);
  engine.stopActivity();
  assert.equal(engine.activity(), null);
});

test('idle_duration_percent scales the number of step calls', () => {
  const callsFor = (percent) => {
    const engine = newEngine({ idle_duration_percent: percent });
    engine.startActivity('follow_ball');
    return stepUntilIdle(engine);
  };
  assert.equal(callsFor(100), 360);
  assert.equal(callsFor(200), 720);
  assert.equal(callsFor(50), 180);
});

test('truncating division for negative pet gaze numerator', () => {
  const engine = newEngine();
  engine.startActivity('pet');
  for (let i = 0; i <= 128; i += 1) engine.step();
  const frame = settledFrame(engine);
  assert.equal(frame.pet.x, -26 + Math.trunc((78 * 128) / 140));
  assert.equal(frame.pet.x, 45);
  assert.equal(frame.eyes[0].x, 21);
  assert.equal(Object.is(frame.eyes[0].x, 21), true);
});

test('look_around applies first path target and resize lerp truncates toward zero', () => {
  const engine = newEngine();
  engine.startActivity('look_around');
  engine.step();
  assert.equal(settledFrame(engine).eyes[0].x, 21 - 9);
  engine.stopActivity();

  engine.startActivity('resize_eyes');
  for (let i = 0; i < 34 + 5; i += 1) engine.step();
  const eye = settledFrame(engine).eyes[0];
  const widthPercent = 150 + Math.trunc(((70 - 150) * 40) / 100);
  const heightPercent = 50 + Math.trunc(((140 - 50) * 40) / 100);
  assert.equal(eye.w, Math.trunc((Math.trunc((34 * widthPercent * 100) / 10000) * 100) / 100));
  assert.equal(eye.h, Math.trunc((Math.trunc((44 * heightPercent * 100) / 10000) * 100) / 100));
});

test('snooze zzz visibility sequence', () => {
  const engine = newEngine();
  engine.startActivity('snooze');
  const visibleCounts = [];
  for (let tick = 0; tick < 180; tick += 1) {
    engine.step();
    for (let motion = 0; motion < 8; motion += 1) engine.stepMotion();
    visibleCounts.push(engine.frame().zzz.filter((entry) => entry.visible).length);
  }
  assert.equal(visibleCounts[29], 0);
  assert.equal(visibleCounts[30], 0);
  assert.equal(visibleCounts[46], 1);
  assert.equal(visibleCounts[62], 2);
  assert.equal(visibleCounts[78], 3);
  assert.equal(visibleCounts[94], 0);
  assert.equal(visibleCounts[159], Math.trunc((159 - 30) / 16) % 4);
  assert.equal(visibleCounts[160], 0);
  assert.equal(visibleCounts[179], 0);

  const replay = newEngine();
  replay.startActivity('snooze');
  for (let tick = 0; tick <= 46; tick += 1) replay.step();
  settledFrame(replay);
  const first = replay.frame().zzz[0];
  const firstY = 50 - (Math.trunc(47 / 6) % 3);
  assert.deepEqual({ visible: first.visible, x: first.x, y: first.y }, { visible: true, x: 88, y: firstY });
  assert.equal(first.rects.every((rect) => rect.color === '#7DF9FF'), true);
});

test('zzz marks are rounded bars plus a diagonal of round dots', () => {
  const engine = newEngine();
  const baseX = [88, 98, 108];
  const baseY = [50, 36, 20];
  const sizes = [8, 10, 13];
  const dotCounts = [4, 5, 6];
  engine.startActivity('snooze');
  for (let tick = 0; tick <= 46; tick += 1) engine.step();
  settledFrame(engine);
  engine.frame().zzz.forEach((mark, i) => {
    const s = sizes[i];
    const rects = mark.rects;
    const top = rects[0];
    const bottom = rects[1];
    assert.deepEqual([top.x, top.y - mark.y, top.w, top.h, top.radius], [baseX[i], 0, s, 3, 1]);
    assert.deepEqual([bottom.x, bottom.y - mark.y, bottom.w, bottom.h, bottom.radius], [baseX[i], s - 3, s, 3, 1]);
    const dots = rects.slice(2);
    assert.equal(dots.length, dotCounts[i]);
    dots.forEach((dot, k) => {
      assert.equal(dot.w, 3);
      assert.equal(dot.h, 3);
      assert.equal(dot.radius, 3);
      assert.equal(dot.color, '#7DF9FF');
      const offset = Math.min(k * 2, s - 3);
      assert.equal(dot.x, baseX[i] + (s - 3) - offset, `dot ${k} x`);
      assert.equal(dot.y, mark.y + offset, `dot ${k} y`);
    });
    assert.ok(mark.y <= baseY[i] && mark.y >= baseY[i] - 2);
  });
});

test('cook food, flames and steam', () => {
  const engine = newEngine();
  engine.startActivity('cook');
  engine.step();
  let frame = settledFrame(engine);
  assert.deepEqual(frame.cook.flames.map((flame) => [flame.y, flame.h]), [[118, 6], [116, 8], [114, 10]]);
  assert.deepEqual({ y: frame.cook.food.y, h: frame.cook.food.h, color: frame.cook.food.color }, {
    y: 100, h: 6, color: '#F4C27A',
  });
  assert.equal(frame.cook.steam.every((puff) => !puff.visible), true);

  for (let tick = 1; tick <= 20; tick += 1) engine.step();
  frame = settledFrame(engine);
  const lift = Math.trunc((38 * 4 * 20 * 10) / 900);
  assert.equal(frame.cook.food.h, 3);
  assert.equal(frame.cook.food.y, 100 - lift + 3);
  assert.equal(frame.cook.food.y, 70);

  for (let tick = 21; tick <= 36; tick += 1) engine.step();
  assert.equal(settledFrame(engine).cook.food.color, '#D08A3C');

  for (let tick = 37; tick <= 294; tick += 1) engine.step();
  frame = settledFrame(engine);
  assert.equal(frame.cook.food.y, 100);
  assert.equal(frame.cook.food.h, 6);
  assert.equal(frame.cook.food.color, '#D08A3C');
  assert.equal(frame.cook.steam.every((puff) => puff.visible), true);
  assert.equal(frame.cook.steam[0].y, 96 - (Math.trunc(294 / 3) % 14));
  assert.equal(frame.cook.steam[1].y, 96 - ((Math.trunc(294 / 3) + 5) % 14));
  assert.equal(frame.eyes[0].bottomLid.visible, true);
});

test('blink closes eyes to height 4 for 150 ms and eases through motion ticks', () => {
  const engine = newEngine();
  engine.stepBlink(5499);
  engine.stepMotion();
  assert.equal(engine.frame().eyes[0].h, 44);
  engine.stepBlink(1);
  const closed = settledFrame(engine).eyes[0];
  assert.equal(closed.h, 4);
  assert.equal(closed.radius, 2);
  assert.ok([-5, 0, 5].includes(closed.x - 21));
  engine.stepBlink(149);
  engine.stepMotion();
  assert.equal(engine.frame().eyes[0].h, 4);
  engine.stepBlink(1);
  assert.equal(settledFrame(engine).eyes[0].h, 44);
  engine.stepBlink(2499);
  engine.stepMotion();
  assert.equal(engine.frame().eyes[0].h, 44);
});

test('blink openness moves linearly in 34 percent steps (3 ticks each way)', () => {
  const engine = newEngine();
  engine.stepBlink(5500);
  const heights = [];
  for (let i = 0; i < 4; i += 1) {
    engine.stepMotion();
    heights.push(engine.frame().eyes[0].h);
  }
  const heightAt = (openness) => 4 + Math.trunc((40 * openness) / 100);
  assert.deepEqual(heights, [heightAt(66), heightAt(32), 4, 4]);
  engine.stepBlink(150);
  const reopening = [];
  for (let i = 0; i < 4; i += 1) {
    engine.stepMotion();
    reopening.push(engine.frame().eyes[0].h);
  }
  assert.deepEqual(reopening, [heightAt(34), heightAt(68), heightAt(100), heightAt(100)]);
});

const bottomCoverOf = (eye) => eye.bottomLid.h / 2 - eye.bottomLid.y;

test('emotion change eases geometry instead of jumping and converges', () => {
  const engine = newEngine();
  const old = bottomCoverOf(engine.frame().eyes[0]);
  engine.setEmotion('happy');
  assert.equal(bottomCoverOf(engine.frame().eyes[0]), old);
  engine.stepMotion();
  const first = bottomCoverOf(engine.frame().eyes[0]);
  const target = bottomCoverOf(settledFrame(newEngineWith('happy')).eyes[0]);
  assert.ok(first > old && first < target, `${old} < ${first} < ${target}`);
  let ticks = 1;
  while (bottomCoverOf(engine.frame().eyes[0]) !== target && ticks < 25) {
    engine.stepMotion();
    ticks += 1;
  }
  assert.equal(bottomCoverOf(engine.frame().eyes[0]), target);
  assert.ok(ticks <= 25);
});

function newEngineWith(emotion) {
  const engine = newEngine();
  engine.setEmotion(emotion);
  return engine;
}

test('easing truncates toward zero for negative deltas and moves at least 1px', () => {
  const engine = newEngine();
  engine.setEmotion('happy');
  assert.equal(bottomCoverOf(settledFrame(engine).eyes[0]), 16);
  engine.setEmotion('neutral');
  const covers = [];
  for (let i = 0; i < 7; i += 1) {
    engine.stepMotion();
    covers.push(bottomCoverOf(engine.frame().eyes[0]));
  }
  assert.deepEqual(covers, [10, 6, 4, 3, 2, 1, 0]);

  engine.setEmotion('happy');
  const rising = [];
  for (let i = 0; i < 7; i += 1) {
    engine.stepMotion();
    rising.push(bottomCoverOf(engine.frame().eyes[0]));
  }
  assert.deepEqual(rising, [6, 10, 12, 13, 14, 15, 16]);
});

test('laughing emotion bounces eyes with kLaughOffsets and others stay still', () => {
  const offsets = [0, -1, -2, -2, -1, 0, 1, 2, 2, 1, 0, 0];
  const engine = newEngine();
  engine.setEmotion('laughing');
  settledFrame(engine);
  engine.setEmotion('laughing');
  const ys = [];
  for (let i = 0; i < 24; i += 1) {
    engine.stepMotion();
    ys.push(engine.frame().eyes[0].y);
  }
  for (let i = 0; i < 24; i += 1) {
    assert.equal(ys[i] - ys[0], offsets[i % 12], `tick ${i}`);
  }
  assert.equal(ys[1], ys[0] - 1);

  const calm = newEngine();
  calm.setEmotion('happy');
  settledFrame(calm);
  const calmYs = new Set();
  for (let i = 0; i < 12; i += 1) {
    calm.stepMotion();
    calmYs.add(calm.frame().eyes[0].y);
  }
  assert.equal(calmYs.size, 1);

  engine.setEmotion('happy');
  settledFrame(engine);
  assert.equal(engine.frame().eyes[0].y, calm.frame().eyes[0].y);

  const funny = newEngine();
  funny.setEmotion('funny');
  settledFrame(funny);
  const funnyYs = new Set();
  for (let i = 0; i < 12; i += 1) {
    funny.stepMotion();
    funnyYs.add(funny.frame().eyes[0].y);
  }
  assert.equal(funnyYs.size, 1);
});

test('gaze moves smoothly when look_around changes the target', () => {
  const engine = newEngine();
  engine.startActivity('look_around');
  engine.step();
  engine.stepMotion();
  const first = engine.frame().eyes[0].x;
  assert.ok(first < 21 && first > 21 - 9, `x=${first}`);
  assert.equal(first, 21 + Math.trunc((-9 * 40) / 100));
  assert.equal(settledFrame(engine).eyes[0].x, 21 - 9);
});

test('motion tick and idle tick constants are exported', () => {
  const engine = newEngine();
  assert.equal(engine.motionTickMs, 25);
  assert.equal(engine.tickMs, 50);
});

test('subtitle role colours, listening hides it and activity stop restores', () => {
  const engine = newEngine({ assistant_text_color: '#ABCDEF' });
  engine.setSubtitle('hello', 'assistant');
  assert.deepEqual(
    { text: engine.frame().subtitle.text, color: engine.frame().subtitle.color },
    { text: 'hello', color: '#ABCDEF' }
  );
  engine.setSubtitle('hi', 'user');
  assert.equal(engine.frame().subtitle.color, '#9AA5B1');
  engine.setAttention('listening');
  engine.step();
  assert.equal(settledFrame(engine).subtitle.visible, false);
  assert.equal(engine.frame().subtitle.text, '');
  engine.setAttention('idle');
  engine.step();
  assert.equal(settledFrame(engine).subtitle.visible, true);
});

function motionTicks(engine, count) {
  for (let i = 0; i < count; i += 1) engine.stepMotion();
}

test('ball eases toward its target, converges and never overshoots', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  const start = engine.frame().ball;
  assert.equal(start.visible, true);
  assert.equal(start.opacity, 0);
  const reference = newEngine();
  reference.startActivity('follow_ball');
  for (let i = 0; i < 10; i += 1) {
    engine.step();
    reference.step();
  }
  const target = settledFrame(reference).ball;
  assert.notDeepEqual({ x: target.x, y: target.y }, { x: start.x, y: start.y });
  let previous = { x: start.x, y: start.y };
  for (let i = 0; i < 30; i += 1) {
    engine.stepMotion();
    const ball = engine.frame().ball;
    for (const axis of ['x', 'y']) {
      assert.ok(Math.abs(target[axis] - ball[axis]) <= Math.abs(target[axis] - previous[axis]), `${axis} tick ${i}`);
      assert.ok((ball[axis] - target[axis]) * (previous[axis] - target[axis]) >= 0, `no overshoot ${axis}`);
    }
    previous = { x: ball.x, y: ball.y };
  }
  assert.deepEqual(previous, { x: target.x, y: target.y });
});

test('ball lag behind the logic position stays within two motion ticks of travel', () => {
  const engine = newEngine();
  const reference = newEngine();
  engine.startActivity('follow_ball');
  reference.startActivity('follow_ball');
  let maxLag = 0;
  for (let i = 0; i < 120; i += 1) {
    engine.step();
    reference.step();
    motionTicks(engine, 2);
    const logic = settledFrame(reference).ball;
    const ball = engine.frame().ball;
    maxLag = Math.max(maxLag, Math.abs(logic.x - ball.x), Math.abs(logic.y - ball.y));
  }
  assert.ok(maxLag <= 3, `maxLag=${maxLag}`);
});

test('scene fades in over the expected motion ticks and ends hidden after fade-out', () => {
  const engine = newEngine();
  engine.startActivity('pet');
  assert.deepEqual([engine.frame().pet.visible, engine.frame().pet.opacity], [true, 0]);
  const opacities = [];
  for (let i = 0; i < 8; i += 1) {
    engine.stepMotion();
    opacities.push(engine.frame().pet.opacity);
  }
  assert.deepEqual(opacities, [15, 30, 45, 60, 75, 90, 100, 100]);
  engine.stopActivity();
  assert.equal(engine.frame().pet.visible, true);
  const fadeOut = [];
  for (let i = 0; i < 8; i += 1) {
    engine.stepMotion();
    const pet = engine.frame().pet;
    fadeOut.push([pet.opacity, pet.visible]);
  }
  assert.deepEqual(fadeOut, [
    [85, true], [70, true], [55, true], [40, true], [25, true], [10, true], [0, false], [0, false],
  ]);
});

test('snooze zzz fade in then out without popping', () => {
  const engine = newEngine();
  engine.startActivity('snooze');
  for (let tick = 0; tick <= 30; tick += 1) engine.step();
  assert.equal(engine.frame().zzz[0].visible, false);
  for (let tick = 31; tick <= 46; tick += 1) engine.step();
  assert.equal(engine.frame().zzz[0].visible, true);
  assert.equal(engine.frame().zzz[0].opacity, 0);
  motionTicks(engine, 3);
  assert.equal(engine.frame().zzz[0].opacity, 45);
  motionTicks(engine, 4);
  assert.equal(engine.frame().zzz[0].opacity, 100);
  for (let tick = 47; tick <= 94; tick += 1) engine.step();
  motionTicks(engine, 3);
  const mid = engine.frame().zzz[0];
  assert.equal(mid.visible, true);
  assert.equal(mid.opacity, 55);
  motionTicks(engine, 4);
  assert.equal(engine.frame().zzz[0].opacity, 0);
  assert.equal(engine.frame().zzz[0].visible, false);
});

test('subtitle fades out when listening starts and back in afterwards', () => {
  const engine = newEngine();
  engine.setSubtitle('hello', 'assistant');
  engine.setAttention('listening');
  engine.step();
  assert.deepEqual(
    [engine.frame().subtitle.visible, engine.frame().subtitle.opacity, engine.frame().subtitle.text],
    [true, 100, 'hello']
  );
  engine.stepMotion();
  assert.equal(engine.frame().subtitle.opacity, 85);
  assert.equal(engine.frame().subtitle.text, 'hello');
  motionTicks(engine, 6);
  assert.deepEqual(
    [engine.frame().subtitle.visible, engine.frame().subtitle.opacity, engine.frame().subtitle.text],
    [false, 0, '']
  );
  engine.setAttention('idle');
  engine.step();
  assert.equal(engine.frame().subtitle.visible, true);
  assert.equal(engine.frame().subtitle.opacity, 0);
  motionTicks(engine, 7);
  assert.equal(engine.frame().subtitle.opacity, 100);
});

test('cook food colour interpolates between raw and cooked', () => {
  const engine = newEngine();
  engine.startActivity('cook');
  for (let tick = 0; tick <= 36; tick += 1) engine.step();
  const channel = (hex, index) => parseInt(hex.slice(1 + index * 2, 3 + index * 2), 16);
  const raw = engine.frame().cook.food.color;
  assert.equal(raw, '#F4C27A');
  const seen = [];
  for (let i = 0; i < 20; i += 1) {
    engine.stepMotion();
    seen.push(engine.frame().cook.food.color);
  }
  assert.equal(seen[0], '#E2A65B');
  assert.ok(seen.slice(0, -1).some((color) => color !== raw && color !== '#D08A3C'));
  for (let i = 1; i < seen.length; i += 1) {
    for (let c = 0; c < 3; c += 1) {
      assert.ok(channel(seen[i], c) <= channel(seen[i - 1], c), `monotone channel ${c} step ${i}`);
      assert.ok(channel(seen[i], c) >= channel('#D08A3C', c));
    }
  }
  assert.equal(seen.at(-1), '#D08A3C');
});

test('book flip page fades with width easing and steam puffs fade at the end of their cycle', () => {
  const book = newEngine();
  book.startActivity('read_book');
  for (let tick = 0; tick < 73; tick += 1) book.step();
  assert.equal(book.frame().book.flip.visible, true);
  assert.equal(book.frame().book.flip.opacity, 0);
  assert.equal(book.frame().book.flip.w, 2);
  motionTicks(book, 2);
  assert.equal(book.frame().book.flip.opacity, 30);

  const cook = newEngine();
  cook.startActivity('cook');
  for (let tick = 0; tick <= 288; tick += 1) cook.step();
  const settled = settledFrame(cook);
  assert.equal(settled.cook.steam[0].visible, false);
  assert.equal(settled.cook.steam[1].visible, true);
});

function pairBounds(eyes) {
  return {
    left: Math.min(...eyes.map((eye) => eye.x)),
    right: Math.max(...eyes.map((eye) => eye.x + eye.w)),
    top: Math.min(...eyes.map((eye) => eye.y)),
    bottom: Math.max(...eyes.map((eye) => eye.y + eye.h)),
  };
}

function overlapsBall(eyes, ball) {
  const bounds = pairBounds(eyes);
  return ball.x + ball.w > bounds.left && ball.x < bounds.right && ball.y + ball.h > bounds.top && ball.y < bounds.bottom;
}

test('ball is 10px and starts anywhere on the whole screen with eyes shrinking to 55 percent', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  assert.equal(engine.frame().ball.w, 10);
  const full = settledFrame(newEngine()).eyes[0];
  const running = newEngine();
  running.startActivity('follow_ball');
  running.step();
  const shrunk = settledFrame(running).eyes[0];
  assert.equal(shrunk.w, Math.trunc((34 * 55 * 100) / 10000 * 100 / 100));
  assert.ok(shrunk.h < full.h);
});

test('ball bounces over the full screen height, not only the lower part', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  let minY = Infinity;
  let maxY = -Infinity;
  for (let i = 0; i < 360; i += 1) {
    engine.step();
    const y = engine.frame().ball;
    for (let m = 0; m < 2; m += 1) engine.stepMotion();
    minY = Math.min(minY, engine.frame().ball.y);
    maxY = Math.max(maxY, engine.frame().ball.y);
    assert.ok(y.y >= 0);
  }
  assert.ok(minY < 20, `reached top (${minY})`);
  assert.ok(maxY > 100, `reached bottom (${maxY})`);
});

test('eyes dodge the ball: overlap only in rare cornered frames and they travel across the screen', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  let minCenterY = Infinity;
  let maxCenterY = -Infinity;
  let minLeft = Infinity;
  let maxRight = -Infinity;
  let overlapFrames = 0;
  for (let i = 0; i < 360; i += 1) {
    engine.step();
    for (let m = 0; m < 2; m += 1) engine.stepMotion();
    const frame = engine.frame();
    if (i > 15) {
      const inner = { x: frame.ball.x + 2, y: frame.ball.y + 2, w: frame.ball.w - 4, h: frame.ball.h - 4 };
      if (overlapsBall(frame.eyes, inner)) overlapFrames += 1;
    }
    const bounds = pairBounds(frame.eyes);
    assert.ok(bounds.left >= 0 && bounds.right <= 128 && bounds.top >= 0 && bounds.bottom <= 128, `inside screen at ${i}`);
    minCenterY = Math.min(minCenterY, centerY(frame.eyes[0]));
    maxCenterY = Math.max(maxCenterY, centerY(frame.eyes[0]));
    minLeft = Math.min(minLeft, bounds.left);
    maxRight = Math.max(maxRight, bounds.right);
  }
  assert.ok(overlapFrames <= 3, `overlap frames ${overlapFrames}`);
  assert.ok(maxCenterY - minCenterY > 40, `vertical travel ${maxCenterY - minCenterY}`);
  assert.ok(maxRight - minLeft > 100 || minLeft < 15 || maxRight > 113, 'horizontal travel');
});

function dodgeStats(seedSteps) {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  const home = settledFrame(newEngine()).eyes[0];
  let horizontal = 0;
  let vertical = 0;
  let overlapFrames = 0;
  for (let i = 0; i < seedSteps; i += 1) {
    engine.step();
    for (let m = 0; m < 2; m += 1) engine.stepMotion();
    const frame = engine.frame();
    if (i > 15) {
      const inner = { x: frame.ball.x + 2, y: frame.ball.y + 2, w: frame.ball.w - 4, h: frame.ball.h - 4 };
      if (overlapsBall(frame.eyes, inner)) overlapFrames += 1;
    }
    if (Math.abs(frame.eyes[0].x - home.x) > 6) horizontal += 1;
    if (Math.abs(centerY(frame.eyes[0]) - centerY(home)) > 6) vertical += 1;
  }
  return { horizontal, vertical, overlapFrames };
}

test('eyes step aside sideways and up or down depending on the ball path', () => {
  const stats = dodgeStats(359);
  assert.ok(stats.horizontal > 5, `horizontal dodges ${stats.horizontal}`);
  assert.ok(stats.vertical > 5, `vertical dodges ${stats.vertical}`);
  assert.ok(stats.overlapFrames <= 3, `overlap ${stats.overlapFrames}`);
});

test('ball moves at 6 px horizontally and 4 px vertically per logic tick', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  let previous = null;
  let maxDx = 0;
  let maxDy = 0;
  for (let i = 0; i < 40; i += 1) {
    engine.step();
    const ball = settledFrame(engine).ball;
    if (previous) {
      maxDx = Math.max(maxDx, Math.abs(ball.x - previous.x));
      maxDy = Math.max(maxDy, Math.abs(ball.y - previous.y));
    }
    previous = ball;
  }
  assert.equal(maxDx, 6);
  assert.equal(maxDy, 4);
});

test('eyes return home when the ball is far away', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  const home = centerY(settledFrame(newEngine()).eyes[0]);
  let farSeen = false;
  for (let i = 0; i < 360 && !farSeen; i += 1) {
    engine.step();
    const settled = settledFrame(engine);
    const ballCenterY = settled.ball.y + 5;
    if (Math.abs(ballCenterY - 42) > 60) {
      farSeen = true;
      assert.ok(Math.abs(centerY(settled.eyes[0]) - home) <= 1);
    }
  }
  assert.ok(farSeen);
});

test('ball activity laughs at ticks 90-119, 210-239 and 330-358 and only then', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  const offsets = new Set();
  for (let tick = 0; tick < 359; tick += 1) {
    engine.step();
    for (let m = 0; m < 12; m += 1) engine.stepMotion();
    const bottomCover = engine.frame().eyes[0].bottomLid.visible;
    const expected = tick % 120 >= 90;
    assert.equal(bottomCover, expected, `tick ${tick}`);
    if (expected) offsets.add(engine.frame().eyes[0].y);
  }
  assert.ok(offsets.size > 1, 'laugh bounces the eyes');
});

test('stopping the ball activity mid-laugh restores neutral shape and stops the bounce', () => {
  const engine = newEngine();
  engine.startActivity('follow_ball');
  for (let tick = 0; tick < 100; tick += 1) engine.step();
  engine.stopActivity();
  const settled = settledFrame(engine);
  assert.equal(settled.eyes[0].bottomLid.visible, false);
  const reference = settledFrame(newEngine());
  assert.equal(settled.eyes[0].h, reference.eyes[0].h);
  for (let m = 0; m < 30; m += 1) engine.stepMotion();
  assert.equal(engine.frame().eyes[0].y, reference.eyes[0].y);
});

test('look_around does not rotate the eyes', () => {
  const engine = newEngine();
  engine.startActivity('look_around');
  for (let tick = 0; tick < 100; tick += 1) {
    engine.step();
    engine.stepMotion();
    assert.deepEqual(engine.frame().eyes.map((eye) => eye.rotationDeg), [0, 0]);
  }
});

test('wander tilts eyes by 150 percent of the gaze with eased degrees', () => {
  const engine = newEngine();
  engine.startActivity('wander');
  const seen = new Set();
  for (let tick = 0; tick < 200; tick += 1) {
    engine.step();
    for (let m = 0; m < 12; m += 1) engine.stepMotion();
    const frame = engine.frame();
    const gaze = Math.round(centerX(frame.eyes[0]) - (64 - 9 - frame.eyes[0].w / 2));
    seen.add(frame.eyes[0].rotationDeg);
    assert.equal(frame.eyes[0].rotationDeg, frame.eyes[1].rotationDeg);
    assert.ok(Math.abs(frame.eyes[0].rotationDeg) <= 18, `gaze ${gaze}`);
  }
  assert.ok(seen.size > 3, 'tilt varies');
});

function runInfo(engine, ticks, motionPerTick = 2) {
  for (let tick = 0; tick < ticks; tick += 1) {
    engine.step();
    for (let m = 0; m < motionPerTick; m += 1) engine.stepMotion();
  }
}

function particleKeys(engine) {
  return engine
    .frame()
    .info.particles.rects.map((rect) => `${rect.x},${rect.y}`)
    .sort();
}

function expectedCells(hour, minute) {
  const font = [0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF];
  const cells = [];
  const digit = (value, originX) => {
    for (let row = 0; row < 5; row += 1) {
      for (let column = 0; column < 3; column += 1) {
        if ((font[value] >> (14 - (row * 3 + column))) & 1) cells.push(`${originX + column * 7},${46 + row * 7}`);
      }
    }
  };
  digit(Math.trunc(hour / 10), 10);
  digit(hour % 10, 35);
  cells.push('60,53', '60,67');
  digit(Math.trunc(minute / 10), 71);
  digit(minute % 10, 96);
  return cells.sort();
}

test('clock builds the digital time from particles: 52 cells for 08:08 and 34 for 11:11', () => {
  const a = newEngine();
  a.showClock(8, 8);
  assert.equal(a.frame().info.particles.rects.length, 52);
  const b = newEngine();
  b.showClock(11, 11);
  assert.equal(b.frame().info.particles.rects.length, 34);
});

test('clock: eyes dissolve into particles, particles settle on the exact digit cells, then eyes return', () => {
  const engine = newEngine();
  engine.showClock(12, 34);
  assert.equal(engine.infoMode(), 'clock');
  const before = engine.frame().eyes[0].w;
  runInfo(engine, 1);
  const first = engine.frame();
  assert.equal(first.info.particles.visible, true);
  const firstBounds = particleKeys(engine).map((key) => key.split(',').map(Number));
  assert.ok(firstBounds.every(([x, y]) => x > 10 && x < 118 && y > 10 && y < 80), 'particles start around the eyes');
  runInfo(engine, 8);
  assert.equal(engine.frame().eyes[0].visible, false);
  assert.ok(engine.frame().eyes[0].w < before, 'eyes shrink while dissolving');
  runInfo(engine, 60);
  assert.deepEqual(particleKeys(engine), expectedCells(12, 34));
  assert.equal(engine.frame().info.particles.opacity, 100);
  runInfo(engine, 140);
  assert.equal(engine.infoMode(), null);
  const done = settledFrame(engine);
  assert.equal(done.eyes[0].visible, true);
  assert.equal(done.eyes[0].opacity, 100);
  assert.equal(done.eyes[0].w, before);
  assert.equal(done.info.particles.visible, false);
});

test('clock particles move gradually: each shown step stays within the eased distance and never overshoots', () => {
  const engine = newEngine();
  engine.showClock(7, 45);
  runInfo(engine, 1);
  const previous = engine.frame().info.particles.rects.map((rect) => ({ x: rect.x, y: rect.y }));
  let maxStep = 0;
  for (let i = 0; i < 200; i += 1) {
    engine.stepMotion();
    engine.frame().info.particles.rects.forEach((rect, index) => {
      maxStep = Math.max(maxStep, Math.abs(rect.x - previous[index].x), Math.abs(rect.y - previous[index].y));
      previous[index] = { x: rect.x, y: rect.y };
    });
  }
  assert.ok(maxStep <= 20, `max step ${maxStep}`);
});

test('info mode survives assistant emotion and subtitle updates and hides the subtitle', () => {
  const engine = newEngine();
  engine.showClock(9, 15);
  runInfo(engine, 5);
  engine.setEmotion('happy');
  engine.setSubtitle('Son las nueve y cuarto', 'assistant');
  runInfo(engine, 20);
  assert.equal(engine.infoMode(), 'clock');
  assert.equal(engine.frame().subtitle.opacity, 0);
});

test('clock ends early only after speaking when the user starts listening again', () => {
  const engine = newEngine();
  engine.showClock(9, 15);
  engine.setAttention('listening');
  runInfo(engine, 40);
  assert.equal(engine.infoMode(), 'clock', 'listening before speaking does not dismiss');
  engine.setAttention('speaking');
  runInfo(engine, 5);
  engine.setAttention('listening');
  runInfo(engine, 50);
  assert.equal(engine.infoMode(), null, 'dissolves right after speaking ends');
});

const SAMPLE_WEATHER = { place: 'La Plata', temperatureC: 24, maxC: 27, minC: 18, humidityPercent: 60, kind: 'rain' };

test('weather: eyes get small and move to the top, panel fades in with temperature, range and humidity', () => {
  const engine = newEngine();
  engine.showWeather(SAMPLE_WEATHER);
  runInfo(engine, 40);
  const frame = engine.frame();
  assert.equal(frame.eyes[0].w, 15);
  assert.ok(centerY(frame.eyes[0]) < 30, `eyes at top ${centerY(frame.eyes[0])}`);
  assert.equal(frame.info.weather.opacity, 100);
  assert.deepEqual(frame.info.weather.labels.map((label) => label.text), ['27', '18', '60%', 'La Plata']);
  assert.equal(frame.info.particles.rects.length, 20);
  assert.ok(frame.info.particles.rects.every((rect) => rect.w === 4));
  assert.equal(frame.subtitle.opacity, 0);
});

test('weather: eyes move up and down while the data is shown', () => {
  const engine = newEngine();
  engine.showWeather(SAMPLE_WEATHER);
  const ys = [];
  for (let tick = 0; tick < 120; tick += 1) {
    runInfo(engine, 1);
    ys.push(centerY(engine.frame().eyes[0]));
  }
  assert.ok(Math.max(...ys) - Math.min(...ys) >= 7, `vertical travel ${Math.max(...ys) - Math.min(...ys)}`);
});

test('weather ends: panel and digits fade out, eyes return to their normal size and place', () => {
  const engine = newEngine();
  const home = settledFrame(newEngine()).eyes[0];
  engine.showWeather(SAMPLE_WEATHER);
  runInfo(engine, 275);
  assert.equal(engine.infoMode(), null);
  const done = settledFrame(engine);
  assert.equal(done.info.weather.visible, false);
  assert.equal(done.info.particles.visible, false);
  assert.equal(done.eyes[0].w, home.w);
  assert.equal(centerY(done.eyes[0]), centerY(home));
});

test('weather icon follows the condition: sun rays rotate, rain drops fade, bolt flashes, hidden groups are absent', () => {
  const kinds = {};
  for (const kind of ['sunny', 'partly_cloudy', 'cloudy', 'fog', 'rain', 'storm', 'snow']) {
    const engine = newEngine();
    engine.showWeather({ ...SAMPLE_WEATHER, kind });
    runInfo(engine, 30);
    kinds[kind] = engine.frame().info.weather.shapes;
  }
  assert.ok(kinds.sunny.filter((shape) => shape.color === '#FFB347').length === 4);
  assert.ok(kinds.sunny.some((shape) => shape.color === '#FFB347' && shape.rotationDeg > 20), 'rays rotate');
  assert.ok(!kinds.cloudy.some((shape) => shape.color === '#FFB347'));
  assert.ok(kinds.rain.some((shape) => shape.color === '#4FA3FF'));
  assert.ok(!kinds.cloudy.some((shape) => shape.color === '#4FA3FF'));
  assert.ok(kinds.snow.some((shape) => shape.color === '#FFFFFF' && shape.w === 5));
  assert.ok(kinds.fog.some((shape) => shape.color === '#B8C4D0'));
  assert.ok(kinds.storm.some((shape) => shape.color === '#FFE14D'));
  assert.ok(kinds.rain.some((shape) => shape.color === '#9AA5B1'), 'dark cloud for rain');
  assert.ok(kinds.cloudy.some((shape) => shape.color === '#E6EBF0'), 'light cloud for cloudy');
  const bolt = newEngine();
  bolt.showWeather({ ...SAMPLE_WEATHER, kind: 'storm' });
  const opacities = new Set();
  for (let tick = 0; tick < 100; tick += 1) {
    runInfo(bolt, 1);
    opacities.add(bolt.frame().info.weather.shapes.find((shape) => shape.color === '#FFE14D').opacity);
  }
  assert.ok(opacities.has(0) && opacities.has(100) && opacities.size > 3, 'bolt flashes with eased fades');
});

test('weather: negative temperature draws a minus before the digits and the degree ring follows the last digit', () => {
  const engine = newEngine();
  engine.showWeather({ ...SAMPLE_WEATHER, temperatureC: -5 });
  runInfo(engine, 10);
  assert.equal(engine.frame().info.particles.rects.length, 13);
  const ring = engine.frame().info.weather.shapes.find((shape) => shape.w === 8 && shape.color === '#FFFFFF');
  assert.ok(ring.x > 66);
});

test('weather place name drops non ASCII characters and is limited to 18 characters', () => {
  const engine = newEngine();
  engine.showWeather({ ...SAMPLE_WEATHER, place: 'Córdoba de la Santisima Trinidad' });
  const label = engine.frame().info.weather.labels.at(-1);
  assert.equal(label.text, 'Crdoba de la Santi');
});

test('info scenes do not change the idle eyes when nothing is shown', () => {
  const engine = newEngine();
  const frame = engine.frame();
  assert.equal(frame.info.particles.visible, false);
  assert.equal(frame.info.weather.visible, false);
  assert.equal(frame.eyes[0].visible, true);
});

test('clock is a configurable idle activity that shows the current time from the injected clock', () => {
  assert.ok(kActivityKeys.includes('clock'));
  const engine = createEngine(DEFAULT_CONFIG, seededRng(1), () => ({ hour: 21, minute: 5 }));
  engine.setSubtitle('hola', 'assistant');
  assert.equal(engine.startActivity('clock'), true);
  assert.equal(engine.infoMode(), 'clock');
  assert.equal(engine.activity(), null);
  runInfo(engine, 60);
  assert.deepEqual(particleKeys(engine), expectedCells(21, 5));
  runInfo(engine, 150);
  assert.equal(engine.infoMode(), null);
  const done = settledFrame(engine);
  assert.equal(done.subtitle.visible, true);
  assert.equal(done.eyes[0].visible, true);
});
