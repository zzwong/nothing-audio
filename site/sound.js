// Blood Web's sequencer has no media input. Keep playback, buffering and
// seeking on the native element and bind its Blood mix to browser audio nodes.
function connect(context, media) {
  const input = context.createGain();
  const dry = context.createGain();
  const wet = context.createGain();
  const volume = context.createGain();
  const filters = Array.from({ length: 8 }, () => {
    const filter = context.createBiquadFilter();
    filter.type = 'peaking';
    return filter;
  });
  input.connect(dry).connect(volume);
  const split = context.createChannelSplitter(2);
  const stereo = context.createChannelMerger(2);
  filters.reduce((node, filter) => node.connect(filter), input).connect(split);
  stereo.connect(wet).connect(volume);

  // Preserve the center image while widening the sides. A quiet, filtered
  // copy in the opposite ear approximates acoustic crosstalk.
  const channels = [0, 1].map(side => {
    const direct = context.createGain();
    const cross = context.createGain();
    const send = context.createGain();
    const delay = context.createDelay(0.05);
    const low = context.createBiquadFilter();
    low.type = 'lowpass';
    low.frequency.value = 2200;
    split.connect(direct, side).connect(stereo, 0, side);
    split.connect(cross, side).connect(stereo, 0, 1 - side);
    split.connect(low, side).connect(delay).connect(send).connect(stereo, 0, 1 - side);
    return { direct, cross, send, delay };
  });

  // Catch peaks while dragging overlapping boosts. Bypass retains this
  // safety stage and the user's volume and mute settings.
  const guard = context.createDynamicsCompressor();
  guard.threshold.value = -2;
  guard.knee.value = 0;
  guard.ratio.value = 20;
  guard.attack.value = 0.002;
  guard.release.value = 0.12;
  volume.connect(guard).connect(context.destination);

  let initial = true;
  function update() {
    const mix = JSON.parse(media.dataset.mix);
    const now = context.currentTime;
    function set(param, value) {
      if (initial) param.value = value;
      else param.setTargetAtTime(value, now, 0.008);
    }
    filters.forEach((filter, i) => {
      const band = mix.bands[i];
      set(filter.frequency, band.hz);
      set(filter.Q, band.q10 / 10);
      set(filter.gain, band.half_db / 2);
    });
    const { width, send, delay } = mix.spatial;
    for (const ch of channels) {
      set(ch.direct.gain, (1 + width) / 2 - send);
      set(ch.cross.gain, (1 - width) / 2);
      set(ch.send.gain, send);
      set(ch.delay.delayTime, delay);
    }
    set(dry.gain, mix.bypass ? 1 : 0);
    set(wet.gain, mix.bypass ? 0 : mix.trim);
    set(volume.gain, mix.level);
    initial = false;
  }
  update();
  // This irreversible attachment is last so unsupported browsers can still
  // use the original media player if graph construction fails.
  context.createMediaElementSource(media).connect(input);
  return update;
}

// One console per page. The catalog can remove its player when the dialog
// closes, so never retain a detached element or its AudioContext.
let active;
function start({ target: media }) {
  if (!media.matches?.('audio[data-mix]')) return;
  if (active?.media !== media) {
    active?.dispose();
    let context;
    try {
      context = new AudioContext({ sampleRate: 44100 });
      const update = connect(context, media);
      const observer = new MutationObserver(records => {
        if (!media.isConnected) dispose();
        else if (records.some(r => r.type === 'attributes' && r.target === media)) update();
      });
      function dispose() {
        observer.disconnect();
        media.pause();
        context.close();
        active = null;
      }
      observer.observe(document, { subtree: true, childList: true, attributeFilter: ['data-mix'] });
      active = { media, context, dispose };
    } catch {
      context?.close();
      media.dataset.unavailable = '';
      return;
    }
  }
  if (active.context.state !== 'running') {
    active.context.resume().catch(() => { media.dataset.unavailable = ''; });
  }
}
for (const event of ['pointerdown', 'keydown', 'play']) document.addEventListener(event, start, true);
