#include "../src/PreviewOwnership.h"
#include <memory>
#include <vector>
#include <iostream>

struct Effect { bool finished = false; int artObject = 7; float lifetime = 0.0f; };

int main()
{
    auto gameplay = std::make_shared<Effect>();
    auto preview = std::make_shared<Effect>();
    auto otherPreview = std::make_shared<Effect>();
    std::vector<const Effect*> existing{ gameplay.get(), otherPreview.get() };
    if (PreviewOwnership::IsNew(gameplay.get(), existing)) return 1;
    if (PreviewOwnership::IsNew(otherPreview.get(), existing)) return 2;
    if (PreviewOwnership::IsNew(static_cast<Effect*>(nullptr), existing)) return 3;
    if (!PreviewOwnership::IsNew(preview.get(), existing)) return 4;
    const auto ticket = PreviewOwnership::Ticket(1);
    gameplay->lifetime = ticket;
    preview->lifetime = ticket;
    if (PreviewOwnership::MatchesTicket(gameplay.get(), existing, 7, ticket)) return 7;
    if (!PreviewOwnership::MatchesTicket(preview.get(), existing, 7, ticket)) return 8;
    if (PreviewOwnership::MatchesTicket(preview.get(), existing, 8, ticket)) return 9;
    if (PreviewOwnership::MatchesTicket(preview.get(), existing, 7, PreviewOwnership::Ticket(2))) return 10;
    if (PreviewOwnership::MatchesTicket(static_cast<Effect*>(nullptr), existing, 7, ticket)) return 11;
    auto witness = preview;
    PreviewOwnership::Finish(preview);
    if (preview || !witness->finished || gameplay->finished || otherPreview->finished) return 5;
    PreviewOwnership::Finish(preview);
    PreviewOwnership::Finish(otherPreview);
    if (gameplay->finished || otherPreview) return 6;
    std::cout << "PASS: same-art external effects, null return, exact-instance cleanup, repeated cleanup\n";
}
