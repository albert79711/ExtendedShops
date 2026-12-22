// ExtendedShops - which NPC hairstyles are made for the other body, for the switch "Hairstyles for this body only"
// (ini hair_own_body, issue 614).
#pragma once

#include "game/played_body.hpp"

#include <cstdint>

namespace extshops {

// The body an NPC hairstyle's 3D model was made for; kNoBody for anything else and for a model without a name.
Body body_of_npc_hair(uint32_t kit);
// Whether `kit` is an NPC hairstyle made for another body than `body`. False when either is not known.
bool is_hair_for_other_body(uint32_t kit, Body body);

} // namespace extshops
