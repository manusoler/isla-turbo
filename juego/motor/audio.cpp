#include "audio.h"
namespace isla {
Mixer mixer;
Sfx gameSound() {
    return {[](Effect fx) { mixer.sound(fx); },
            [](float v, float skid, float pedal, bool on) { mixer.engine(v, skid, pedal, on); }};
}
void Mixer::synth() {
    Random source;
    auto tone = [&](Effect id, float start, float duration, float f0, float f1, float volume,
                    float hiss = 0.f, float decay = 2.f) {
        auto& table = sounds[int(id)];
        int at = int(start * RATE), n = int(duration * RATE);
        table.resize(std::max(table.size(), size_t(at + n)), 0);
        float thick = 0;
        for (int i = 0; i < n; i++) {
            float t = float(i) / RATE, u = t / duration;
            float a = (f0 + .5f * (f1 - f0) * u) * t * TAU;
            float env = std::min(t * 244, 1.f) * std::min((duration - t) * 61, 1.f) * expf(-u * decay);
            thick = mix(thick, source.range(-1, 1), .29f);
            float wave = .805f * sinf(a) + .158f * sinf(a * 2) + .052f * sinf(a * 3);
            table[at + i] += volume * env * mix(wave, thick, hiss);
        }
    };
    auto bell = [&](Effect id, float at, float f, float amp = .236f) {
        tone(id, at, .361f, f, f, amp, 0, 4.637f);
        tone(id, at, .193f, f * 2.002f, f * 2.002f, amp * .27f, 0, 4.7f);
    };
    bell(Effect::Click, 0, 697, .126f);
    bell(Effect::Color, 0, 789, .11f);
    bell(Effect::Color, .061f, 987.77f, .124f);
    bell(Effect::Collect, 0, 783.991f);
    bell(Effect::Collect, .089f, 1174.66f);
    bell(Effect::Collect, .163f, 1567.98f, .198f);
    bell(Effect::Gate, 0, 659.255f, .156f);
    bell(Effect::Gate, .074f, 987.767f, .156f);
    for (int i = 0; i < 4; i++) {
        float f[] = {392, 493.88f, 587.33f, 783.99f};
        bell(Effect::Ready, i * .087f, f[i], .19f);
    }
    int j = 0;
    for (float f : {523.25f, 659.26f, 783.99f, 1046.5f, 987.77f, 1174.66f, 1567.98f}) {
        float at = j++ * .112f;
        bell(Effect::Finish, at, f, .207f);
        tone(Effect::Finish, at, .39f, f * .5f, f * .5f, .107f);
    }
    tone(Effect::Horn, 0, .142f, 391, 395, .18f, 0, .32f);
    tone(Effect::Horn, 0, .147f, 493, 494, .179f, 0, .37f);
    tone(Effect::Horn, .167f, .245f, 390, 394, .185f, 0, .389f);
    tone(Effect::Horn, .167f, .246f, 492, 496, .189f, 0, .45f);
    // Bocinas de la tienda: pato, tren y melodía.
    tone(Effect::Horn1, 0, .11f, 760, 420, .2f, .12f, 1.2f);
    tone(Effect::Horn1, 0, .11f, 1130, 640, .1f, .1f, 1.2f);
    tone(Effect::Horn1, .16f, .15f, 720, 360, .21f, .12f, 1.4f);
    tone(Effect::Horn1, .16f, .15f, 1080, 560, .1f, .1f, 1.4f);
    for (float f : {311.f, 370.f, 466.f}) {
        tone(Effect::Horn2, 0, .16f, f, f + 2, .13f, 0, .3f);
        tone(Effect::Horn2, .2f, .42f, f, f + 3, .14f, 0, .5f);
    }
    {
        const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f, 783.99f, 1046.5f};
        for (int i = 0; i < 6; i++)
            tone(Effect::Horn3, i * .1f, i == 5 ? .26f : .095f, notes[i], notes[i], .17f, 0, .6f);
    }
    tone(Effect::Bump, 0, .213f, 168, 45, .573f, .358f, 3.8f);
    tone(Effect::Bump, .013f, .151f, 581, 134, .219f, .639f, 3.1f);
    tone(Effect::Bump, .069f, .242f, 275, 152, .168f, 0, 2.4f);
    tone(Effect::Door, .001f, .088f, 766, 382, .361f, .71f, 4.6f);
    tone(Effect::Door, .096f, .154f, 137, 47, .374f, .408f, 4.24f);
    tone(Effect::Step, 0, .094f, 252, 117, .137f, .831f, 4.616f);
    tone(Effect::Laser, 0, .173f, 1370, 149, .15f, .012f, 3.1f);
    tone(Effect::Laser, .027f, .15f, 698, 84, .117f, .017f, 1.8f);
    tone(Effect::Saber, 0, .3f, 179, 652, .16f, .49f, 1.92f);
    tone(Effect::Saber, .09f, .23f, 637, 107, .14f, .44f, 1.34f);
    tone(Effect::Pop, 0, .15f, 180, 810, .201f, .04f, 1.96f);
    bell(Effect::Pop, .044f, 1046.5f, .113f);
    tone(Effect::Shield, 0, .198f, 499, 191, .162f, .05f, 2.44f);
    tone(Effect::Shield, .096f, .155f, 372, 112, .11f, .02f, 2.52f);
    for (int k = 0; k < 4; k++)
        bell(Effect::Pickup, .071f * k, 440 * powf(1.335f, k), .157f);
    for (int k = 0; k < 6; k++)
        bell(Effect::Upgrade, .086f * k, 523.251f * powf(1.193f, k), .186f);
}
void Mixer::sound(Effect fx) {
    if (int(fx) >= COUNT || sounds[int(fx)].empty())
        return;
    int tail = writePos.load(std::memory_order_relaxed), next = (tail + 1) % CAP;
    if (next == readPos.load(std::memory_order_acquire))
        return;
    queue[tail] = int(fx);
    writePos.store(next, std::memory_order_release);
}
void Mixer::engine(float speed, float slip, float pedal, bool on) {
    velocity.store(speed, std::memory_order_relaxed);
    skid.store(slip, std::memory_order_relaxed);
    throttle.store(pedal, std::memory_order_relaxed);
    active.store(on ? 1.f : 0.f, std::memory_order_relaxed);
}
void Mixer::silence() {
    readPos.store(writePos.load());
    for (auto& v : voices)
        v.frame = -1;
    active.store(0);
    level = slide = 0;
}
void Mixer::produce(int16_t* dest, int n) {
    int r = readPos.load(std::memory_order_relaxed), w = writePos.load(std::memory_order_acquire);
    while (r != w) {
        voices[slot] = {queue[r], 0};
        slot = (slot + 1) % int(voices.size());
        r = (r + 1) % CAP;
    }
    readPos.store(r, std::memory_order_release);
    float v = velocity.load(), power = throttle.load();
    float rpm = 48 + v * 5.2f + power * 14 - std::floor(v / 8.91f) * 17;
    float on = active.load();
    float target = on * (.019f + .041f * power + .029f * sat(v / 15)), slip = on * skid.load();
    for (int i = 0; i < n; i++) {
        float sum = 0;
        for (auto& voice : voices) {
            if (voice.frame < 0)
                continue;
            auto& src = sounds[voice.index];
            sum += src[voice.frame++];
            if (voice.frame >= int(src.size()))
                voice.frame = -1;
        }
        level = mix(level, target, .001654f);
        frequency = mix(frequency, rpm, .000537f);
        slide = mix(slide, slip, .001381f);
        position += TAU * frequency / RATE;
        if (position >= TAU * 2)
            position -= TAU * 2;
        float random = rnd.range(-1, 1);
        noise = mix(noise, random, .087f);
        grit = mix(grit, random, .017f);
        float motor = .5f * sinf(position) + .277f * sinf(position * 2) + .193f * sinf(position * 3.5f) +
                      .118f * sinf(position * 4);
        sum += level * (motor + noise * .52f + grit * .934f);
        slidePhase += TAU * (711 + noise * 213 + slide * 137) / RATE;
        if (slidePhase >= TAU)
            slidePhase -= TAU;
        sum += slide * (.112f * noise + .027f * sinf(slidePhase));
        dest[i] = int16_t(30000 * std::clamp(sum, -1.f, 1.f));
    }
}
} // namespace isla
