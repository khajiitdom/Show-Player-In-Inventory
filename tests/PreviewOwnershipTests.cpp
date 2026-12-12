#include "../src/PreviewOwnership.h"
#include <memory>
#include <vector>
#include <iostream>

struct Effect { bool finished = false; int art = 7; };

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
    auto witness = preview;
    PreviewOwnership::Finish(preview);
    if (preview || !witness->finished || gameplay->finished || otherPreview->finished) return 5;
    PreviewOwnership::Finish(preview);
    PreviewOwnership::Finish(otherPreview);
    if (gameplay->finished || otherPreview) return 6;
    std::cout << "PASS: same-art external effects, null return, exact-instance cleanup, repeated cleanup\n";
}
