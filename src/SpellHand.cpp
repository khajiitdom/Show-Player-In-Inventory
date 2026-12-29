#include "SpellHand.h"
#include "PreviewOwnership.h"
#include "Settings.h"

namespace SpellHand
{
    namespace
    {
        constexpr auto RIGHT_NODE   = "NPC R MagicNode [RMag]";
        constexpr auto LEFT_NODE    = "NPC L MagicNode [LMag]";
		constexpr auto RIGHT_HAND   = RE::FormID{ 0x13F42 };
		constexpr auto LEFT_HAND    = RE::FormID{ 0x13F43 };  // the LeftHand one, which a Vampire Lord's spells take
		constexpr auto EITHER_HAND  = RE::FormID{ 0x13F44 };
        constexpr auto BOTH_HANDS   = RE::FormID{ 0x13F45 };  // the BothHands equip slot, which ritual spells take
        constexpr int  WAKE_FRAMES  = 600;                    // to tell loaded art it's ready. art without a graph never hears
        constexpr auto ROOT_NODE    = "NPC Root [Root]";
        constexpr auto AWAY         = 100000.0f;              // units a readied hand's own art's moved down, out of sight
        constexpr auto TURN         = -0.7f;                  // radians turned in the magic menu, the right hand towards the camera
        constexpr auto RAISE_TIME   = 0.25f;                  // seconds to raise an arm, and lower it

        struct Bone
        {
            const char* node;
            float       rotate[9];  // rows
        };

