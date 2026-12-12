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

    inline float Ticket(unsigned sequence)
    {
        return 2.0f + static_cast<float>((sequence % 65535u) + 1u) / 65536.0f;
    }

    template<class Effect, class Range, class Art>
    bool MatchesTicket(Effect* effect, const Range& existing, Art art, float ticket)
    {
        return IsNew(effect, existing) && effect->artObject == art && effect->lifetime == ticket;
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
