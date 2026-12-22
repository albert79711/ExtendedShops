// ExtendedShops - what the NPC clothing costs (see garment_prices.hpp).
#include "shop/garment_prices.hpp"

#include "generated/garment_prices.hpp"
#include "generated/npc_garments.hpp"

#include <iterator>

namespace extshops {

// Both tables are made from the same list of garments (tools/gen_garment_prices.py)
static_assert(std::size(kGarmentPriceOf) == std::size(kNpcGarments));

uint32_t garment_price_item(size_t place, bool (*usable)(uint32_t item))
{
    if (place >= std::size(kGarmentPriceOf))
        return 0;
    const size_t at = kGarmentPriceOf[place], count = std::size(kGarmentPriceItems);
    const uint16_t kind = kGarmentPriceItems[at].kind;
    const auto fits = [&](size_t i) {
        return i < count && kGarmentPriceItems[i].kind == kind && usable(kGarmentPriceItems[i].item);
    };
    // `at - step` below 0 wraps round to a number past the end
    for (size_t step = 0; step < count; ++step) {
        if (fits(at - step))
            return kGarmentPriceItems[at - step].item;
        if (fits(at + step))
            return kGarmentPriceItems[at + step].item;
        const bool below = at - step < count && kGarmentPriceItems[at - step].kind == kind;
        const bool above = at + step < count && kGarmentPriceItems[at + step].kind == kind;
        if (!below && !above)
            break;
    }
    return 0;
}

} // namespace extshops