        // the right arm raised, open hand up, as a spell's held ready. Each bone's rotation from its parent, so only the arm moves and the
        // skeleton keeps its own lengths: the arm mirrored from a left-hand idle captured in game with the elbow brought in towards the body,
        // the hand turned palm up from it, with the forearm's twist bones taking part of the turn, and the fingers as they're held round a
        // readied spell
        constexpr Bone RAISED_ARM[] = {
            { "NPC R Clavicle [RClv]", { -0.283021f, 0.327858f, 0.901337f, -0.306581f, 0.859531f, -0.408918f, -0.908795f, -0.392065f, -0.142751f } },
            { "NPC R UpperArm [RUar]", { 0.655871f, -0.542455f, 0.524955f, -0.021725f, 0.681568f, 0.731432f, -0.754561f, -0.491128f, 0.435237f } },
            { "NPC R Forearm [RLar]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.450794f, 0.892628f, 0.000000f, -0.892628f, 0.450794f } },
            { "NPC R Hand [RHnd]", { -0.785830f, 0.588614f, -0.189754f, -0.562045f, -0.807733f, -0.177970f, -0.258025f, -0.033204f, 0.965567f } },
            { "NPC R Finger00 [RF00]", { 0.235376f, 0.457151f, 0.857678f, -0.568004f, 0.780783f, -0.260285f, -0.788650f, -0.425900f, 0.443441f } },
            { "NPC R Finger01 [RF01]", { 0.987778f, -0.041840f, -0.150148f, -0.000250f, 0.962872f, -0.269959f, 0.155868f, 0.266698f, 0.951093f } },
            { "NPC R Finger02 [RF02]", { 0.998838f, -0.029511f, -0.038113f, -0.000117f, 0.789201f, -0.614135f, 0.048202f, 0.613425f, 0.788280f } },
            { "NPC R Finger10 [RF10]", { 0.945592f, -0.222610f, 0.237277f, 0.159582f, 0.952872f, 0.258008f, -0.283530f, -0.206105f, 0.936553f } },
            { "NPC R Finger11 [RF11]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.974475f, -0.224495f, 0.000000f, 0.224495f, 0.974475f } },
            { "NPC R Finger12 [RF12]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.977059f, -0.212967f, 0.000000f, 0.212967f, 0.977059f } },
            { "NPC R Finger20 [RF20]", { 0.978220f, -0.170461f, 0.118439f, 0.195083f, 0.949932f, -0.244073f, -0.070904f, 0.261863f, 0.962497f } },
            { "NPC R Finger21 [RF21]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.948115f, -0.317927f, 0.000000f, 0.317927f, 0.948115f } },
            { "NPC R Finger22 [RF22]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.975978f, -0.217870f, 0.000000f, 0.217870f, 0.975978f } },
            { "NPC R Finger30 [RF30]", { 0.923030f, -0.382611f, 0.040292f, 0.373495f, 0.866034f, -0.332394f, 0.092283f, 0.321859f, 0.942280f } },
            { "NPC R Finger31 [RF31]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.952012f, -0.306060f, 0.000000f, 0.306060f, 0.952012f } },
            { "NPC R Finger32 [RF32]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.811706f, -0.584066f, 0.000000f, 0.584066f, 0.811706f } },
            { "NPC R Finger40 [RF40]", { 0.920280f, -0.351195f, -0.172470f, 0.289234f, 0.907503f, -0.304600f, 0.263491f, 0.230433f, 0.936735f } },
            { "NPC R Finger41 [RF41]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.892594f, -0.450861f, 0.000000f, 0.450861f, 0.892594f } },
            { "NPC R Finger42 [RF42]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.920942f, -0.389700f, 0.000000f, 0.389700f, 0.920942f } },
            { "NPC R ForearmTwist1 [RLt1]", { -0.000009f, -0.981272f, -0.192629f, -0.000129f, 0.192629f, -0.981272f, 1.000000f, 0.000016f, -0.000128f } },
            { "NPC R ForearmTwist2 [RLt2]", { -0.000120f, -0.587998f, -0.808862f, -0.000105f, 0.808862f, -0.587998f, 1.000000f, 0.000015f, -0.000159f } },
            { "NPC R UpperarmTwist1 [RUt1]", { -0.000498f, 0.078720f, -0.996897f, 0.000020f, 0.996897f, 0.078720f, 1.000000f, 0.000020f, -0.000498f } },
            { "NPC R UpperarmTwist2 [RUt2]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.999142f, -0.041406f, 0.000000f, 0.041406f, 0.999142f } },
        };

        // the same, mirrored, for a spell held in both hands
        constexpr Bone RAISED_LEFT_ARM[] = {
            { "NPC L Clavicle [LClv]", { -0.283021f, -0.327858f, -0.901337f, 0.306581f, 0.859531f, -0.408918f, 0.908795f, -0.392065f, -0.142751f } },
            { "NPC L UpperArm [LUar]", { 0.655871f, 0.542455f, -0.524955f, 0.021725f, 0.681568f, 0.731432f, 0.754561f, -0.491128f, 0.435237f } },
            { "NPC L Forearm [LLar]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.450794f, 0.892628f, 0.000000f, -0.892628f, 0.450794f } },
            { "NPC L Hand [LHnd]", { -0.785830f, -0.588614f, 0.189754f, 0.562045f, -0.807733f, -0.177970f, 0.258025f, -0.033204f, 0.965567f } },
            { "NPC L Finger00 [LF00]", { 0.235376f, -0.457151f, -0.857678f, 0.568004f, 0.780783f, -0.260285f, 0.788650f, -0.425900f, 0.443441f } },
            { "NPC L Finger01 [LF01]", { 0.987778f, 0.041840f, 0.150148f, 0.000250f, 0.962872f, -0.269959f, -0.155868f, 0.266698f, 0.951093f } },
            { "NPC L Finger02 [LF02]", { 0.998838f, 0.029511f, 0.038113f, 0.000117f, 0.789201f, -0.614135f, -0.048202f, 0.613425f, 0.788280f } },
            { "NPC L Finger10 [LF10]", { 0.945592f, 0.222610f, -0.237277f, -0.159582f, 0.952872f, 0.258008f, 0.283530f, -0.206105f, 0.936553f } },
            { "NPC L Finger11 [LF11]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.974475f, -0.224495f, 0.000000f, 0.224495f, 0.974475f } },
            { "NPC L Finger12 [LF12]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.977059f, -0.212967f, 0.000000f, 0.212967f, 0.977059f } },
            { "NPC L Finger20 [LF20]", { 0.978220f, 0.170461f, -0.118439f, -0.195083f, 0.949932f, -0.244073f, 0.070904f, 0.261863f, 0.962497f } },
            { "NPC L Finger21 [LF21]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.948115f, -0.317927f, 0.000000f, 0.317927f, 0.948115f } },
            { "NPC L Finger22 [LF22]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.975978f, -0.217870f, 0.000000f, 0.217870f, 0.975978f } },
            { "NPC L Finger30 [LF30]", { 0.923030f, 0.382611f, -0.040292f, -0.373495f, 0.866034f, -0.332394f, -0.092283f, 0.321859f, 0.942280f } },
            { "NPC L Finger31 [LF31]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.952012f, -0.306060f, 0.000000f, 0.306060f, 0.952012f } },
            { "NPC L Finger32 [LF32]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.811706f, -0.584066f, 0.000000f, 0.584066f, 0.811706f } },
            { "NPC L Finger40 [LF40]", { 0.920280f, 0.351195f, 0.172470f, -0.289234f, 0.907503f, -0.304600f, -0.263491f, 0.230433f, 0.936735f } },
            { "NPC L Finger41 [LF41]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.892594f, -0.450861f, 0.000000f, 0.450861f, 0.892594f } },
            { "NPC L Finger42 [LF42]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.920942f, -0.389700f, 0.000000f, 0.389700f, 0.920942f } },
            { "NPC L ForearmTwist1 [LLt1]", { 0.000009f, -0.981272f, 0.192629f, -0.000129f, -0.192629f, -0.981272f, 1.000000f, -0.000016f, -0.000128f } },
            { "NPC L ForearmTwist2 [LLt2]", { 0.000120f, -0.587998f, 0.808862f, -0.000105f, -0.808862f, -0.587998f, 1.000000f, -0.000015f, -0.000159f } },
            { "NPC L UpperarmTwist1 [LUt1]", { 0.000498f, 0.078720f, 0.996897f, 0.000020f, -0.996897f, 0.078720f, 1.000000f, -0.000020f, -0.000498f } },
            { "NPC L UpperarmTwist2 [LUt2]", { 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.999142f, 0.041406f, 0.000000f, -0.041406f, 0.999142f } },
        };

        // a spell's art, ours while it replaces or adds to what's there
        struct PreviewArt
        {
            RE::BGSArtObject* art = nullptr;
            float ticket = 0.0f;
            std::vector<const RE::ModelReferenceEffect*> before;
            RE::NiPointer<RE::ModelReferenceEffect> effect;
            int polls = 0;

            explicit operator bool() const { return art != nullptr; }
            RE::ModelReferenceEffect* operator->() const { return effect.get(); }
        };

        struct Shown
        {
            RE::MagicItem*                                       spell = nullptr;  // for one that's held, which it's of
            RE::BGSArtObject*                                    art   = nullptr;
            bool                                                 right = false;    // the hands its art's in
            bool                                                 left  = false;
            bool                                                 begun = false;    // applied, once any arm it's held in is up
            float                                                wait  = 0.0f;     // seconds till then
            RE::TESObjectLIGH*                                   light = nullptr;  // its casting light, placed with it
            RE::NiPointer<RE::NiLight>                           lit;              // and as it's placed
            std::vector<PreviewArt> effects;          // ours, as each is found among the player's
            int                                                  waking = 0;
        };
        Shown shown;  // the hovered spell's
        Shown held;   // the left hand's own, kept up while another's hovered for the right

        // the readied spell's own art, moved away while ours takes its place, and kept away from one spell hovered to the next
        struct Away
        {
            RE::NiPointer<RE::NiAVObject> object;
            RE::NiPoint3                  at;
            bool                          left;
        };
        std::vector<Away> hidden;

        bool IsAway(const Away& a_away)
        {
            const auto& now = a_away.object->local.translate;
            return now.x == a_away.at.x && now.y == a_away.at.y && now.z == a_away.at.z - AWAY;
        }

        // only what's still where it was moved, so the game's own changes since stand
        void Restore(bool a_right, bool a_left)
        {
            std::erase_if(hidden, [&](const Away& a_away) {
                if (!(a_away.left ? a_left : a_right)) {
                    return false;
                }
                if (IsAway(a_away)) {
                    a_away.object->local.translate = a_away.at;
                }
                return true;
            });
        }

        struct MutedLight
        {
            RE::NiPointer<RE::NiLight> light;
            float fade = 0.0f;
        };
        std::array<MutedLight, 2> mutedLights{};
        void RestoreLight(bool left)
        {
            auto& saved = mutedLights[left ? 1 : 0];
            if (saved.light) {
                auto& fade = saved.light->GetLightRuntimeData().fade;
                if (fade == 0.0f) fade = saved.fade;
            }
            saved = {};
        }
        void MuteLight(RE::NiLight* light, bool left)
        {
            auto& saved = mutedLights[left ? 1 : 0];
            if (saved.light.get() != light) {
                RestoreLight(left);
                if (!light) return;
                saved.light.reset(light);
                saved.fade = light->GetLightRuntimeData().fade;
            }
            if (light) {
                auto& fade = light->GetLightRuntimeData().fade;
                if (fade != 0.0f) saved.fade = fade;
                fade = 0.0f;
            }
        }
        void RestoreReadied()
        {
            Restore(true, true);
            RestoreLight(false);
            RestoreLight(true);
        }

        // the arms raised in the pose
        enum class Arms
        {
            kNone,
            kRight,
            kLeft,  // a spell equipped in the left hand
            kBoth
        };

        RE::MagicItem* shownSpell  = nullptr;
        bool           shownPosed  = false;
        bool           shownRight  = false;  // the hands it's shown in
        bool           shownLeft   = false;
        bool           shownTurned = false;
        Arms           shownArms   = Arms::kNone;
        bool           readied     = false;    // the hands, as the menu has them settled
        bool           charged     = false;    // the game's own art in them, as ours is

        // the hovered entry's form, from the list's own selection, or SkyUI's, whose list the game's doesn't follow
        RE::MagicItem* GetHovered()
        {
            auto  menu = RE::UI::GetSingleton()->GetMenu<RE::MagicMenu>();
            auto* list = menu.get() ? menu.get()->GetRuntimeData().itemList : nullptr;
            if (!list) {
                return nullptr;
            }

            RE::GFxValue entry, formId;
            if (list->root.IsObject() && list->root.GetMember("selectedEntry", &entry)) {
                if (!entry.IsObject() || !entry.GetMember("formId", &formId) || !formId.IsNumber()) {
                    return nullptr;
                }
                return RE::TESForm::LookupByID<RE::MagicItem>(static_cast<RE::FormID>(formId.GetNumber()));
            }
            auto* item = list->GetSelectedItem();
            return item && item->data.baseForm ? item->data.baseForm->As<RE::MagicItem>() : nullptr;
        }

        RE::EffectSetting* CostliestEffectOf(RE::MagicItem* spell)
        {
            auto* effect = spell ? spell->GetCostliestEffectItem() : nullptr;
            return effect ? effect->baseEffect : nullptr;
        }

        RE::BGSArtObject* CastingArtOf(RE::MagicItem* spell)
        {
            auto* effect = CostliestEffectOf(spell);
            return effect ? effect->data.castingArt : nullptr;
        }

        RE::FormID SlotOf(RE::MagicItem* spell)
        {
            auto* item = spell ? spell->As<RE::SpellItem>() : nullptr;
            auto* slot = item ? item->GetEquipSlot() : nullptr;
            return slot ? slot->GetFormID() : 0;
        }

        bool IsBothHands(RE::MagicItem* spell) { return SlotOf(spell) == BOTH_HANDS; }

        // a spell or scroll that's equipped in a hand, not a power, a shout, or an active effect, which have their own 3D shown
        RE::MagicItem* HandSpell(RE::MagicItem* spell)
        {
            const auto slot = SlotOf(spell);
            return slot == LEFT_HAND || slot == RIGHT_HAND || slot == EITHER_HAND || slot == BOTH_HANDS ? spell : nullptr;
        }

        // what the game shows in a readied hand, whose art hangs under its magic node
        RE::BGSArtObject* ReadiedArtOf(bool left)
        {
            auto* equipped = readied ? RE::PlayerCharacter::GetSingleton()->GetEquippedObject(left) : nullptr;
            return CastingArtOf(equipped ? equipped->As<RE::MagicItem>() : nullptr);
        }

        template <class F>
        void ForEachOfPlayer(F&& func)
        {
            auto* lists = RE::ProcessLists::GetSingleton();
            if (!lists) {
                return;
            }
            const auto handle = RE::PlayerCharacter::GetSingleton()->CreateRefHandle();
            lists->ForEachModelEffect([&](RE::ModelReferenceEffect* effect) {
                if (effect && effect->target == handle && !effect->finished) {
                    func(effect);
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
        }

        // Skyrim 1.6.1170 returns a success sentinel here, not a usable
        // effect pointer. Never dereference the result of ApplyArtObject.
        // Tag each request with a distinct finite lifetime; discover only
        // a unique matching new instance in the engine-owned effect list.
        std::uint32_t nextTicket = 0;
        void ResolvePreviewArt(PreviewArt& request)
        {
            if (!request.art || request.effect || request.polls <= 0) {
                return;
            }
            --request.polls;
            RE::ModelReferenceEffect* match = nullptr;
            std::size_t matches = 0;
            ForEachOfPlayer([&](RE::ModelReferenceEffect* candidate) {
                if (PreviewOwnership::MatchesTicket(candidate, request.before, request.art, request.ticket)) {
                    match = candidate;
                    ++matches;
                }
            });
            if (matches == 1) {
                request.effect.reset(match);
                request.effect->lifetime = 120.0f;
                request.before.clear();
                logger::info("[SpellPreview] acquired art {:08X} from engine list", request.art->GetFormID());
            } else if (matches > 1 || request.polls == 0) {
                request.polls = 0;
                logger::warn("[SpellPreview] unconfirmed art {:08X}; leaving finite lifetime intact", request.art->GetFormID());
            }
        }

        PreviewArt CreatePreviewArt(RE::BGSArtObject* art, RE::NiAVObject* node)
        {
            PreviewArt request;
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !art) {
                return request;
            }
            request.art = art;
            // Exact binary fractions avoid approximate float comparison.
            request.ticket = PreviewOwnership::Ticket(++nextTicket);
            request.polls = 120;
            ForEachOfPlayer([&](RE::ModelReferenceEffect* effect) { request.before.push_back(effect); });
            logger::info("[SpellPreview] requesting art {:08X}", art->GetFormID());
            (void)player->ApplyArtObject(art, request.ticket, nullptr, false, false, node);
            ResolvePreviewArt(request);
            return request;
        }

        // A finished effect's 3D can outlive the request (nothing may tick it while
        // paused), and culling a node doesn't unregister lights under it. Only call
        // this on 3D belonging to an effect this plugin created.
        int DropArtLights(RE::NiAVObject* root)
        {
            auto& scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
            int count = 0;
            RE::BSVisit::TraverseScenegraphLights(root, [&](RE::NiPointLight* light) {
                light->GetLightRuntimeData().fade = 0.0f;
                light->SetAppCulled(true);
                if (scene) {
                    scene->RemoveLight(light);
                }
                ++count;
                return RE::BSVisit::BSVisitControl::kContinue;
            });
            return count;
        }

        // Diagnostic: a count that keeps climbing while hovering means lights leak.
        void LogSceneLights(const char* when)
        {
            if (auto& scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0]) {
                auto& data = scene->GetRuntimeData();
                logger::info("[LightDebug] {}: active {}, shadow {}, addQueue {}, removeQueue {}", when,
                    data.activeLights.size(), data.activeShadowLights.size(),
                    data.lightQueueAdd.size(), data.lightQueueRemove.size());
            }
        }

        // Preview Light off: also darken what other mods light our preview with. Only
        // our own effects are touched: lights in their art, and Light Placer's on the
        // attach root, which it names after the effect's ID. Done every frame, as the
        // owning mod may add them late or turn them back on.
        void DarkenPreviewArt(PreviewArt& request)
        {
            auto* effect = request.effect.get();
            if (!effect) {
                return;
            }
            auto& scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
            const auto darken = [&](RE::NiPointLight* light) {
                light->GetLightRuntimeData().fade = 0.0f;
                light->SetAppCulled(true);
                if (scene) {
                    scene->RemoveLight(light);
                }
            };
            RE::BSVisit::TraverseScenegraphLights(effect->artObject3D.get(), [&](RE::NiPointLight* light) {
                darken(light);
                return RE::BSVisit::BSVisitControl::kContinue;
            });
            const auto tag = std::format("({})#", effect->effectID);
            RE::BSVisit::TraverseScenegraphLights(effect->GetAttachRoot(), [&](RE::NiPointLight* light) {
                if (std::string_view{ light->name.c_str() }.find(tag) != std::string_view::npos) {
                    darken(light);
                }
                return RE::BSVisit::BSVisitControl::kContinue;
            });
        }

        void FinishPreviewArt(PreviewArt& request)
        {
            // An unresolved request may already be in the list; resolve
            // without ever using the native return value or broad sweeping.
            ResolvePreviewArt(request);
            if (request.effect && request.effect->artObject3D) {
                if (const int count = DropArtLights(request.effect->artObject3D.get()); count > 0) {
                    logger::info("[LightDebug] art {:08X} carried {} light(s)", request.art->GetFormID(), count);
                }
                request.effect->artObject3D->SetAppCulled(true);
                // Light Placer (and so Illuminated) drops an art's lights when the game
                // detaches its effect, which a paused menu never gets to. Its lights can
                // hang outside artObject3D, so detach our own effect here.
                request.effect->Detach();
            }
            PreviewOwnership::Finish(request.effect);
            request = {};
        }

        void RemoveLight(RE::NiPointer<RE::NiLight>& lit)
        {
            if (!lit) {
                return;
            }
            if (auto& scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0]) {
                scene->RemoveLight(lit.get());
            }
            if (auto* parent = lit->parent) {
                parent->DetachChild(lit.get());
            }
            lit.reset();
        }

        void StopArt(Shown& a_shown)
        {
            if (a_shown.lit) {
                RemoveLight(a_shown.lit);
            }
            for (auto& own : a_shown.effects) {
                FinishPreviewArt(own);
            }
            a_shown = {};
        }

        // on the magic node of each hand it's in
        void StartArt(Shown& a_shown)
        {
            auto* player  = RE::PlayerCharacter::GetSingleton();
            auto* right   = a_shown.right ? player->GetNodeByName(RIGHT_NODE) : nullptr;
            auto* left    = a_shown.left ? player->GetNodeByName(LEFT_NODE) : nullptr;
            a_shown.right = right != nullptr;
            a_shown.left  = left != nullptr;
            if (!right && !left) {
                a_shown = {};
                return;
            }

            for (auto* node : { right, left }) {
                if (node) {
                    auto effect = CreatePreviewArt(a_shown.art, node);
                    if (effect) {
                        a_shown.effects.emplace_back(std::move(effect));
                    }
                }
            }
            a_shown.begun  = true;
            a_shown.waking = WAKE_FRAMES;
        }

        // the readied spell's own art, which the game can add again as it changes state, so any it adds are moved away each frame too. a
        // hand's first moved once ours are there to take its place, so they're never taken for theirs, and the readied art isn't gone
        // before ours shows, then kept away till nothing of ours is in it, so it doesn't come back between one spell hovered and the next
        // Strange Runes attaches gameplay-owned art to the player's magic skeleton.
        // The original blanket child relocation cannot distinguish that art from
        // the engine's readied spell. Prefer visible overlap over hiding foreign FX.
        bool PreserveExternalMagicArt()
        {
            auto* data = RE::TESDataHandler::GetSingleton();
            return data && data->LookupModByName("StrangeRunes.esp") != nullptr;
        }

        // Resolve the winning lists from the installed KID/ESL configuration.
        // No assets or master plugin are bundled. Non-ESL and compacted IDs
        // are resolved separately to avoid treating load-order indices as IDs.
        constexpr auto RUNE_PLUGIN = "StrangeRunes.esp";
        template <class T>
        T* RuneForm(RE::FormID compact, RE::FormID full)
        {
            auto* data = RE::TESDataHandler::GetSingleton();
            const auto* file = data ? data->LookupModByName(RUNE_PLUGIN) : nullptr;
            if (!file) {
                return nullptr;
            }
            return data->LookupForm<T>(file->IsLight() ? compact : full, RUNE_PLUGIN);
        }

        int KeywordRune(const RE::BGSKeywordForm& owner, const RE::BGSListForm& types)
        {
            const auto count = owner.GetNumKeywords();
            for (auto k = count; k > 0; --k) {
                const auto keyword = owner.GetKeywordAt(k - 1);
                if (!keyword || !*keyword) {
                    continue;
                }
                for (std::uint32_t i = 0; i < types.forms.size(); ++i) {
                    if (types.forms[i] == *keyword) {
                        return static_cast<int>(i);
                    }
                }
            }
            return -1;
        }

        int ClassifyRune(RE::MagicItem* spell, const RE::BGSListForm& types)
        {
            if (!spell) {
                return -1;
            }
            if (auto* exclude = RuneForm<RE::BGSKeyword>(0xAEB, 0x253CE9); exclude && spell->HasKeyword(exclude)) {
                return -1;
            }
            if (const int direct = KeywordRune(*spell, types); direct >= 0) {
                return direct;
            }
            for (auto* entry : spell->effects) {
                if (entry && entry->baseEffect) {
                    if (const int match = KeywordRune(*entry->baseEffect, types); match >= 0) {
                        return match;
                    }
                }
            }
            // Legacy school fallback for spells without a KID classification.
            auto* effect = CostliestEffectOf(spell);
            if (!effect) {
                return -1;
            }
            const auto has = [&](std::string_view name) {
                return spell->HasKeywordString(name) || effect->HasKeywordString(name);
            };
            if (has("MagicDamageFire")) return 0;
            if (has("MagicDamageFrost")) return 1;
            if (has("MagicDamageShock")) return 2;
            if (has("MagicVampireDrain")) return 3;
            if (has("MagicRestoreHealth")) return 8;
            if (has("MagicTurnUndead")) return 11;
            if (has("MagicWard")) return 13;
            if (has("MagicArmorSpell")) return 16;
            if (has("MagicInvisibility")) return 30;
            if (has("MagicSummonFire")) return 33;
            if (has("MagicSummonFrost")) return 34;
            if (has("MagicSummonShock")) return 35;
            if (has("MagicSummonFamiliar")) return 36;
            if (has("MagicSummonUndead")) return 37;
            switch (effect->data.associatedSkill) {
            case RE::ActorValue::kDestruction: return 7;
            case RE::ActorValue::kRestoration: return 8;
            case RE::ActorValue::kAlteration: return 25;
            case RE::ActorValue::kIllusion: return 31;
            case RE::ActorValue::kConjuration: return 41;
            default: return -1;
            }
        }

        std::vector<RE::BGSArtObject*> RuneArts(RE::MagicItem* spell, bool left, bool ritual)
        {
            std::vector<RE::BGSArtObject*> result;
            auto* types = RuneForm<RE::BGSListForm>(0xA8F, 0x23F883);
            auto* list = ritual ? RuneForm<RE::BGSListForm>(0xAC7, 0x2449BB) :
                left ? RuneForm<RE::BGSListForm>(0xAC8, 0x2449BC) : RuneForm<RE::BGSListForm>(0xAC9, 0x2449BD);
            if (!types || !list || types->forms.size() != 55 || types->forms.size() != list->forms.size()) {
                return result;
            }
            const int type = ClassifyRune(spell, *types);
            if (type < 0 || static_cast<std::size_t>(type) >= list->forms.size()) {
                return result;
            }
            auto* form = list->forms[static_cast<std::size_t>(type)];
            auto* rune = form ? form->As<RE::SpellItem>() : nullptr;
            if (!rune) {
                return result;
            }
            for (auto* entry : rune->effects) {
                if (!entry || !entry->baseEffect) {
                    continue;
                }
                auto* effect = entry->baseEffect;
                // Player/NPC variants in the shipped records use GetIsID
                // on PlayerRef in the base effect conditions. Do not evaluate
                // the rune ability's equip/casting conditions in the menu.
                auto* player = RE::PlayerCharacter::GetSingleton();
                if (!player || !effect->conditions.IsTrue(player, player)) {
                    continue;
                }
                auto* art = effect->data.hitEffectArt;
                if (art && std::ranges::find(result, art) == result.end()) {
                    result.push_back(art);
                }
            }
            return result;
        }

        struct RuneInstance
        {
            RE::BGSArtObject* art;
            PreviewArt effect;
            bool reported = false;
        };
        std::vector<RuneInstance> runePreview;
        std::vector<RE::BGSArtObject*> requestedRunes;
        std::vector<RE::BGSArtObject*> failedRunes;
        RE::NiPointer<RE::NiAVObject> runeSkeleton;
        void ClearRunes()
        {
            for (auto& item : runePreview) {
                FinishPreviewArt(item.effect);
            }
            if (!runePreview.empty()) {
                logger::info("[RunePreview] released {} owned effects", runePreview.size());
            }
            runePreview.clear();
            requestedRunes.clear();
            failedRunes.clear();
            runeSkeleton.reset();
        }

        void UpdateRunes(RE::MagicItem* spell, RE::MagicItem* other, bool left, bool right)
        {
            if (!spell || !PreserveExternalMagicArt()) {
                ClearRunes();
                return;
            }
            auto* player = RE::PlayerCharacter::GetSingleton();
            auto* skeleton = player ? player->Get3D1(false) : nullptr;
            if (!skeleton) {
                ClearRunes();
                return;
            }
            if (skeleton != runeSkeleton.get()) {
                ClearRunes();
                runeSkeleton.reset(skeleton);
            }

            std::vector<RE::BGSArtObject*> wanted;
            const auto append = [&](const std::vector<RE::BGSArtObject*>& arts) {
                for (auto* art : arts) {
                    if (std::ranges::find(wanted, art) == wanted.end()) {
                        wanted.push_back(art);
                    }
                }
            };
            if (left && right && IsBothHands(spell)) {
                append(RuneArts(spell, false, true));
            } else {
                if (right) append(RuneArts(spell, false, false));
                if (left) append(RuneArts(other ? other : spell, true, false));
            }
            if (wanted != requestedRunes) {
                logger::info("[RunePreview] spell {:08X}, {} requested art objects", spell->GetFormID(), wanted.size());
                requestedRunes = wanted;
                failedRunes.clear();
            }

            std::erase_if(runePreview, [&](RuneInstance& item) {
                if ((item.effect.effect && item.effect->finished) ||
                    std::ranges::find(wanted, item.art) == wanted.end()) {
                    FinishPreviewArt(item.effect);
                    return true;
                }
                return false;
            });
            for (auto& item : runePreview) {
                ResolvePreviewArt(item.effect);
                if (!item.reported && item.effect.effect && item.effect->artObject3D) {
                    logger::info("[RunePreview] loaded art {:08X}", item.art->GetFormID());
                    item.reported = true;
                }
            }
            for (auto* art : wanted) {
                if (std::ranges::find(failedRunes, art) != failedRunes.end()) {
                    continue;
                }
                if (std::ranges::any_of(runePreview, [&](const auto& item) { return item.art == art; })) {
                    continue;
                }
                // Do not duplicate a rune already visible from a gameplay ability.
                bool exists = false;
                ForEachOfPlayer([&](RE::ModelReferenceEffect* effect) {
                    if (effect->artObject == art) exists = true;
                });
                if (exists) {
                    continue;
                }
                // Hit art uses its own NamedNode attachment metadata (palm or
                // forearm). Do not force wrist art onto the magic casting node.
                auto instance = CreatePreviewArt(art, nullptr);
                if (instance) {
                    runePreview.push_back({ art, std::move(instance), false });
                } else {
                    failedRunes.push_back(art);
                }
            }
        }

        void HideObject(RE::NiAVObject* object, bool left)
        {
            if (!object) return;
            auto it = std::ranges::find(hidden, object, [](const Away& a) { return a.object.get(); });
            if (it == hidden.end()) {
                RE::NiPointer<RE::NiAVObject> keep;
                keep.reset(object);
                it = hidden.insert(hidden.end(), Away{ std::move(keep), object->local.translate, left });
            } else if (IsAway(*it)) {
                return;
            } else {
                it->at = object->local.translate;
            }
            object->local.translate.z -= AWAY;
        }
        bool IsPreviewObject(const RE::NiAVObject* object)
        {
            const auto owned = [&](const PreviewArt& item) {
                return item.effect && item.effect->artObject3D.get() == object;
            };
            return std::ranges::any_of(shown.effects, owned) ||
                   std::ranges::any_of(held.effects, owned) ||
                   std::ranges::any_of(runePreview, [&](const RuneInstance& item) { return owned(item.effect); });
        }
        bool UnderNode(const RE::NiAVObject* object, const RE::NiAVObject* root)
        {
            if (!object || !root || object == root) return false;
            for (auto* parent = object->parent; parent; parent = parent->parent) {
                if (parent == root) return true;
            }
            return false;
        }
        void HideReadied()
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            const std::size_t wanted = std::size_t{ shown.right } + std::size_t{ shown.left };
            const bool ready = wanted > 0 && shown.effects.size() == wanted &&
                std::ranges::all_of(shown.effects, [](const auto& own) {
                    return own.effect && !own->finished && own->artObject3D != nullptr;
                });
            for (const bool left : { false, true }) {
                if (!ready || !(left ? shown.left : shown.right)) {
                    Restore(!left, left);
                    RestoreLight(left);
                    continue;
                }
                const auto source = left ? RE::MagicSystem::CastingSource::kLeftHand : RE::MagicSystem::CastingSource::kRightHand;
                auto* caster = static_cast<RE::ActorMagicCaster*>(player->GetMagicCaster(source));
                auto* root = player->GetNodeByName(left ? LEFT_NODE : RIGHT_NODE);
                auto* original = ReadiedArtOf(left);
                if (!root || !original || !caster) {
                    Restore(!left, left);
                    RestoreLight(left);
                    continue;
                }
                auto* equipped = player->GetEquippedObject(left);
                auto* spell = equipped ? equipped->As<RE::MagicItem>() : nullptr;
                const auto oldRunes = PreserveExternalMagicArt() ? RuneArts(spell, left, IsBothHands(spell)) :
                    std::vector<RE::BGSArtObject*>{};
                std::vector<RE::NiAVObject*> foreignRoots;
                ForEachOfPlayer([&](RE::ModelReferenceEffect* effect) {
                    auto* object = effect->artObject3D.get();
                    if (!object || IsPreviewObject(object)) return;
                    const bool oldRune = std::ranges::find(oldRunes, effect->artObject) != oldRunes.end() &&
                        std::ranges::find(requestedRunes, effect->artObject) == requestedRunes.end();
                    if ((effect->artObject == original && UnderNode(object, root)) || oldRune) {
                        HideObject(object, left);
                    } else {
                        foreignRoots.push_back(object);
                    }
                });
                // Native casting art may not be in ProcessLists. Only hide a
                // light-associated subtree confirmed to belong to this caster.
                if (caster->light && caster->castingArt == original) {
                    auto* object = caster->light->objectNode.get();
                    if (object && UnderNode(object, root) && !IsPreviewObject(object) &&
                        !std::ranges::any_of(foreignRoots, [&](const auto* other) {
                            return other == object || UnderNode(other, object) || UnderNode(object, other);
                        })) {
                        HideObject(object, left);
                    }
                    MuteLight(caster->light->light.get(), left);
                } else {
                    RestoreLight(left);
                }
            }
        }

        // the art's graph waits in its intro, dim, until it's told the spell's ready, which it can only be once the art's loaded. its hand
        // only matters to the graph's way in, which the right hand's event takes for either
        void Wake(Shown& a_shown)
        {
            for (auto& own : a_shown.effects) {
                ResolvePreviewArt(own);
            }
            if (!Settings::values.previewLight) {
                RemoveLight(a_shown.lit);
            }
            if (a_shown.waking <= 0) {
                return;
            }

            // its light on its own art, once that's loaded, so it comes and goes with it. hung from the hand, it went on the readied art's
            // light node, and out of sight with it
            if (Settings::values.previewLight && a_shown.light && !a_shown.lit) {
                for (const auto& own : a_shown.effects) {
                    if (auto* node = own.effect && own->artObject3D ? own->artObject3D->AsNode() : nullptr) {
                        a_shown.lit.reset(a_shown.light->GenDynamic(RE::PlayerCharacter::GetSingleton(), node, false, true, false));
                        break;
                    }
                }
            }

            const std::size_t wanted = std::size_t{ a_shown.right } + std::size_t{ a_shown.left };
            bool              told   = a_shown.effects.size() == wanted;
            for (const auto& own : a_shown.effects) {
                told = own.effect && own->artObject3D && own->NotifyAnimationGraph("MRh_SpellReady_Event") && told;
            }
            a_shown.waking = told ? 0 : a_shown.waking - 1;
        }

        // the whole of them turned a little, the right hand towards the camera, and the arms raised to hold the spell
        bool SetPose(FUCK::ICameraClient* client, bool turn, Arms arms)
        {
            if (!turn && arms == Arms::kNone) {
                FUCK::SetCameraSubjectPose(client, nullptr);
                return true;
            }
            std::vector<FUCK::CameraBonePose> bones;
            if (turn) {
                FUCK::CameraBonePose root{ .node = ROOT_NODE };
                root.rotate.entry[0][0] = std::cos(TURN);
                root.rotate.entry[0][1] = -std::sin(TURN);
                root.rotate.entry[1][0] = std::sin(TURN);
                root.rotate.entry[1][1] = std::cos(TURN);
                root.rotate.entry[2][2] = 1.0f;
                bones.push_back(root);
            }
            const auto add = [&](const auto& arm) {
                for (const auto& bone : arm) {
                    FUCK::CameraBonePose posed{ .node = bone.node };
                    for (int i = 0; i < 9; ++i) {
                        posed.rotate.entry[i / 3][i % 3] = bone.rotate[i];
                    }
                    bones.push_back(posed);
                }
            };
            if (arms == Arms::kRight || arms == Arms::kBoth) {
                add(RAISED_ARM);
            }
            if (arms == Arms::kLeft || arms == Arms::kBoth) {
                add(RAISED_LEFT_ARM);
            }
            FUCK::CameraSubjectPose pose;
            pose.bones     = bones.data();
            pose.count     = static_cast<std::uint32_t>(bones.size());
            pose.blendTime = RAISE_TIME;
            // FUCK turns it down until the camera's begun, so it's tried again next frame
            return FUCK::SetCameraSubjectPose(client, &pose);
        }

        // whether a hand holds a spell, which readied is the only hand the art's shown in, not a weapon's or an empty fist
        bool HoldsSpell(bool left)
        {
            auto* object = RE::PlayerCharacter::GetSingleton()->GetEquippedObject(left);
            return object && object->As<RE::MagicItem>();
        }

        // a hand a one-hand spell's kept to can show it holding a spell or nothing, as a Vampire Lord's left, whose spells can be taken off
        bool IsFreeFor(bool left)
        {
            auto* object = RE::PlayerCharacter::GetSingleton()->GetEquippedObject(left);
            return !object || object->As<RE::MagicItem>();
        }

        // readied, the left hand's the one spells are shown in when the spell's equipped there and not in the right, or when it holds a
        // spell and the right doesn't, as with a weapon or nothing in the right
        bool IsInLeftHand(RE::MagicItem* spell)
        {
            if (const auto slot = SlotOf(spell); slot == LEFT_HAND || slot == RIGHT_HAND) {
                return slot == LEFT_HAND;
            }
            auto*      player = RE::PlayerCharacter::GetSingleton();
            auto*      left   = player->GetEquippedObject(true);
            auto*      right  = player->GetEquippedObject(false);
            const bool magic  = left && left->As<RE::MagicItem>() && !(right && right->As<RE::MagicItem>());
            return spell && right != spell && (left == spell || magic);
        }

        bool HasRight(Arms a_arms) { return a_arms == Arms::kRight || a_arms == Arms::kBoth; }
        bool HasLeft(Arms a_arms) { return a_arms == Arms::kLeft || a_arms == Arms::kBoth; }

        // hands down, the arms are raised to hold it, the right, the left it's equipped in, or both as the spell's held, with the spell
        // equipped in the left held up there too, beside the one in the right, and the right's own held while the hovered spell has no art.
        // readied, they stay as they are, and it takes the place of the spell in its hand, never a weapon's or an empty fist, unless
        // that's the same art
        void Show(FUCK::ICameraClient* client, RE::MagicItem* spell, bool turn, bool raise)
        {
            auto*            player  = RE::PlayerCharacter::GetSingleton();
            const std::array equipped{ player->GetEquippedObject(false), player->GetEquippedObject(true) };
            const auto       spellIn = [&](int a_hand) {
                auto* item = equipped[a_hand] ? equipped[a_hand]->As<RE::MagicItem>() : nullptr;
                return CastingArtOf(item) ? item : nullptr;
            };

            const bool both      = IsBothHands(spell);
            auto*      art       = CastingArtOf(spell);
            auto*      heldSpell = turn && spell && !both ? spellIn(1) : nullptr;
            auto*      heldArt   = CastingArtOf(heldSpell);
            const bool inLeft    = !both && !heldSpell &&
                                (raise ? SlotOf(spell) == LEFT_HAND || (spell && equipped[0] != spell && equipped[1] == spell) :
                                         IsInLeftHand(spell));

            Arms arms = !raise || !art ? Arms::kNone : both ? Arms::kBoth : inLeft ? Arms::kLeft : Arms::kRight;
            // the same art as the hovered spell's is shown with it, in both hands
            const bool shared = heldSpell && heldArt == art;
            bool       right  = HasRight(arms);
            bool       left   = HasLeft(arms) || shared;
            if (heldSpell) {
                arms = right ? Arms::kBoth : Arms::kLeft;
            }
            if (!raise) {
                const int holding = (HoldsSpell(false) ? 1 : 0) | (HoldsSpell(true) ? 2 : 0);
                const auto slot   = SlotOf(spell);
                if (slot == LEFT_HAND || slot == RIGHT_HAND) {
                    left  = slot == LEFT_HAND && IsFreeFor(true);
                    right = slot == RIGHT_HAND && IsFreeFor(false);
                } else {
                    left  = (holding & 2) && (both || inLeft);
                    right = (holding & 1) && (both || !left);
                }
            }
            const bool runeRight = right;
            const bool runeLeft = left || heldSpell != nullptr;
            right = art && right && ReadiedArtOf(false) != art;
            left  = art && left && ReadiedArtOf(true) != art;

            if ((arms != shownArms || turn != shownTurned) && !SetPose(client, turn, arms)) {
                return;
            }
            // world particles given off by a hand still rising would be left behind, so the art waits for an arm going up
            const Arms before = shownArms;
            shownArms         = arms;
            shownTurned       = turn;
            UpdateRunes(spell, heldSpell, runeLeft, runeRight);

            auto* keep = shared ? nullptr : heldSpell;
            if (keep != held.spell) {
                StopArt(held);
                if (keep) {
                    held.spell = keep;
                    held.art   = heldArt;
                    held.left  = true;
                    held.wait  = HasLeft(before) ? 0.0f : RAISE_TIME;
                    held.light = CostliestEffectOf(keep)->data.light;
                }
            }

            // kept as it is while it's in the same hands, as an equip that changes nothing about it
            if (spell == shownSpell && right == shownRight && left == shownLeft && raise == shownPosed) {
                return;
            }
            RestoreReadied();
            StopArt(shown);
            LogSceneLights("spell changed");
            shownSpell = spell;
            shownRight = right;
            shownLeft  = left;
            shownPosed = raise;
            if (right || left) {
                shown.art   = art;
                shown.right = right;
                shown.left  = left;
                shown.wait  = (right && !HasRight(before)) || (left && !HasLeft(before)) ? RAISE_TIME : 0.0f;
                shown.light = CostliestEffectOf(spell)->data.light;  // readied too, as the hand's own light is moved away with its art
            }
        }

        // readied, the game's own art in a hand holding a spell is held charged as ours is, told each frame so a spell equipped meanwhile
        // is too, and let go as the menu closes. its graph takes the event of the hand it's in, unlike ours
        void Charge(bool a_charge)
        {
            if (!a_charge && !charged) {
                return;
            }
            charged      = a_charge;
            auto* player = RE::PlayerCharacter::GetSingleton();
            for (const bool left : { false, true }) {
                const auto source = left ? RE::MagicSystem::CastingSource::kLeftHand : RE::MagicSystem::CastingSource::kRightHand;
                auto*      caster = static_cast<RE::ActorMagicCaster*>(player->GetMagicCaster(source));
                if (caster && (!a_charge || HoldsSpell(left))) {
                    const auto* event = left ? (a_charge ? "MLh_SpellReady_Event" : "MLh_Equipped_Event") :
                                               (a_charge ? "MRh_SpellReady_Event" : "MRh_Equipped_Event");
                    caster->NotifyAnimationGraph(event);
                }
            }
        }
    }

    void Update(FUCK::ICameraClient* client, bool magicMenu, bool handsReadied, float interval)
    {
        readied           = handsReadied;
        auto*      player = RE::PlayerCharacter::GetSingleton();
        const bool raise  = !readied;
        const bool inMenu = magicMenu && FUCK::IsCameraSubject(player);
        // turned for the view only with hands down, as readied they're shown as they stand
        auto* hovered = inMenu ? HandSpell(GetHovered()) : nullptr;
        if (!hovered || !CastingArtOf(hovered)) {
            Clear(client);
            return;
        }
        Show(client, hovered, raise, raise);
        for (auto* each : { &shown, &held }) {
            if (each->art && !each->begun && (each->wait -= interval) <= 0.0f) {
                StartArt(*each);
            }
        }
        // Avoid synthetic caster events for Strange Runes' real gameplay state.
        Charge(inMenu && readied && !PreserveExternalMagicArt());
        Wake(shown);
        Wake(held);
        if (!Settings::values.previewLight) {
            for (auto* each : { &shown, &held }) {
                for (auto& own : each->effects) {
                    DarkenPreviewArt(own);
                }
            }
            for (auto& item : runePreview) {
                DarkenPreviewArt(item.effect);
            }
        }
        if (!raise) {
            HideReadied();
        } else {
            RestoreReadied();
        }
    }

    void ResetEffects()
    {
        ClearRunes();
        StopArt(shown);
        StopArt(held);
        RestoreReadied();
        shownSpell = nullptr;
        shownRight = false;
        shownLeft = false;
        shownPosed = false;
        charged = false;
        logger::info("[SpellPreview] reset before world change");
    }

    bool HoversHandSpell()
    {
        return HandSpell(GetHovered()) != nullptr;
    }

    void Clear(FUCK::ICameraClient* client)
    {
        ClearRunes();
        StopArt(shown);
        StopArt(held);
        RestoreReadied();
        Charge(false);
        shownSpell = nullptr;
        shownRight = false;
        shownLeft  = false;
        shownPosed = false;
        if (shownTurned || shownArms != Arms::kNone) {
            shownTurned = false;
            shownArms   = Arms::kNone;
            FUCK::SetCameraSubjectPose(client, nullptr);
        }
    }
}
