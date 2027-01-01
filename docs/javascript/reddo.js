// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
//
// The name on the first page, and the lattice behind it. The first page has this script directly after the name, and thus
// it runs before the browser paints them. The theme runs it again each time a link opens that page, and the block keeps
// its names out of the window.
//
// The name pours together as a liquid does. Noise pushes it apart, and a hard edge cuts a soft copy of it. The pieces
// read as drops that run together. At the end the filter comes off, and the name is as the page draws it. Where the
// reader asks for reduced motion, or where this file does not run, the name is plain from the start.
{
  const POUR_MS = 800;
  const STEP = 22;
  const SEED = 1729;
  // Signal green, link blue and violet, in the order a point meets them as it moves off its place.
  const STOPS = [
    [111, 220, 180],
    [138, 184, 255],
    [180, 156, 255],
  ];

  const hero = document.querySelector(".reddo-hero");
  const name = hero.querySelector("h1");

  // A square grid of points, each off its place by an amount that is zero at the left and grows toward the right. The
  // draw has a seed, and thus every load draws the same lattice.
  const canvas = document.createElement("canvas");
  canvas.className = "reddo-lattice";
  canvas.setAttribute("aria-hidden", "true");
  hero.prepend(canvas);
  const lattice = () => {
    const { clientWidth: wide, clientHeight: high } = hero;
    const scale = window.devicePixelRatio || 1;
    canvas.width = Math.round(wide * scale);
    canvas.height = Math.round(high * scale);
    const pen = canvas.getContext("2d");
    pen.scale(scale, scale);
    let state = SEED;
    const draw = () => {
      state = (state + 0x6d2b79f5) >>> 0;
      let mixed = Math.imul(state ^ (state >>> 15), state | 1);
      mixed ^= mixed + Math.imul(mixed ^ (mixed >>> 7), mixed | 61);
      return ((mixed ^ (mixed >>> 14)) >>> 0) / 4294967296;
    };
    for (let y = STEP / 2; y < high; y += STEP) {
      for (let x = STEP / 2; x < wide; x += STEP) {
        const loose = Math.max(0, (x / wide - 0.3) / 0.7);
        const low = loose < 0.5 ? 0 : 1;
        const color = STOPS[low].map((from, at) => Math.round(from + (STOPS[low + 1][at] - from) * (loose * 2 - low)));
        const turn = draw() * Math.PI * 2;
        const off = loose * loose * STEP * 2.4 * draw();
        pen.fillStyle = `rgba(${color}, ${0.52 - 0.16 * loose})`;
        pen.beginPath();
        pen.arc(x + Math.cos(turn) * off, y + Math.sin(turn) * off, 1.7 - 0.4 * loose, 0, Math.PI * 2);
        pen.fill();
      }
    }
  };
  // The observer calls one time before the first paint, and then each time the size changes.
  new ResizeObserver(lattice).observe(hero);

  if (!window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
    hero.insertAdjacentHTML(
      "beforeend",
      `<svg width="0" height="0" aria-hidden="true" style="position:absolute">
        <filter id="reddo-fluid" x="-20%" y="-50%" width="140%" height="200%" color-interpolation-filters="sRGB">
          <feTurbulence type="fractalNoise" numOctaves="2" seed="${Math.floor(Math.random() * 1000)}" result="noise"/>
          <feDisplacementMap in="SourceGraphic" in2="noise" xChannelSelector="R" yChannelSelector="G"/>
          <feGaussianBlur/>
          <feColorMatrix values="1 0 0 0 0  0 1 0 0 0  0 0 1 0 0  0 0 0 20 -8"/>
          <feComposite in2="SourceGraphic" operator="arithmetic"/>
        </filter>
      </svg>`,
    );
    const svg = hero.lastElementChild;
    const [noise, warp, blur, , mix] = svg.firstElementChild.children;
    let start;
    const frame = (now) => {
      start ??= now;
      const t = (now - start) / POUR_MS;
      if (t >= 1) {
        name.style.filter = "";
        svg.remove();
        return;
      }
      const left = (1 - t) ** 2;
      const drops = Math.min(1, (1 - t) / 0.3);
      noise.setAttribute("baseFrequency", `${0.006 + 0.02 * left} ${0.015 + 0.05 * left}`);
      warp.setAttribute("scale", 60 * left);
      blur.setAttribute("stdDeviation", 5 * left);
      mix.setAttribute("k2", drops);
      mix.setAttribute("k3", 1 - drops);
      name.style.filter = "url(#reddo-fluid)";
      requestAnimationFrame(frame);
    };
    requestAnimationFrame(frame);
  }
}
