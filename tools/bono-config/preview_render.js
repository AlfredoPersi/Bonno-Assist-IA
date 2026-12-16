(function (root, factory) {
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = factory();
  } else {
    root.BonnoPreviewRender = factory();
  }
})(typeof self !== 'undefined' ? self : this, function () {
  const kFontPx = 14;
  const kLineHeightPx = 16;

  // LVGL: opa = percent * 255 / 100 (truncated), nested opacities multiply
  const lvglOpa = (percent) => Math.trunc((percent * 255) / 100);
  const mixAlpha = (...percents) => percents.reduce((alpha, percent) => alpha * (lvglOpa(percent) / 255), 1);
  const isShown = (element) => element.visible && element.opacity > 0;

  function roundedRectPath(ctx, rect) {
    const radius = Math.max(0, Math.min(rect.radius || 0, rect.w / 2, rect.h / 2));
    ctx.beginPath();
    if (radius > 0 && ctx.roundRect) {
      ctx.roundRect(rect.x, rect.y, rect.w, rect.h, radius);
    } else {
      ctx.rect(rect.x, rect.y, rect.w, rect.h);
    }
  }

  function fillRect(ctx, rect) {
    if (rect.w <= 0 || rect.h <= 0) {
      return;
    }
    ctx.fillStyle = rect.color;
    if (rect.rotationDeg) {
      ctx.save();
      ctx.translate(rect.x + rect.w / 2, rect.y + rect.h / 2);
      ctx.rotate((rect.rotationDeg * Math.PI) / 180);
      roundedRectPath(ctx, { x: -rect.w / 2, y: -rect.h / 2, w: rect.w, h: rect.h, radius: rect.radius });
      ctx.fill();
      ctx.restore();
      return;
    }
    roundedRectPath(ctx, rect);
    ctx.fill();
  }

  function drawEye(ctx, eye) {
    ctx.save();
    ctx.translate(eye.x + eye.w / 2, eye.y + eye.h / 2);
    ctx.rotate((eye.rotationDeg * Math.PI) / 180);
    ctx.translate(-eye.w / 2, -eye.h / 2);
    const body = { x: 0, y: 0, w: eye.w, h: eye.h, radius: eye.radius, color: eye.color };
    fillRect(ctx, body);
    roundedRectPath(ctx, body);
    ctx.clip();
    const top = eye.topLid;
    if (top.visible) {
      ctx.save();
      ctx.translate(top.x + top.w / 2, top.y + top.h);
      ctx.rotate((top.rotationDeg * Math.PI) / 180);
      fillRect(ctx, { x: -top.w / 2, y: -top.h, w: top.w, h: top.h, radius: top.radius, color: top.color });
      ctx.restore();
    }
    if (eye.bottomLid.visible) {
      fillRect(ctx, eye.bottomLid);
    }
    ctx.restore();
  }

  function wrapLines(ctx, text, maxWidth) {
    const lines = [];
    for (const paragraph of String(text).split('\n')) {
      let line = '';
      for (const word of paragraph.split(' ')) {
        const candidate = line ? line + ' ' + word : word;
        if (line && ctx.measureText(candidate).width > maxWidth) {
          lines.push(line);
          line = word;
        } else {
          line = candidate;
        }
      }
      lines.push(line);
    }
    return lines;
  }

  function drawSubtitle(ctx, subtitle) {
    if (!isShown(subtitle) || !subtitle.text) {
      return;
    }
    ctx.globalAlpha = mixAlpha(subtitle.opacity);
    ctx.font = kFontPx + 'px sans-serif';
    ctx.fillStyle = subtitle.color;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'top';
    const lines = wrapLines(ctx, subtitle.text, subtitle.w);
    const maxLines = Math.floor(subtitle.h / kLineHeightPx);
    const shown = lines.slice(-maxLines);
    const top = subtitle.y + subtitle.h - shown.length * kLineHeightPx;
    ctx.save();
    ctx.beginPath();
    ctx.rect(subtitle.x, subtitle.y, subtitle.w, subtitle.h);
    ctx.clip();
    shown.forEach((line, i) => ctx.fillText(line, subtitle.x + subtitle.w / 2, top + i * kLineHeightPx));
    ctx.restore();
    ctx.globalAlpha = 1;
  }

  function drawZzz(ctx, marks) {
    for (const mark of marks) {
      if (isShown(mark)) {
        ctx.globalAlpha = mixAlpha(mark.opacity);
        mark.rects.forEach((rect) => fillRect(ctx, rect));
      }
    }
    ctx.globalAlpha = 1;
  }

  function drawBook(ctx, book) {
    if (!isShown(book)) {
      return;
    }
    ctx.globalAlpha = mixAlpha(book.opacity);
    book.rects.forEach((rect) => fillRect(ctx, rect));
    if (isShown(book.flip)) {
      ctx.globalAlpha = mixAlpha(book.opacity, book.flip.opacity);
      fillRect(ctx, book.flip);
    }
    ctx.globalAlpha = 1;
  }

  function drawPet(ctx, pet) {
    if (!isShown(pet)) {
      return;
    }
    ctx.globalAlpha = mixAlpha(pet.opacity);
    pet.rects.forEach((rect) => fillRect(ctx, rect));
    ctx.globalAlpha = 1;
  }

  function drawCook(ctx, cook) {
    if (!isShown(cook)) {
      return;
    }
    ctx.globalAlpha = mixAlpha(cook.opacity);
    fillRect(ctx, cook.pan);
    fillRect(ctx, cook.handle);
    fillRect(ctx, cook.food);
    cook.flames.forEach((flame) => fillRect(ctx, flame));
    cook.steam.forEach((puff) => {
      if (isShown(puff)) {
        ctx.globalAlpha = mixAlpha(cook.opacity, puff.opacity);
        fillRect(ctx, puff);
      }
    });
    ctx.globalAlpha = 1;
  }

  function drawParticles(ctx, particles) {
    if (!isShown(particles)) {
      return;
    }
    ctx.globalAlpha = mixAlpha(particles.opacity);
    particles.rects.forEach((rect) => fillRect(ctx, rect));
    ctx.globalAlpha = 1;
  }

  function drawWeather(ctx, weather) {
    if (!isShown(weather)) {
      return;
    }
    weather.shapes.forEach((shape) => {
      ctx.globalAlpha = mixAlpha(weather.opacity, shape.opacity);
      fillRect(ctx, shape);
    });
    ctx.font = kFontPx + 'px sans-serif';
    ctx.textBaseline = 'top';
    weather.labels.forEach((label) => {
      ctx.globalAlpha = mixAlpha(weather.opacity);
      ctx.fillStyle = label.color;
      ctx.textAlign = label.align === 'center' ? 'center' : 'left';
      const symbol = label.symbol === 'up' ? '\u25B2' : label.symbol === 'down' ? '\u25BC' : '';
      const x = label.align === 'center' ? label.x + label.w / 2 : label.x;
      ctx.fillText(symbol + label.text, x, label.y);
    });
    ctx.globalAlpha = 1;
  }

  function draw(ctx, frame) {
    ctx.imageSmoothingEnabled = false;
    ctx.fillStyle = frame.background;
    ctx.fillRect(0, 0, 128, 128);
    frame.eyes.forEach((eye) => {
      if (eye.visible !== false && eye.opacity !== 0) {
        ctx.globalAlpha = mixAlpha(eye.opacity === undefined ? 100 : eye.opacity);
        drawEye(ctx, eye);
        ctx.globalAlpha = 1;
      }
    });
    drawSubtitle(ctx, frame.subtitle);
    if (isShown(frame.ball)) {
      ctx.globalAlpha = mixAlpha(frame.ball.opacity);
      fillRect(ctx, frame.ball);
      ctx.globalAlpha = 1;
    }
    drawZzz(ctx, frame.zzz);
    drawBook(ctx, frame.book);
    drawPet(ctx, frame.pet);
    drawCook(ctx, frame.cook);
    drawParticles(ctx, frame.info.particles);
    drawWeather(ctx, frame.info.weather);
  }

  return { draw };
});
