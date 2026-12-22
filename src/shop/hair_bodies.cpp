// ExtendedShops - the body an NPC hairstyle is made for (see the header).
#include "shop/hair_bodies.hpp"

#include "generated/hair_bodies.hpp"

#include <algorithm>
#include <iterator>

namespace extshops {

Body body_of_npc_hair(uint32_t kit)
{
    if (std::binary_search(std::begin(kFemaleHairKits), std::end(kFemaleHairKits), kit))
        return kFemaleBody;
    if (std::binary_search(std::begin(kMaleHairKits), std::end(kMaleHairKits), kit))
        return kMaleBody;
    return kNoBody;
}

bool is_hair_for_other_body(uint32_t kit, Body body)
{
    const Body made_for = body_of_npc_hair(kit);
    return body != kNoBody && made_for != kNoBody && made_for != body;
}

} // namespace extshops
