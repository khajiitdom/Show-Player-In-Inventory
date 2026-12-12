#pragma once
#include <algorithm>
#include <ranges>
namespace PreviewOwnership
{
    template<class Effect, class Range>
    bool IsNew(Effect* effect, const Range& existing)
    {
        return effect && std::ranges::find(existing, effect) == existing.end();
    }

    template<class Pointer>
    void Finish(Pointer& effect)
    {
        if (effect && !effect->finished) {
            effect->finished = true;
        }
        effect.reset();
    }
}
