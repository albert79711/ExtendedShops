#pragma once

namespace extshops {

// Short UI sounds of the mod's own (0.32.58, Nico: sound feedback when a random-look setting changes). Made in
// memory as WAV, played by winmm without waiting; a new cue cuts the one still playing.
enum class SoundCue { Tick, Up, Down, On, Off };
void sound_cue_volume(int percent); // 0 = silent
void play_sound_cue(SoundCue cue);

} // namespace extshops
